#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <FS.h>

#include "record_vol.h"
#include "ESP32_board.h"
#include "SD_MMC.h"
#include "music_audio.h"
#include "src/generated/gui_guider.h"
#include "src/generated/events_init.h"
#include "src/custom/custom.h"
#include "src/custom/confirm_dialog.h"

// ================= 录音功能页 =================
// UI 完全由 GUI Guider 提供（setup_scr_screen_record_vol.c），本文件不自建/不隐藏任何控件：
//   频谱 → screen_record_vol_cont_wave；列表 → screen_record_vol_list_records。
//   按钮事件由 events_init.c 绑定到 custom.h 的 5 个函数。
// 音频链路：ES8311::OpenInput(16000)+Read → 44B WAV 头+PCM → /record/rec_NNNN.wav；
//           播放 OpenOutput+Write，按 s_speed_idx 重采样变速。
// 波形算法：滑动窗口 + 固定参考电平 + 硬噪声门限 + 指数平滑。
//           静音（包络低于门限）画细线不动，避免 AGC 把底噪放大成满幅跳动。

namespace {

constexpr uint32_t kSampleRate = 16000;
constexpr size_t   kSamplesPerRead = 320;
constexpr uint32_t kMaxRecordMs = 10 * 60 * 1000;
constexpr uint32_t kUiTimerMs = 50;
constexpr int      kLevelBars = 32;                 // 频谱竖条数（适配 cont_wave 宽 210）
constexpr int      kListMax = 30;
constexpr const char *kRecDir = "/record";           // SD_MMC API（写/删/读 WAV）
constexpr const char *kRecLvDir = "S:/record";       // LVGL lv_fs（scanDirEach 扫描）
constexpr const char *kRecPrefix = "rec_";
constexpr const char *kRecExt = ".wav";
constexpr uint32_t kWaveColor = 0xFF5A4E;           // 频谱橙红（参考图）
// 波形幅值标定：低于噪声门限的帧视为静音（画细线），高于则按满量程线性映射。
constexpr uint32_t kNoiseFloor = 300;                // 底噪门限（原始包络），静音不显示
constexpr uint32_t kFullScale  = 6000;               // 满幅参考（正常说话峰值附近）

// ---- 运行状态 ----
volatile bool     s_recording = false;
volatile bool     s_playing = false;
volatile bool     s_stop_req = false;
volatile bool     s_busy = false;
volatile uint32_t s_elapsed_ms = 0;
volatile uint16_t s_level[kLevelBars] = {0};        // 滑动窗口：每帧包络幅值 0..32767
volatile uint8_t  s_level_head = 0;                 // 环形写指针（新帧入、旧帧出）
volatile bool     s_list_dirty = false;
int               s_speed_idx = 1;                  // 0:.5 1:1 2:1.5 3:2
static const float kSpeeds[] = {0.5f, 1.0f, 1.5f, 2.0f};

// ---- 本地状态（不自建控件） ----
int       s_display[kLevelBars] = {0};              // 平滑后的显示幅度
lv_obj_t *s_wave_bar[kLevelBars] = {nullptr};       // 画在 cont_wave 内的频谱条
lv_timer_t *s_ui_timer = nullptr;
TaskHandle_t s_task_handle = nullptr;

MusicPathList s_files;
char s_play_path[128] = {0};

// ---------- WAV 头 ----------
struct WavHeader {
    char   riff[4]; uint32_t riff_size; char wave[4]; char fmt[4];
    uint32_t fmt_size; uint16_t audio_fmt; uint16_t channels;
    uint32_t sample_rate; uint32_t byte_rate; uint16_t block_align; uint16_t bits;
    char   data[4]; uint32_t data_size;
} __attribute__((packed));

static void fill_wav_header(WavHeader &h, uint32_t data_bytes) {
    memcpy(h.riff, "RIFF", 4); h.riff_size = 36 + data_bytes;
    memcpy(h.wave, "WAVE", 4); memcpy(h.fmt, "fmt ", 4); h.fmt_size = 16;
    h.audio_fmt = 1; h.channels = 1; h.sample_rate = kSampleRate;
    h.byte_rate = kSampleRate * 2; h.block_align = 2; h.bits = 16;
    memcpy(h.data, "data", 4); h.data_size = data_bytes;
}

// ---------- 扫描/时长 ----------
static bool rec_path_sink(void *ctx, const char *name) {
    return static_cast<MusicPathList *>(ctx)->push(name);
}
static void scan_files() {
    s_files.clear();
    board.scanDirEach(kRecLvDir, rec_path_sink, &s_files, MP3_TYPE);
}
static uint32_t wav_duration_ms(const char *full_path) {
    File f = SD_MMC.open(full_path, FILE_READ);
    if (!f) return 0;
    WavHeader h;
    size_t n = f.read((uint8_t *)&h, sizeof(h));
    f.close();
    if (n < sizeof(h) || memcmp(h.riff, "RIFF", 4) != 0 ||
        memcmp(h.wave, "WAVE", 4) != 0 || h.byte_rate == 0) return 0;
    return (uint64_t)h.data_size * 1000 / h.byte_rate;
}

// 从 PCM 块算原始包络峰值（0..32767），归一化放到显示时做，自适应麦克风灵敏度
static uint16_t pcm_level(const int16_t *pcm, size_t n) {
    uint32_t peak = 0;
    for (size_t i = 0; i < n; ++i) {
        int32_t v = pcm[i] < 0 ? -(int32_t)pcm[i] : (int32_t)pcm[i];
        if ((uint32_t)v > peak) peak = (uint32_t)v;
    }
    if (peak > 32767) peak = 32767;
    return (uint16_t)peak;
}

// ---------- 录音任务 ----------
static void record_task(void *arg) {
    (void)arg;
    auto dev = board.getAudioDeviceEs8311();
    if (!dev || !dev->OpenInput(kSampleRate)) {
        s_recording = false; s_busy = false; s_task_handle = nullptr;
        vTaskDelete(nullptr); return;
    }
    char name[64], path[128];
    int next = 1;
    while (next <= 9999) {
        snprintf(name, sizeof(name), "%s%04d%s", kRecPrefix, next, kRecExt);
        snprintf(path, sizeof(path), "%s/%s", kRecDir, name);
        if (!SD_MMC.exists(path)) break;
        ++next;
    }
    if (!SD_MMC.exists(kRecDir)) SD_MMC.mkdir(kRecDir);
    File f = SD_MMC.open(path, FILE_WRITE);
    if (!f) {
        dev->CloseInput();
        s_recording = false; s_busy = false; s_task_handle = nullptr;
        vTaskDelete(nullptr); return;
    }
    WavHeader header;
    fill_wav_header(header, 0);
    f.write((const uint8_t *)&header, sizeof(header));

    static int16_t pcm[kSamplesPerRead];
    uint32_t total_bytes = 0;
    s_elapsed_ms = 0;
    while (!s_stop_req && s_elapsed_ms < kMaxRecordMs) {
        size_t got = dev->Read(pcm, kSamplesPerRead);
        if (got == 0) { vTaskDelay(1); continue; }
        f.write((const uint8_t *)pcm, got * sizeof(int16_t));
        total_bytes += got * sizeof(int16_t);
        s_elapsed_ms = (uint64_t)total_bytes * 1000 / (kSampleRate * 2);
        s_level[s_level_head] = pcm_level(pcm, got);
        s_level_head = (s_level_head + 1) % kLevelBars;
    }
    fill_wav_header(header, total_bytes);
    f.seek(0);
    f.write((const uint8_t *)&header, sizeof(header));
    f.close();
    dev->CloseInput();
    if (total_bytes > sizeof(WavHeader)) s_list_dirty = true;
    s_recording = false; s_busy = false; s_task_handle = nullptr;
    vTaskDelete(nullptr);
}

// ---------- 播放任务（按 s_speed_idx 重采样变速） ----------
static void play_task(void *arg) {
    (void)arg;
    File f = SD_MMC.open(s_play_path, FILE_READ);
    if (!f) {
        s_playing = false; s_busy = false; s_task_handle = nullptr;
        vTaskDelete(nullptr); return;
    }
    WavHeader header;
    size_t hn = f.read((uint8_t *)&header, sizeof(header));
    if (hn < sizeof(header) || memcmp(header.riff, "RIFF", 4) != 0 ||
        memcmp(header.wave, "WAVE", 4) != 0) {
        f.close(); s_playing = false; s_busy = false; s_task_handle = nullptr;
        vTaskDelete(nullptr); return;
    }
    uint32_t data_bytes = header.data_size;
    uint32_t rate = header.sample_rate ? header.sample_rate : kSampleRate;
    auto dev = board.getAudioDeviceEs8311();
    if (!dev || !dev->OpenOutput(rate)) {
        f.close(); s_playing = false; s_busy = false; s_task_handle = nullptr;
        vTaskDelete(nullptr); return;
    }
    float speed = kSpeeds[s_speed_idx];
    static int16_t pcm[kSamplesPerRead];
    static int16_t out[kSamplesPerRead * 2];
    uint32_t done_bytes = 0;
    s_elapsed_ms = 0;
    while (!s_stop_req && done_bytes < data_bytes) {
        size_t want = kSamplesPerRead * sizeof(int16_t);
        if (data_bytes - done_bytes < want) want = data_bytes - done_bytes;
        size_t got = f.read((uint8_t *)pcm, want);
        if (got == 0) break;
        size_t in_n = got / sizeof(int16_t);
        size_t out_n = (size_t)(in_n / speed);
        if (out_n < 1) out_n = 1;
        if (out_n > kSamplesPerRead * 2) out_n = kSamplesPerRead * 2;
        for (size_t j = 0; j < out_n; ++j) {
            size_t src = (size_t)(j * speed);
            if (src >= in_n) src = in_n - 1;
            out[j] = pcm[src];
        }
        dev->Write(out, out_n);
        done_bytes += got;
        s_elapsed_ms = (uint64_t)done_bytes * 1000 / (rate * 2);
        s_level[s_level_head] = pcm_level(pcm, in_n);
        s_level_head = (s_level_head + 1) % kLevelBars;
    }
    f.close();
    dev->CloseOutput();
    s_playing = false; s_busy = false; s_task_handle = nullptr;
    vTaskDelete(nullptr);
}

// ---------- 任务启停 ----------
static void start_record() {
    if (s_busy) return;
    s_busy = true; s_stop_req = false; s_recording = true; s_elapsed_ms = 0;
    memset((void *)s_level, 0, sizeof(s_level));
    memset(s_display, 0, sizeof(s_display));
    s_level_head = 0;
    xTaskCreate(record_task, "rec_task", 4096, nullptr, 2, &s_task_handle);
}
static void stop_current() {
    if (!s_busy) return;
    s_stop_req = true;
    for (int i = 0; i < 40 && s_task_handle != nullptr; ++i) vTaskDelay(1);
    s_stop_req = false;
}
static void start_play(int idx) {
    if (s_busy || idx < 0 || (size_t)idx >= s_files.size()) return;
    snprintf(s_play_path, sizeof(s_play_path), "%s/%s", kRecDir, s_files.at(idx));
    s_busy = true; s_stop_req = false; s_playing = true; s_elapsed_ms = 0;
    memset((void *)s_level, 0, sizeof(s_level));
    memset(s_display, 0, sizeof(s_display));
    s_level_head = 0;
    xTaskCreate(play_task, "play_task", 4096, nullptr, 2, &s_task_handle);
}
// 删除确认弹窗回调：user_data 是创建时快照的文件名（new String），这里接管并释放。
// 按名字重新定位，避免弹窗期间列表变化导致用旧索引删错文件。
static void del_dialog_callback(bool is_confirm, void *user_data) {
    String *name_ptr = static_cast<String *>(user_data);
    String name = name_ptr ? *name_ptr : String();
    delete name_ptr;
    if (!is_confirm || name.isEmpty()) return;
    if (s_busy) { show_toast(lv_scr_act(), "播放/录音中，无法删除"); return; }

    int index = -1;
    for (size_t i = 0; i < s_files.size(); ++i) {
        if (strcmp(s_files.at(i), name.c_str()) == 0) { index = (int)i; break; }
    }
    if (index < 0) { show_toast(lv_scr_act(), "文件不存在"); return; }

    char path[160];
    snprintf(path, sizeof(path), "%s/%s", kRecDir, s_files.at(index));
    if (!SD_MMC.remove(path)) { show_toast(lv_scr_act(), "删除失败"); return; }
    s_files.remove_at((size_t)index);
    s_list_dirty = true;
    show_toast(lv_scr_act(), "删除成功");
}

// ================= 复用 GUI Guider 控件 =================

// 频谱条：只在 cont_wave 内创建，不动其它任何控件
static void build_wave_bars() {
    for (int i = 0; i < kLevelBars; ++i) s_wave_bar[i] = nullptr;
    lv_obj_t *wave = guider_ui.screen_record_vol_cont_wave;
    if (wave == nullptr) return;
    const int mid_y = 67;                    // cont_wave 高 135 的中线
    for (int i = 0; i < kLevelBars; ++i) {
        lv_obj_t *bar = lv_obj_create(wave);
        lv_obj_set_size(bar, 3, 2);
        lv_obj_set_pos(bar, 9 + i * 6, mid_y);
        lv_obj_set_style_bg_color(bar, lv_color_hex(kWaveColor), 0);
        lv_obj_set_style_bg_opa(bar, 255, 0);
        lv_obj_set_style_border_width(bar, 0, 0);
        lv_obj_set_style_radius(bar, 1, 0);
        lv_obj_set_style_pad_all(bar, 0, 0);
        lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
        s_wave_bar[i] = bar;
    }
}

// 列表 item 点击 → 播放并自动隐藏 list
static void on_item_click(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    lv_obj_t *item = static_cast<lv_obj_t *>(lv_event_get_target(e));
    int idx = (int)(intptr_t)lv_obj_get_user_data(item);
    lv_obj_add_flag(guider_ui.screen_record_vol_list_records, LV_OBJ_FLAG_HIDDEN);
    start_play(idx);
}
// item 最右侧删除按钮 → 弹确认框（不隐藏列表，取消可继续操作）
static void on_del_click(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    lv_event_stop_bubbling(e);              // 阻止冒泡触发 item 播放
    if (s_busy) { show_toast(lv_scr_act(), "播放/录音中，无法删除"); return; }
    lv_obj_t *btn = static_cast<lv_obj_t *>(lv_event_get_target(e));
    int idx = (int)(intptr_t)lv_obj_get_user_data(btn);
    if (idx < 0 || (size_t)idx >= s_files.size()) return;
    // 快照文件名：弹窗期间列表可能被刷新，用名字定位才不会删错
    String *name = new String(s_files.at(idx));
    confirm_dialog_create(lv_layer_top(), "删除", "确认", "取消", del_dialog_callback, name);
}

// 填充列表（由 events_init 的 label_list 点击调用 record_list() 触发）
static void build_record_list() {
    lv_obj_t *list = guider_ui.screen_record_vol_list_records;
    if (list == nullptr) return;
    lv_obj_clean(list);                      // 清掉 GUI Guider 的示例 item0
    scan_files();
    int n = (int)s_files.size();
    if (n > kListMax) n = kListMax;
    if (n == 0) {
        lv_obj_t *item = lv_list_add_button(list, nullptr, "暂无录音");
        lv_obj_clear_flag(item, LV_OBJ_FLAG_CLICKABLE);
        return;
    }
    for (int i = 0; i < n; ++i) {
        const char *fn = s_files.at(i);
        char label[64];
        const char *dot = strrchr(fn, '.');
        int name_len = dot ? (int)(dot - fn) : (int)strlen(fn);
        const char *base = fn;
        if (strncmp(fn, kRecPrefix, 4) == 0) { base = fn + 4; name_len -= 4; }
        snprintf(label, sizeof(label), "录音_%.*s", name_len, base);

        lv_obj_t *item = lv_list_add_button(list, LV_SYMBOL_AUDIO, label);
        // list 默认字体 montserrat 无中文 → 把 item 的文字 label 换成中文字体
        lv_obj_t *txt = lv_obj_get_child(item, -1);
        if (txt != nullptr) lv_obj_set_style_text_font(txt, &font_puhui_16_4, 0);
        lv_obj_set_user_data(item, (void *)(intptr_t)i);
        lv_obj_add_event_cb(item, on_item_click, LV_EVENT_CLICKED, nullptr);

        // 最右侧删除按钮（LV_SYMBOL_TRASH）
        lv_obj_t *del = lv_btn_create(item);
        lv_obj_set_size(del, 24, 24);
        lv_obj_align(del, LV_ALIGN_RIGHT_MID, -2, 0);
        lv_obj_set_style_bg_opa(del, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(del, 0, 0);
        lv_obj_set_style_shadow_width(del, 0, 0);
        lv_obj_t *dl = lv_label_create(del);
        lv_label_set_text(dl, LV_SYMBOL_TRASH);
        lv_obj_set_style_text_font(dl, &lv_font_montserratMedium_12, 0);
        lv_obj_set_style_text_color(dl, lv_color_hex(0xFF6B6B), 0);
        lv_obj_center(dl);
        lv_obj_set_user_data(del, (void *)(intptr_t)i);
        lv_obj_add_event_cb(del, on_del_click, LV_EVENT_CLICKED, nullptr);
    }
}

// ---------- LVGL 刷新（只更新生成控件的内容，不改样式/布局） ----------
static void ui_timer_cb(lv_timer_t *timer) {
    (void)timer;

    // 计时（label_count_time 是生成控件）
    uint32_t sec = s_elapsed_ms / 1000;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02u:%02u", (unsigned)(sec / 60), (unsigned)(sec % 60));
    if (guider_ui.screen_record_vol_label_count_time != nullptr)
        lv_label_set_text(guider_ui.screen_record_vol_label_count_time, buf);

    // 状态文字（生成控件的字体是 montserrat，用 ASCII 避免中文乱码）
    lv_obj_t *status = guider_ui.screen_record_vol_label_status;
    if (status != nullptr) {
        if (s_recording) lv_label_set_text(status, "REC...");
        else if (s_playing) {
            char sb[24];
            snprintf(sb, sizeof(sb), "PLAY x%.1f", kSpeeds[s_speed_idx]);
            lv_label_set_text(status, sb);
        } else lv_label_set_text(status, "READY");
    }

    // 声纹波形：滑动窗口 + 固定参考电平 + 硬噪声门限 + 指数平滑
    // 静音帧（包络 < kNoiseFloor）直接画细线，绝不放大底噪 → 不说话时不跳。
    const int mid_y = 67;
    const int max_amp = 60;                  // 单侧最大高度（cont_wave 高 135）
    bool active = s_recording || s_playing;
    for (int i = 0; i < kLevelBars; ++i) {
        if (s_wave_bar[i] == nullptr) continue;
        int target = 2;                       // 默认/静音：细线
        if (active) {
            int sidx = (int)(s_level_head - 1 - i + kLevelBars) % kLevelBars;
            uint32_t peak = s_level[sidx];
            if (peak > kNoiseFloor) {
                // 线性映射到 2..max_amp，超出满量程钳到 max_amp
                uint32_t norm = (peak - kNoiseFloor) * max_amp / (kFullScale - kNoiseFloor);
                if (norm < 2) norm = 2;
                if (norm > (uint32_t)max_amp) norm = max_amp;
                target = (int)norm;
            }
        }
        // 指数平滑：上升快、下降慢，单帧噪声被平滑但真实声音响应及时
        if (target > s_display[i]) s_display[i] += (target - s_display[i]) / 2 + 1;
        else                       s_display[i] -= (s_display[i] - target) / 3 + 1;
        if (s_display[i] < 2) s_display[i] = 2;
        if (s_display[i] > max_amp) s_display[i] = max_amp;
        int amp = s_display[i];
        lv_obj_set_height(s_wave_bar[i], amp * 2);
        lv_obj_set_y(s_wave_bar[i], mid_y - amp);
    }

    // 录音完成/删除 → 若 list 可见则刷新
    if (s_list_dirty) {
        s_list_dirty = false;
        lv_obj_t *list = guider_ui.screen_record_vol_list_records;
        if (list != nullptr && !lv_obj_has_flag(list, LV_OBJ_FLAG_HIDDEN)) build_record_list();
        else scan_files();
    }
}

}  // namespace

// ================= custom.h（C 链接） =================
extern "C" void volume_recording() {
    if (s_recording || s_playing) stop_current();
    else start_record();
}
extern "C" void volume_stop() { stop_current(); }
extern "C" void volume_acc() { if (s_speed_idx < 3) ++s_speed_idx; }
extern "C" void volume_dec() { if (s_speed_idx > 0) --s_speed_idx; }
extern "C" void record_list() { build_record_list(); }

// ================= 对外接口 =================
void record_vol_screen_load(SCREEN_LOAD_STAUS loadStatus) {
    if (loadStatus == LOADED) {
        build_wave_bars();
        if (s_ui_timer != nullptr) lv_timer_delete(s_ui_timer);
        s_ui_timer = lv_timer_create(ui_timer_cb, kUiTimerMs, nullptr);
        scan_files();
    } else {
        stop_current();
        if (s_ui_timer != nullptr) {
            lv_timer_delete(s_ui_timer);
            s_ui_timer = nullptr;
        }
        for (int i = 0; i < kLevelBars; ++i) s_wave_bar[i] = nullptr;
        s_files.clear();
    }
}
