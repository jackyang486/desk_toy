#include "radio.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include "ESP32_board.h"
#include "ai_vox_engine.h"
#include "music_audio.h"
#include "setting.h"

// ================= 电台数据源 =================
// 进页面时后台从 Radio Browser (radio-browser.info) 拉取中国可用 MP3 台，
// hidebroken=true 会过滤掉社区检测已失效的台，解决"写死地址陆续失效"的问题。
// 拉取失败时不显示任何台（列表为空），下次进页面会重试。
// UI 完全不动：播放页只读台名/URL，数据源对 UI 透明。

namespace {

constexpr size_t  kMaxStations  = 40;         // 在线表最大台数
constexpr size_t  kNamePoolSize = 32 * 1024;  // PSRAM 字符串池（台名+URL+favicon）

// 运行时数据源：仅在线拉取，无内置兜底；拉取成功后 s_active 原子切到 s_online。
RadioInfo s_online[kMaxStations] = {};
const RadioInfo *volatile s_active = s_online;
volatile size_t s_count = 0;               // 拉取成功前为空列表

// PSRAM 字符串池：在线拉取的台名/URL 存这里， RadioInfo 的指针指向池中
char   *s_pool      = nullptr;
size_t  s_pool_used = 0;
volatile bool s_fetching = false;        // 拉取任务运行中（防并发重复建任务）
volatile bool s_fetch_ok  = false;       // 曾成功拉取过：成功后锁定，失败则下次进页面重试
volatile bool s_autoplay_pending = false; // 拉取成功后请求主线程自动播放第一个台

char *pool_str(const char *src) {
    if (src == nullptr || src[0] == '\0') return nullptr;
    size_t len = strlen(src) + 1;
    if (s_pool == nullptr)
        s_pool = (char *)heap_caps_malloc(kNamePoolSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_pool == nullptr || s_pool_used + len > kNamePoolSize) return nullptr;
    char *p = s_pool + s_pool_used;
    memcpy(p, src, len);
    s_pool_used += len;
    return p;
}

// 搜索参数：is_https=false 只返回 HTTP 明文电台流。ESP32 走 TLS 握手常因 SYN 丢包
// 等 15s，明文流彻底绕开 TLS，解决"等十几秒才连上"。代价是没有加密台（可接受）。
static const char *kSearchQuery =
    "/json/stations/search?countrycode=CN&codec=mp3&is_https=false&hidebroken=true&order=votes&limit=32";

// 静态节点域名（HTTP 明文，省 TLS 握手）；全失败时再动态发现（见 discover_nodes）
static const char *kApiHosts[] = {
    "de1.api.radio-browser.info",
    "nl1.api.radio-browser.info",
    "all.api.radio-browser.info",
};
constexpr size_t kApiHostCount = sizeof(kApiHosts) / sizeof(kApiHosts[0]);

bool parse_stations(Stream &stream) {
    JsonDocument doc;                      // ArduinoJson 7：内存池自动增长，无需指定容量
    DeserializationError err = deserializeJson(doc, stream);
    if (err) {
        printf("[radio] json parse failed: %s\n", err.c_str());
        return false;
    }
    JsonArray arr = doc.as<JsonArray>();
    if (arr.size() == 0) return false;

    // 重新分配池（先旧后新，避免半填充时被 UI 看到）
    if (s_pool != nullptr) { heap_caps_free(s_pool); s_pool = nullptr; }
    s_pool_used = 0;

    size_t n = 0;
    for (JsonObject st : arr) {
        if (n >= kMaxStations) break;
        const char *name = st["name"] | "";
        const char *url  = st["url_resolved"] | "";   // 解析后的直链更可靠
        if (url[0] == '\0') url = st["url"] | "";
        if (name[0] == '\0' || url[0] == '\0') continue;
        // 双保险：只要 MP3 直链（API 已按 codec=mp3 过滤）
        if (strstr(url, ".m3u8") || strstr(url, "m3u") || strstr(url, ".aac")) continue;

        const char *fav = st["favicon"] | "";
        char *np = pool_str(name);
        char *up = pool_str(url);
        char *fp = (fav[0] != '\0') ? pool_str(fav) : nullptr;   // 空 favicon → nullptr
        if (np == nullptr || up == nullptr) continue;   // 池满则跳过该台
        s_online[n].name    = np;
        s_online[n].url     = up;
        s_online[n].favicon = fp;
        ++n;
    }
    if (n == 0) {
        printf("[radio] no usable stations in response\n");
        return false;
    }
    // 原子切换：先让指针指向已填满的 s_online（此时 s_count 仍为旧值 <= n，安全）
    s_active = s_online;
    s_count  = n;
    printf("[radio] loaded %d online stations\n", (int)n);
    return true;
}

// 向单个 node 发起一次搜索请求并解析；成功返回 true
bool fetch_from(const char *host) {
    char url[256];
    snprintf(url, sizeof(url), "http://%s%s", host, kSearchQuery);
    HTTPClient http;
    WiFiClient client;
    if (!http.begin(client, url)) {
        printf("[radio] begin failed: %s\n", host);
        return false;
    }
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.useHTTP10(true);              // 避免 chunked，返回原始 JSON 码流给 ArduinoJson
    http.setTimeout(12000);
    http.setUserAgent("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
    http.addHeader("Accept-Encoding", "identity");
    const uint32_t t0 = millis();
    const int code = http.GET();
    printf("[radio] GET %s -> HTTP %d (%ums)\n", host, code, (unsigned)(millis() - t0));
    bool ok = false;
    if (code == HTTP_CODE_OK) {
        WiFiClient *stream = http.getStreamPtr();
        ok = parse_stations(*stream);
    }
    http.end();
    return ok;
}

// 从 /json/servers 拉取全部镜像节点名，写入 out（域名字符串）。返回节点数量。
// 注意：servers 里的 ip 可能是 IPv6（ESP32 WiFi 无 IPv6），只取 name 字段做 DNS。
size_t discover_nodes(char out[][64], size_t cap) {
    size_t cnt = 0;
    HTTPClient http;
    WiFiClient client;
    if (!http.begin(client, "http://all.api.radio-browser.info/json/servers")) return 0;
    http.useHTTP10(true);
    http.setTimeout(8000);
    http.setUserAgent("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                      "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
    if (http.GET() == HTTP_CODE_OK) {
        WiFiClient *stream = http.getStreamPtr();
        JsonDocument doc;
        if (!deserializeJson(doc, *stream)) {
            for (JsonObject o : doc.as<JsonArray>()) {
                const char *name = o["name"] | "";
                if (name[0] == '\0' || cnt >= cap) continue;
                snprintf(out[cnt], 64, "%s", name);
                ++cnt;
                printf("[radio] discovered node: %s\n", out[cnt - 1]);
            }
        }
    }
    http.end();
    return cnt;
}

void fetch_stations_task(void *arg) {
    (void)arg;
    if (WiFi.status() != WL_CONNECTED) {
        printf("[radio] wifi not connected, will retry next entry\n");
        s_fetching = false;                  // 清标志，否则永远不再重试
        vTaskDelete(nullptr);
        return;
    }
    bool ok = false;
    // 第一轮：静态节点
    for (size_t i = 0; i < kApiHostCount && !ok; ++i) {
        ok = fetch_from(kApiHosts[i]);
    }
    // 第二轮：静态全失败 → 动态发现镜像再试（应对写死节点临时宕机）
    if (!ok) {
        char nodes[8][64] = {};
        size_t n = discover_nodes(nodes, 8);
        for (size_t i = 0; i < n && !ok; ++i) {
            ok = fetch_from(nodes[i]);
        }
    }
    if (ok) {
        s_fetch_ok = true;               // 成功：锁定，不再重复拉取
        s_autoplay_pending = true;       // 请求主线程自动播放列表里的第一个台
    } else {
        printf("[radio] online fetch failed, no stations (will retry next entry)\n");
    }
    s_fetching = false;
    vTaskDelete(nullptr);
}

// 主线程 LVGL timer：消费 fetch 成功置位的自动播放请求。
// 后台任务不能直接调 PlayStation（内部有 LVGL 操作），必须在这里执行。
static lv_timer_t *s_autoplay_timer = nullptr;
void autoplay_timer_cb(lv_timer_t *timer) {
    (void)timer;
    if (!s_autoplay_pending) return;
    s_autoplay_pending = false;
    if (s_count == 0) return;
    // 仅当仍停留在电台页时才自动播放，避免用户已切走页面后被突然播放
    if (lv_scr_act() != guider_ui.screen_radio) return;
    printf("[radio] autoplay first station after fetch\n");
    Radio::GetInstance().PlayStation(0);
}

void start_fetch_once() {
    if (s_autoplay_timer == nullptr)
        s_autoplay_timer = lv_timer_create(autoplay_timer_cb, 100, nullptr);
    if (s_fetching || s_fetch_ok) return;   // 正在拉 / 已成功 → 跳过
    s_fetching = true;
    xTaskCreate(fetch_stations_task, "radio_fetch", 12 * 1024, nullptr, 1, nullptr);
}

// ================= 在线封面（favicon）=================
// 后台任务下载图片原始字节流到 PSRAM，主线程 lv_timer 里 set_src（后台绝不碰 LVGL）。
// 双缓冲 ping-pong，下载期间 LVGL 仍可显示上一张，不会花屏。
constexpr size_t  kCoverBufSize = 48 * 1024;   // favicon 一般几 KB，48KB 足够
constexpr uint16_t kCoverW = 130, kCoverH = 130;

struct CoverSlot {
    uint8_t     *buf;       // PSRAM：图片原始字节（PNG/JPEG）
    size_t       len;
    lv_img_dsc_t dsc;
};
static CoverSlot s_cover[2] = {};
static int       s_cover_write_idx = 0;        // 后台任务写入的槽
static volatile int s_cover_pending = -1;      // 待显示槽：-1 无
static lv_timer_t *s_cover_timer = nullptr;
static volatile uint32_t s_cover_req_seq = 0;  // 请求序号，防旧任务结果覆盖新切台

bool cover_alloc(CoverSlot &c) {
    if (c.buf != nullptr) return true;
    c.buf = (uint8_t *)heap_caps_malloc(kCoverBufSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (c.buf == nullptr) return false;
    c.len = 0;
    memset(&c.dsc, 0, sizeof(c.dsc));
    c.dsc.header.cf = LV_COLOR_FORMAT_RAW;     // 原始字节流，LVGL decoder 自动识别 PNG/JPEG
    c.dsc.header.w  = kCoverW;
    c.dsc.header.h  = kCoverH;
    return true;
}

bool is_png(const uint8_t *b, size_t n) {
    return n > 8 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G';
}
bool is_jpeg(const uint8_t *b, size_t n) {
    return n > 3 && b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF;
}

struct CoverReq {
    char     url[256];
    uint32_t seq;
    int      slot;
};

void cover_download_task(void *arg) {
    CoverReq *req = static_cast<CoverReq *>(arg);
    CoverSlot &c  = s_cover[req->slot];
    size_t len = 0;
    bool ok = false;
    bool https = strncmp(req->url, "https://", 8) == 0;

    // client 必须堆分配并在删任务前按【具体类型】显式 delete：
    //   1) HTTPClient 只保存 client 指针，client 必须活到 GET/end 结束（栈对象放 if 块里会悬空）；
    //   2) vTaskDelete 不执行 C++ 析构，栈上的 WiFiClientSecure 的 mbedTLS 上下文无法释放 →
    //      每次切台泄漏几十 KB internal RAM（正是退出页面后 heap 少掉的 ~79KB）。
    //   注意 NetworkClient 析构非 virtual，不能基类指针 delete，必须保留具体类型分别 delete。
    WiFiClientSecure *sec   = nullptr;
    WiFiClient       *plain = nullptr;
    NetworkClient    *client;
    if (https) {
        sec = new WiFiClientSecure();
        sec->setInsecure();                     // 忽略证书校验（图标站点够用，省去 CA 存储）
        sec->setConnectionTimeout(6000);
        client = sec;
    } else {
        plain = new WiFiClient();
        client = plain;
    }

    HTTPClient http;
    bool begun = http.begin(*client, req->url);
    if (begun) {
        http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http.useHTTP10(true);                   // 避免 chunked，直接读原始字节流
        http.setTimeout(10000);
        http.setUserAgent("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36");
        if (http.GET() == HTTP_CODE_OK) {
            WiFiClient *stream = http.getStreamPtr();
            while (http.connected() && len < kCoverBufSize) {
                int avail = stream->available();
                if (avail <= 0) { delay(2); continue; }
                int got = stream->read(c.buf + len, kCoverBufSize - len);
                if (got <= 0) break;
                len += (size_t)got;
            }
        }
        http.end();
    }
    if (sec) delete sec; else delete plain;     // 按具体类型析构，确保 mbedTLS 上下文释放

    if (is_png(c.buf, len) || is_jpeg(c.buf, len)) {
        c.len = len;
        c.dsc.data      = c.buf;
        c.dsc.data_size = len;
        ok = true;
    }
    printf("[radio] cover %s len=%d %s\n", req->url, (int)len, ok ? "OK" : "bad/fail");
    // 只让最新请求的结果生效，旧任务下载完直接丢弃
    if (req->seq == s_cover_req_seq) s_cover_pending = ok ? req->slot : -2;  // -2=恢复默认封面
    free(req);
    vTaskDelete(nullptr);
}

// 只能在主线程（LVGL timer）里调用
void cover_timer_cb(lv_timer_t *timer) {
    (void)timer;
    int slot = s_cover_pending;
    if (slot == -1) return;
    s_cover_pending = -1;
    if (slot == -2) {
        lv_image_set_src(guider_ui.screen_radio_img_cover, &_station_artwork_130_RGB565A8_130x130);
    } else {
        lv_image_set_src(guider_ui.screen_radio_img_cover, &s_cover[slot].dsc);
        s_cover_write_idx = 1 - slot;           // 下次后台任务写另一个槽
    }
    lv_obj_invalidate(guider_ui.screen_radio_img_cover);
}

// 切台时请求封面；favicon 为空则立即恢复内置封面
void request_cover(const char *favicon) {
    if (guider_ui.screen_radio_img_cover == nullptr) return;
    uint32_t seq = ++s_cover_req_seq;
    if (favicon == nullptr || favicon[0] == '\0') {
        s_cover_pending = -2;                   // 无图标：恢复内置封面
        return;
    }
    if (!cover_alloc(s_cover[0]) || !cover_alloc(s_cover[1])) {
        printf("[radio] cover buf alloc failed\n");
        return;
    }
    CoverReq *req = (CoverReq *)malloc(sizeof(CoverReq));
    if (req == nullptr) return;
    snprintf(req->url, sizeof(req->url), "%s", favicon);
    req->seq  = seq;
    req->slot = s_cover_write_idx;
    if (s_cover_timer == nullptr)
        s_cover_timer = lv_timer_create(cover_timer_cb, 50, nullptr);
    // 独立任务 + 内部栈（HTTPS 的 mbedTLS 握手较吃栈，给 16KB）
    xTaskCreate(cover_download_task, "radio_cover", 16 * 1024, req, 1, nullptr);
}

} // namespace

Radio& Radio::GetInstance() {
    static Radio instance;
    return instance;
}

void Radio::Init() {
      playing_ = false;
      current_index_ = 0;
}

/* 把当前台名/状态/播放键刷到播放页（screen_radio） */
void Radio::ui_refresh() {
    lv_label_set_text(guider_ui.screen_radio_label_radio_name, s_active[current_index_].name);
}

/* 启动播放引擎（复用音乐页那套：静态解码任务 + PSRAM 缓冲 + PCM 直写 ES8311） */
bool Radio::ensure_engine() {
    if (music_audio.is_active()) return true;
    if (!music_audio.begin()) {
        printf("[radio] audio engine start failed\n");
        return false;
    }
    return true;
}

void Radio::TogglePlay() {
    if (playing_) {
        // 暂停：解码任务停读网络、DMA 排空成静音；恢复时会丢弃积压数据保持实时
        music_audio.set_paused(true);
        playing_ = false;
    } else if (music_audio.is_active() && music_audio.is_stream()) {
        music_audio.set_paused(false);
        playing_ = true;
    } else {
        PlayStation(current_index_);   // 还没起播过（或引擎已退出）：直接开播当前台
        return;
    }
     lv_label_set_text(guider_ui.screen_radio_label_radio_name, s_active[current_index_].name);
}

void Radio::PlayStation(size_t index) {
    if (s_count == 0) return;
    current_index_ = index % s_count;
    lv_obj_add_state(guider_ui.screen_radio_imgbtn_playing, LV_STATE_CHECKED);
    if (WiFi.status() != WL_CONNECTED) {
        playing_ = false;
        show_toast(lv_screen_active(), "WIFI未连接!");
        return;
    }
    if (!ensure_engine()) {
        playing_ = false;
        show_toast(lv_screen_active(), "音频初始化失败");
        return;
    }

    playing_ = true;
    music_audio.play_stream(s_active[current_index_].url);
    printf("[radio] play %s -> %s\n", s_active[current_index_].name, s_active[current_index_].url);
    lv_label_set_text(guider_ui.screen_radio_label_radio_name, s_active[current_index_].name);
    request_cover(s_active[current_index_].favicon);   // 后台下载并显示在线封面
}

void Radio::radio_screen_load(SCREEN_LOAD_STAUS status){
    if (status == LOADED) {
        lv_obj_set_style_text_font(guider_ui.screen_radio_label_radio_name, &font_puhui_16_4, LV_PART_MAIN | LV_STATE_DEFAULT);
        start_fetch_once();              // 进页面后台拉取在线电台列表（失败则空列表，下次重试）
    } else {
        // 退页面：停流 + 释放解码任务，codec 恢复默认 16k 单声道给 AI_VOX 用
        StopPlay();
        music_audio.end();
        playing_ = false;
    }
}

void Radio::StopPlay() {
    music_audio.set_paused(false);
    music_audio.stop_current(500);   // 等解码任务退出当前流、释放网络与解码器
}

void radio_win_load(SCREEN_LOAD_STAUS status) {
    auto& radio = Radio::GetInstance();
    radio.radio_screen_load(status);
}

/* 供 events_init.c（C 文件）调用的播放页动作 */
void radio_prev(void) {
    if (s_count == 0) return;
    auto& radio = Radio::GetInstance();
    radio.PlayStation((radio.GetCurrentIndex() + s_count - 1) % s_count);   // 切台即播放
}

void radio_next(void) {
    if (s_count == 0) return;
    auto& radio = Radio::GetInstance();
    radio.PlayStation((radio.GetCurrentIndex() + 1) % s_count);
}

void radio_toggle_play(void) {
    Radio::GetInstance().TogglePlay();
}
