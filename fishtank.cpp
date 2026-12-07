#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cmath>
#include <cstring>

#include "fishtank.h"
#include "fishtank_sprites.h"
#include "chat_robot.h"
#include "src/generated/gui_guider.h"
#include "src/generated/events_init.h"
#include "src/custom/custom.h"

// ================= 赛博鱼缸 =================
// 渲染策略：静态背景（水体渐变 + 沙底 + 水草）之上叠 sprite 图，
// 每帧只 lv_obj_set_pos 移动小块区域，LVGL 局部重绘，15fps 下 CPU 占用极低。
// 生物精灵与水草：原型图经 tools/fishtank_preview/make_sprites.py 抠背景/
// 缩放 + 形变出 10 帧动画，编成 ARGB8888 C 数组（Flash，朝右），
// 生物朝左版本运行时镜像到 PSRAM；运行时轮播帧：摆尾/扇翼/划鳍/伞体脉动/水草摆动。
// 气泡/鱼食/主屏图标仍为运行时程序化生成。
// 行为：按物种分化 —— 小丑鱼成群抢食、魔鬼鱼慢速大弧线滑翔、
// 海龟贴底慢爬、水母上下脉动漂浮（不进食）；AI 通过 MCP 投喂/查状态。

namespace {

constexpr int kTankX0 = 6, kTankX1 = 226;    // 生物水平活动范围（精灵左上角坐标）
constexpr int kTankY0 = 40, kTankY1 = 264;   // 顶栏占 y<30，沙底从 y=286 起
constexpr int kFishCount = 7;                // 3 小丑鱼 + 魔鬼鱼 + 海龟 + 2 水母
constexpr int kBubbleCount = 5;
constexpr int kFoodMax = 6;
constexpr int kTickMs = 66;                  // ~15fps
constexpr int kSpFrameCount = 10;            // 每物种 10 帧游动动画（离线形变生成）
constexpr float kHungryLevel = 60.0f;        // "很饿"阈值
constexpr float kMidLevel = 25.0f;           // "有点饿"阈值
constexpr uint32_t kFeedFrenzyMs = 8000;     // 撒食后的群体兴奋期：无视饥饿直接冲刺

enum Species { kSpClownfish = 0, kSpManta, kSpTurtle, kSpJellyfish, kSpCount };

// 各物种行为参数：巡游/追食/冲刺速度、转向惯性、活动纵深、是否追食
struct Behavior {
    float cruise, chase, sprint, turn;
    float y_min, y_max;
    bool chases_food;
};
static const Behavior kBhv[kSpCount] = {
    {22.0f, 38.0f, 52.0f, 0.12f,   46.0f, 196.0f, true},   // 小丑鱼 34x24：灵活、成群抢食；撒食瞬间冲刺 52
    {14.0f,  0.0f,  0.0f, 0.035f,  55.0f, 205.0f, false},  // 魔鬼鱼 100x100（等比居中留白 21px，鱼身底 284 不探进沙里）
    { 9.0f, 15.0f, 20.0f, 0.07f,  192.0f, 240.0f, true},   // 海龟（8px 透明边，前鳍大幅划水）：贴底慢爬
    { 5.0f,  0.0f,  0.0f, 0.05f,   60.0f, 226.0f, false},  // 水母 26x36：脉动漂浮，不追食
};

// ---- ARGB8888 精灵 ----
struct RtImg {
    lv_image_dsc_t dsc;
    uint32_t *buf;
};

// 每种生物：10 帧朝右原图（Flash 静态数组）+ 10 帧运行时镜像的朝左图（PSRAM）
struct SpeciesAsset {
    lv_image_dsc_t right[kSpFrameCount];
    RtImg left[kSpFrameCount];
    int w, h;
    uint32_t frame_ms;       // 帧间隔（水母帧由脉动相位驱动，不用这个值）
};
SpeciesAsset s_species[kSpCount];
RtImg s_bubble_img;
RtImg s_food_img;
lv_image_dsc_t s_plant_dsc[kSpFrameCount];   // 水草 10 帧（Flash 静态，无需镜像）
lv_obj_t *s_plant_obj[3] = {nullptr, nullptr, nullptr};
int s_plant_frame[3] = {0, 3, 6};            // 三丛起始帧错开，摆动不同步
uint32_t s_plant_last_ms = 0;
RtImg s_icon_img;            // 主屏 50×50 入口图标（程序化小鱼 + 气泡）
bool s_assets_ready = false;

uint32_t argb(uint32_t rgb, uint8_t a, float shade = 1.0f) {
    int r = (int)(((rgb >> 16) & 0xFF) * shade);
    int g = (int)(((rgb >> 8) & 0xFF) * shade);
    int b = (int)((rgb & 0xFF) * shade);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

bool make_img(RtImg &img, int w, int h) {
    img.buf = (uint32_t *)heap_caps_calloc((size_t)w * h, 4, MALLOC_CAP_SPIRAM);
    if (img.buf == nullptr) return false;
    memset(&img.dsc, 0, sizeof(img.dsc));
    img.dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    img.dsc.header.cf = LV_COLOR_FORMAT_ARGB8888;
    img.dsc.header.w = (uint32_t)w;
    img.dsc.header.h = (uint32_t)h;
    img.dsc.header.stride = (uint32_t)(w * 4);
    img.dsc.data_size = (uint32_t)w * h * 4;
    img.dsc.data = (const uint8_t *)img.buf;
    return true;
}

inline void put(uint32_t *buf, int w, int h, int x, int y, uint32_t c) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    buf[y * w + x] = c;
}

// 画一条朝右的小鱼（椭圆身 + 三角尾 + 背鳍 + 眼），仅用于主屏入口图标
void paint_fish(uint32_t *buf, int bw, int bh,
                float cx, float cy, float rx, float ry, uint32_t body_rgb) {
    for (int y = 0; y < bh; ++y) {
        for (int x = 0; x < bw; ++x) {
            const float nx = (x - cx) / rx, ny = (y - cy) / ry;
            const float d = nx * nx + ny * ny;
            if (d <= 1.0f) {
                float shade = 1.0f - 0.18f * ny;               // 上亮下暗
                if (d > 0.80f) shade *= 0.85f;                 // 边缘压暗出轮廓
                put(buf, bw, bh, x, y, argb(body_rgb, 255, shade));
            }
        }
    }
    // 尾巴（身体左缘向左展开的三角）
    const float bx = cx - rx;
    const int tail_len = (int)(rx * 0.85f);
    for (int i = 0; i < tail_len; ++i) {
        const float t = (float)i / tail_len;
        const int half = (int)(ry * 0.85f * (1.0f - 0.7f * t)) + 1;
        const uint32_t c = argb(body_rgb, 255, 0.78f - 0.10f * t);
        for (int y = (int)cy - half; y <= (int)cy + half; ++y) {
            put(buf, bw, bh, (int)bx - 1 - i, y, c);
        }
    }
    // 背鳍（顶部小三角）
    const int fin_top = (int)(cy - ry);
    for (int i = 0; i < 3; ++i) {
        const uint32_t c = argb(body_rgb, 255, 0.80f);
        put(buf, bw, bh, (int)cx - i, fin_top - 1 - i, c);
        put(buf, bw, bh, (int)cx - i - 1, fin_top - 1 - i, c);
    }
    // 眼睛（2×2 黑 + 左上 1px 高光）
    const int ex = (int)(cx + rx * 0.55f), ey = (int)(cy - ry * 0.30f);
    put(buf, bw, bh, ex, ey, 0xFF101418);
    put(buf, bw, bh, ex + 1, ey, 0xFF101418);
    put(buf, bw, bh, ex, ey + 1, 0xFF101418);
    put(buf, bw, bh, ex + 1, ey + 1, 0xFF101418);
    put(buf, bw, bh, ex, ey, 0xFFF8FAFF);
}

void draw_bubble(RtImg &img) {
    const int s = 9;
    if (!make_img(img, s, s)) return;
    const float c = 4.0f;
    for (int y = 0; y < s; ++y) {
        for (int x = 0; x < s; ++x) {
            const float dx = x - c, dy = y - c;
            const float d = sqrtf(dx * dx + dy * dy);
            if (d <= 3.8f) {
                if (x == 2 && y == 2)      img.buf[y * s + x] = argb(0xFFFFFF, 255);
                else if (d > 2.4f)         img.buf[y * s + x] = argb(0xDFF6FF, 190);
                else                       img.buf[y * s + x] = argb(0xDFF6FF, 70);
            }
        }
    }
}

void draw_food(RtImg &img) {
    const int s = 6;
    if (!make_img(img, s, s)) return;
    const float c = 2.5f;
    for (int y = 0; y < s; ++y) {
        for (int x = 0; x < s; ++x) {
            const float dx = x - c, dy = y - c;
            if (dx * dx + dy * dy <= 6.0f) {
                img.buf[y * s + x] = (x == 2 && y == 2) ? argb(0xFFE29A, 255)
                                                        : argb(0xFFA53E, 255);
            }
        }
    }
}

void draw_icon(RtImg &img) {
    if (!make_img(img, 50, 50)) return;
    paint_fish(img.buf, 50, 50, 27.0f, 28.0f, 13.5f, 9.0f, 0xFF8C42);
    // 右上角三颗渐小气泡，提示"这是鱼缸"
    const int bx[3] = {38, 44, 41};
    const int by[3] = {8, 15, 4};
    const int br[3] = {3, 2, 2};
    for (int k = 0; k < 3; ++k) {
        for (int y = -br[k]; y <= br[k]; ++y) {
            for (int x = -br[k]; x <= br[k]; ++x) {
                if (x * x + y * y <= br[k] * br[k]) {
                    put(img.buf, 50, 50, bx[k] + x, by[k] + y, argb(0xBFEFFF, 230));
                }
            }
        }
    }
}

void ensure_assets() {
    if (s_assets_ready) return;
    struct Src { const uint32_t *frames[kSpFrameCount]; int w, h; uint32_t frame_ms; } src[kSpCount] = {
        {{kSpriteClownfish_f0, kSpriteClownfish_f1, kSpriteClownfish_f2, kSpriteClownfish_f3,
          kSpriteClownfish_f4, kSpriteClownfish_f5, kSpriteClownfish_f6, kSpriteClownfish_f7,
          kSpriteClownfish_f8, kSpriteClownfish_f9},
         kSpriteClownfishW, kSpriteClownfishH, 70},    // 摆尾 0.7s 一周期
        {{kSpriteManta_f0, kSpriteManta_f1, kSpriteManta_f2, kSpriteManta_f3, kSpriteManta_f4,
          kSpriteManta_f5, kSpriteManta_f6, kSpriteManta_f7, kSpriteManta_f8, kSpriteManta_f9},
         kSpriteMantaW, kSpriteMantaH, 130},           // 双翼张合 1.3s 一周期（参考视频：缓缓大扇）
        {{kSpriteTurtle_f0, kSpriteTurtle_f1, kSpriteTurtle_f2, kSpriteTurtle_f3, kSpriteTurtle_f4,
          kSpriteTurtle_f5, kSpriteTurtle_f6, kSpriteTurtle_f7, kSpriteTurtle_f8, kSpriteTurtle_f9},
         kSpriteTurtleW, kSpriteTurtleH, 200},         // 前鳍划水 2.0s 一周期（参考视频：缓缓划动）
        {{kSpriteJellyfish_f0, kSpriteJellyfish_f1, kSpriteJellyfish_f2, kSpriteJellyfish_f3,
          kSpriteJellyfish_f4, kSpriteJellyfish_f5, kSpriteJellyfish_f6, kSpriteJellyfish_f7,
          kSpriteJellyfish_f8, kSpriteJellyfish_f9},
         kSpriteJellyfishW, kSpriteJellyfishH, 0},     // 帧与脉动相位同步
    };
    for (int sp = 0; sp < kSpCount; ++sp) {
        SpeciesAsset &a = s_species[sp];
        a.w = src[sp].w;
        a.h = src[sp].h;
        a.frame_ms = src[sp].frame_ms;
        for (int f = 0; f < kSpFrameCount; ++f) {
            // 朝右：直接引用 Flash 里的静态帧数组，零 PSRAM 占用
            lv_image_dsc_t &r = a.right[f];
            memset(&r, 0, sizeof(r));
            r.header.magic = LV_IMAGE_HEADER_MAGIC;
            r.header.cf = LV_COLOR_FORMAT_ARGB8888;
            r.header.w = (uint32_t)a.w;
            r.header.h = (uint32_t)a.h;
            r.header.stride = (uint32_t)(a.w * 4);
            r.data_size = (uint32_t)a.w * a.h * 4;
            r.data = (const uint8_t *)src[sp].frames[f];
            // 朝左：每帧运行时水平镜像（水母左右对称，仍用同一套）
            if (make_img(a.left[f], a.w, a.h)) {
                for (int y = 0; y < a.h; ++y) {
                    for (int x = 0; x < a.w; ++x) {
                        a.left[f].buf[y * a.w + x] =
                            src[sp].frames[f][y * a.w + (a.w - 1 - x)];
                    }
                }
            }
        }
    }
    // 水草 10 帧精灵：Flash 静态数组直接引用，与鱼一样零运行时生成
    static const uint32_t *const plant_src[kSpFrameCount] = {
        kSpritePlant_f0, kSpritePlant_f1, kSpritePlant_f2, kSpritePlant_f3,
        kSpritePlant_f4, kSpritePlant_f5, kSpritePlant_f6, kSpritePlant_f7,
        kSpritePlant_f8, kSpritePlant_f9};
    for (int f = 0; f < kSpFrameCount; ++f) {
        lv_image_dsc_t &d = s_plant_dsc[f];
        memset(&d, 0, sizeof(d));
        d.header.magic = LV_IMAGE_HEADER_MAGIC;
        d.header.cf = LV_COLOR_FORMAT_ARGB8888;
        d.header.w = kSpritePlantW;
        d.header.h = kSpritePlantH;
        d.header.stride = kSpritePlantW * 4;
        d.data_size = (uint32_t)kSpritePlantW * kSpritePlantH * 4;
        d.data = (const uint8_t *)plant_src[f];
    }
    draw_bubble(s_bubble_img);
    draw_food(s_food_img);
    draw_icon(s_icon_img);
    s_assets_ready = true;
}

// ---- 状态 ----
struct Creature {
    int species;
    float x, y, vx, vy;
    int facing;              // 0 朝右 1 朝左（水母固定 0）
    float hunger;            // 0~100，越大越饿（不进食的物种恒为 0）
    uint32_t next_turn_ms;
    uint32_t excite_ms;      // 喂食兴奋期截止时刻：期间无视饥饿直接冲刺抢食
    float tx, ty;            // 当前巡游目标点
    float anchor_y;          // 水母脉动中心
    float band_lo, band_hi;  // 水母各自的活动层（两只分层不打架）
    float phase;             // 水母脉动相位
    int frame;               // 当前动画帧 0..9
    uint32_t last_frame_ms;  // 上次切帧时间（水母不用）
};
struct Food { float x, y; bool alive; lv_obj_t *obj; };
struct Bubble { float x, base_x, y, speed, phase; };

// 缸内成员：三条小丑鱼成群、一只魔鬼鱼、一只海龟、两只水母（上下分层漂）
static const int kSpeciesOf[kFishCount] = {
    kSpClownfish, kSpClownfish, kSpClownfish, kSpManta, kSpTurtle, kSpJellyfish, kSpJellyfish
};

Creature s_fish[kFishCount];
Food s_foods[kFoodMax];
Bubble s_bubbles[kBubbleCount];
lv_obj_t *s_fish_obj[kFishCount];
lv_obj_t *s_bubble_obj[kBubbleCount];
lv_timer_t *s_timer = nullptr;
bool s_state_init = false;
volatile bool s_pending_feed = false;   // AI 投喂请求（MCP 线程置位，LVGL 线程消费）
portMUX_TYPE s_state_mux = portMUX_INITIALIZER_UNLOCKED;
uint32_t s_last_tick_ms = 0;

void init_state() {
    if (s_state_init) return;
    for (int i = 0; i < kFishCount; ++i) {
        Creature &c = s_fish[i];
        c.species = kSpeciesOf[i];
        const Behavior &bhv = kBhv[c.species];
        // 初始位置按序号分段散开，避免一开机全叠在中间
        c.x = kTankX0 + (i * 28 + random(0, 14)) % (kTankX1 - kTankX0 + 1);
        c.y = bhv.y_min + random(0, (int)(bhv.y_max - bhv.y_min));
        c.vx = random(0, 2) == 0 ? bhv.cruise : -bhv.cruise;
        c.vy = 0;
        c.facing = (c.species == kSpJellyfish) ? 0 : (c.vx >= 0 ? 0 : 1);  // 水母左右对称，不翻转
        c.hunger = bhv.chases_food ? random(0, 300) / 10.0f : 0.0f;
        c.next_turn_ms = 0;
        c.excite_ms = 0;
        c.tx = c.x;
        c.ty = c.y;
        c.anchor_y = c.y;
        // 两只水母上下分层：第一只在层上半段、第二只在下半段，脉动互不打架
        if (c.species == kSpJellyfish) {
            const float half = (bhv.y_max - bhv.y_min) * 0.5f;
            c.band_lo = (i == kFishCount - 1) ? bhv.y_min + half : bhv.y_min;
            c.band_hi = (i == kFishCount - 1) ? bhv.y_max : bhv.y_min + half;
            c.anchor_y = c.band_lo + random(0, (int)(c.band_hi - c.band_lo));
            c.y = c.anchor_y;
        } else {
            c.band_lo = bhv.y_min;
            c.band_hi = bhv.y_max;
        }
        c.phase = random(0, 628) / 100.0f;
        c.frame = random(0, kSpFrameCount);   // 各条错开起帧，动作不同步更像活物
        c.last_frame_ms = millis() - random(0, 400);
    }
    for (int i = 0; i < kBubbleCount; ++i) {
        Bubble &b = s_bubbles[i];
        b.base_x = 20 + random(0, 200);
        b.x = b.base_x;
        b.y = kTankY0 + random(0, 220);
        b.speed = 14.0f + random(0, 90) / 10.0f;
        b.phase = random(0, 628);
    }
    s_state_init = true;
}

lv_obj_t *make_food_obj(lv_obj_t *parent, const Food &food) {
    lv_obj_t *obj = lv_image_create(parent);
    lv_image_set_src(obj, &s_food_img.dsc);
    lv_obj_set_pos(obj, (int)food.x, (int)food.y);
    return obj;
}

// 找空位撒一颗鱼食（LVGL 线程调用；页面未加载时只登记状态，下次进页再挂控件）
void spawn_food(float x, float y) {
    for (int i = 0; i < kFoodMax; ++i) {
        if (s_foods[i].alive) continue;
        s_foods[i].x = x;
        s_foods[i].y = y;
        s_foods[i].alive = true;
        s_foods[i].obj = make_food_obj(guider_ui.screen_fishtank, s_foods[i]);
        return;
    }
}

void remove_food(int idx) {
    s_foods[idx].alive = false;
    if (s_foods[idx].obj != nullptr) {
        lv_obj_del(s_foods[idx].obj);
        s_foods[idx].obj = nullptr;
    }
}

// 生物间避让：中心距小于两者尺寸和的约 1/3 时，沿连线把重叠个体慢慢推开
//（渐近推力，不硬弹开；配合队形偏移解决"鱼叠成一团"）
void apply_separation(Creature &c, const SpeciesAsset &asset, float dt) {
    for (int j = 0; j < kFishCount; ++j) {
        if (&s_fish[j] == &c) continue;
        const Creature &o = s_fish[j];
        const SpeciesAsset &oa = s_species[o.species];
        const float dx = (c.x + asset.w * 0.5f) - (o.x + oa.w * 0.5f);
        const float dy = (c.y + asset.h * 0.5f) - (o.y + oa.h * 0.5f);
        const float d = sqrtf(dx * dx + dy * dy) + 0.001f;
        const float min_d = (asset.w + oa.w) * 0.32f;
        if (d < min_d) {
            const float push = (min_d - d) * 6.0f * dt;
            c.vx += dx / d * push;
            c.vy += dy / d * push;
        }
    }
}

void tick_cb(lv_timer_t *timer) {
    (void)timer;
    const uint32_t now_ms = millis();
    float dt = (now_ms - s_last_tick_ms) / 1000.0f;
    if (dt <= 0.0f || dt > 0.5f) dt = 0.066f;
    s_last_tick_ms = now_ms;

    // AI 投喂请求：撒在水面下随机位置
    if (s_pending_feed) {
        s_pending_feed = false;
        spawn_food(kTankX0 + 24 + random(0, kTankX1 - kTankX0 - 48), kTankY0 + 2);
        // 开饭：会追食的鱼进入 8s 兴奋期——不等饿透，撒食瞬间就冲过来抢
        for (int i = 0; i < kFishCount; ++i) {
            if (kBhv[s_fish[i].species].chases_food) {
                s_fish[i].excite_ms = now_ms + kFeedFrenzyMs;
            }
        }
    }

    // 鱼食下沉，落到沙底即消失
    for (int i = 0; i < kFoodMax; ++i) {
        if (!s_foods[i].alive) continue;
        s_foods[i].y += 18.0f * dt;
        if (s_foods[i].y > 278) {
            remove_food(i);
            continue;
        }
        if (s_foods[i].obj != nullptr) {
            lv_obj_set_pos(s_foods[i].obj, (int)s_foods[i].x, (int)s_foods[i].y);
        }
    }

    for (int i = 0; i < kFishCount; ++i) {
        Creature &c = s_fish[i];
        const Behavior &bhv = kBhv[c.species];
        const SpeciesAsset &asset = s_species[c.species];

        // ---- 水母：上下脉动漂浮，水平缓慢漂移，完全不追鱼食 ----
        if (c.species == kSpJellyfish) {
            c.phase += dt * 3.0f;   // 与 10 帧开合同步：约 2.1s 一次完整收缩/舒张
            if ((int32_t)(now_ms - c.next_turn_ms) >= 0) {
                c.tx = kTankX0 + random(0, kTankX1 - kTankX0);
                c.anchor_y = c.band_lo + random(0, (int)(c.band_hi - c.band_lo));
                c.next_turn_ms = now_ms + 4000 + random(0, 4000);
            }
            const float dir = (c.tx - c.x) >= 0 ? bhv.cruise : -bhv.cruise;
            c.vx += (dir - c.vx) * bhv.turn;
            apply_separation(c, asset, dt);
            c.x += c.vx * dt;
            c.y = c.anchor_y + sinf(c.phase) * 10.0f;   // 伞体收缩式上下脉动
            if (c.x < kTankX0) { c.x = kTankX0; c.vx = fabsf(c.vx); }
            if (c.x > kTankX1) { c.x = kTankX1; c.vx = -fabsf(c.vx); }
            if (c.y < kTankY0) c.y = kTankY0;
            if (c.y > kTankY1) c.y = kTankY1;
            // 帧与脉动相位同步：每 2π/10 换一帧（0.21s），伞体开合和上下浮动合拍
            const int f = ((int)(c.phase / 0.6283185f)) % kSpFrameCount;
            if (f != c.frame) {
                c.frame = f;
                if (s_fish_obj[i] != nullptr) {
                    lv_image_set_src(s_fish_obj[i], &asset.right[f]);
                }
            }
            if (s_fish_obj[i] != nullptr) {
                lv_obj_set_pos(s_fish_obj[i], (int)c.x, (int)c.y);
            }
            continue;
        }

        // ---- 其余物种：巡游 / 趋食 / 吃 ----
        if (bhv.chases_food) c.hunger += 0.05f * dt;   // 每分钟约 +3，半小时左右饿透

        int target = -1;
        const bool excited = now_ms < c.excite_ms;   // 撒食后 8s 内：饿不饿都抢
        if (bhv.chases_food && (c.hunger > kMidLevel || excited)) {
            float best = 1e9f;
            for (int j = 0; j < kFoodMax; ++j) {
                if (!s_foods[j].alive) continue;
                const float dx = s_foods[j].x - c.x, dy = s_foods[j].y - c.y;
                const float d2 = dx * dx + dy * dy;
                if (d2 < best) { best = d2; target = j; }
            }
        }

        float speed;
        float turn = bhv.turn;
        if (target >= 0) {
            c.tx = s_foods[target].x;
            c.ty = s_foods[target].y;
            if (excited) {
                speed = bhv.sprint;         // 兴奋冲刺：明显快于平时追食
                turn *= 2.2f;               // 转向更急，弧线小、有扑食感
            } else {
                speed = bhv.chase;
                turn *= 1.4f;               // 饿了追食也比巡游灵活一点
            }
        } else {
            if ((int32_t)(now_ms - c.next_turn_ms) >= 0) {
                c.tx = kTankX0 + random(0, kTankX1 - kTankX0);
                c.ty = bhv.y_min + random(0, (int)(bhv.y_max - bhv.y_min));
                c.next_turn_ms = now_ms + 2000 + random(0, 3000);
            }
            // 小丑鱼成群：以头鱼(i==0)为锚保持队形——跟随者盯"头鱼位置+固定偏移"，
            // 队形自带间距（配合避让力不会再叠成一团）；追食时仍各自抢
            if (c.species == kSpClownfish && i != 0) {
                const Creature &lead = s_fish[0];
                c.tx = lead.x + (i == 1 ? -38.0f : 36.0f);
                c.ty = lead.y + (i == 1 ? -10.0f : 14.0f);
            }
            speed = bhv.cruise;
        }

        // 朝目标缓转向（速度向量插值）：转向系数越小弧线越大（魔鬼鱼滑翔感）
        float dx = c.tx - c.x, dy = c.ty - c.y;
        const float len = sqrtf(dx * dx + dy * dy) + 0.001f;
        dx = dx / len * speed;
        dy = dy / len * speed;
        c.vx += (dx - c.vx) * turn;
        c.vy += (dy - c.vy) * turn;
        apply_separation(c, asset, dt);
        c.x += c.vx * dt;
        c.y += c.vy * dt;

        // 边界反弹（撞墙把速度分量反转，别贴着边抖）；纵深限制按物种分层
        if (c.x < kTankX0) { c.x = kTankX0; c.vx = fabsf(c.vx); }
        if (c.x > kTankX1) { c.x = kTankX1; c.vx = -fabsf(c.vx); }
        if (c.y < bhv.y_min) { c.y = bhv.y_min; c.vy = fabsf(c.vy); }
        if (c.y > bhv.y_max) { c.y = bhv.y_max; c.vy = -fabsf(c.vy); }

        // 到嘴边就吃（按精灵实际尺寸算中心）
        if (target >= 0) {
            const float ex = s_foods[target].x - (c.x + asset.w * 0.5f);
            const float ey = s_foods[target].y - (c.y + asset.h * 0.5f);
            if (ex * ex + ey * ey < 144.0f) {
                remove_food(target);
                c.hunger = 0.0f;
                c.next_turn_ms = now_ms + 1500;   // 吃完顿个 1.5 秒
            }
        }

        // 帧推进：小丑鱼摆尾快、魔鬼鱼大扇翼、海龟缓缓划水（各自 frame_ms）；
        // 兴奋冲刺时摆尾/划鳍频率加倍，游动节奏和速度匹配
        const uint32_t step_ms =
            (target >= 0 && excited) ? asset.frame_ms / 2 : asset.frame_ms;
        if ((int32_t)(now_ms - c.last_frame_ms) >= (int32_t)step_ms) {
            c.frame = (c.frame + 1) % kSpFrameCount;
            c.last_frame_ms = now_ms;
            if (s_fish_obj[i] != nullptr) {
                lv_image_set_src(s_fish_obj[i], c.facing == 0
                                 ? &asset.right[c.frame] : &asset.left[c.frame].dsc);
            }
        }

        if (s_fish_obj[i] != nullptr) {
            if (c.vx > 2.0f && c.facing != 0) {
                c.facing = 0;
                lv_image_set_src(s_fish_obj[i], &asset.right[c.frame]);
            } else if (c.vx < -2.0f && c.facing != 1) {
                c.facing = 1;
                lv_image_set_src(s_fish_obj[i], &asset.left[c.frame].dsc);
            }
            // 轻微上下浮动，别游得像贴图在平移（海龟几乎不浮）
            const float bob = (c.species == kSpTurtle ? 0.6f : 1.5f) *
                              sinf(now_ms * 0.004f + i * 1.7f);
            lv_obj_set_pos(s_fish_obj[i], (int)c.x, (int)(c.y + bob));
        }
    }

    // 水草随水流摆动：160ms 换帧（1.6s 一循环），三丛起始帧已错开
    if ((int32_t)(now_ms - s_plant_last_ms) >= 160) {
        s_plant_last_ms = now_ms;
        for (int i = 0; i < 3; ++i) {
            s_plant_frame[i] = (s_plant_frame[i] + 1) % kSpFrameCount;
            if (s_plant_obj[i] != nullptr) {
                lv_image_set_src(s_plant_obj[i], &s_plant_dsc[s_plant_frame[i]]);
            }
        }
    }

    // 气泡上升
    for (int i = 0; i < kBubbleCount; ++i) {
        Bubble &b = s_bubbles[i];
        b.y -= b.speed * dt;
        if (b.y < kTankY0) {
            b.base_x = 20 + random(0, 200);
            b.y = 282;
            b.speed = 14.0f + random(0, 90) / 10.0f;
        }
        if (s_bubble_obj[i] != nullptr) {
            const float wob = sinf(now_ms * 0.003f + b.phase) * 3.0f;
            lv_obj_set_pos(s_bubble_obj[i], (int)(b.base_x + wob), (int)b.y);
        }
    }
}

}  // namespace

// ================= 对外接口 =================

// 页面构建（由框架在切入页面时调用，C 链接）
void fish_tank_init() {
    ensure_assets();
    init_state();
    // 水草三丛（共用一组 10 帧摆动精灵，起始帧错开）
    const int plant_pos[3][2] = {{6, 242}, {196, 246}, {98, 252}};
    for (int i = 0; i < 3; ++i) {
        s_plant_obj[i] = lv_image_create(guider_ui.screen_fishtank);
        lv_image_set_src(s_plant_obj[i], &s_plant_dsc[s_plant_frame[i]]);
        lv_obj_set_pos(s_plant_obj[i], plant_pos[i][0], plant_pos[i][1]);
    }

    // 生物（lv_image 默认不可点击，点击/手势都落到 screen）
    for (int i = 0; i < kFishCount; ++i) {
        const int sp = s_fish[i].species;
        s_fish_obj[i] = lv_image_create(guider_ui.screen_fishtank);
        const int f = s_fish[i].frame;
        lv_image_set_src(s_fish_obj[i],
                         s_fish[i].facing == 0 ? &s_species[sp].right[f] : &s_species[sp].left[f].dsc);
        lv_obj_set_pos(s_fish_obj[i], (int)s_fish[i].x, (int)s_fish[i].y);
    }

    // 气泡
    for (int i = 0; i < kBubbleCount; ++i) {
        s_bubble_obj[i] = lv_image_create(guider_ui.screen_fishtank);
        lv_image_set_src(s_bubble_obj[i], &s_bubble_img.dsc);
        lv_obj_set_pos(s_bubble_obj[i], (int)s_bubbles[i].x, (int)s_bubbles[i].y);
    }

    // AI 已撒但还没被吃完的鱼食重新挂上屏（切页不丢）
    for (int i = 0; i < kFoodMax; ++i) {
        if (s_foods[i].alive) {
            s_foods[i].obj = make_food_obj(guider_ui.screen_fishtank, s_foods[i]);
        }
    }
}

void fishtank_screen_load(SCREEN_LOAD_STAUS loadStatus) {
    if (loadStatus == LOADED) {
       if(!s_assets_ready){
            fish_tank_init();
        }
        s_last_tick_ms = millis();
        if (s_timer == nullptr) s_timer = lv_timer_create(tick_cb, kTickMs, nullptr);
        // 鱼缸页作为 AI 会话宿主：复用机器人页的引擎初始化（MCP 喂食/查状态
        // 在本页对话中实时生效，按 boot 键说话）。无 WiFi 只影响 AI，鱼照常游。
        if (!chat_fishtank_enter()) {
            show_toast(lv_scr_act(), "WIFI未连接! AI不可用");
        }
    } else {
        // 离页先回收 AI 宿主资源（挂起引擎/释放摄像头/聊天任务自删），
        // 再停游动定时器、解绑控件指针（对象随后随 screen 一起销毁）
        chat_fishtank_leave();
        if (s_timer != nullptr) {
            lv_timer_delete(s_timer);
            s_timer = nullptr;
        }
        for (int i = 0; i < kFishCount; ++i) s_fish_obj[i] = nullptr;
        for (int i = 0; i < kBubbleCount; ++i) s_bubble_obj[i] = nullptr;
        for (int i = 0; i < kFoodMax; ++i) s_foods[i].obj = nullptr;
    }
}

// 点击鱼缸 → 手动撒鱼食（LVGL 线程）
void fishtank_on_tap(int x, int y) {
    if (x < 10) x = 10;
    if (x > 220) x = 220;
    if (y < kTankY0) y = kTankY0;
    if (y > 200) y = 200;
    spawn_food((float)x, (float)y);
}

// AI 投喂（任意线程）
void fishtank_request_feed(void) {
    s_pending_feed = true;
}

// AI 查状态（任意线程）：一句话快照（水母不进食，不计入饥饿统计）
void fishtank_status_text(char *buf, int buf_len) {
    float hunger[kFishCount];
    portENTER_CRITICAL(&s_state_mux);
    for (int i = 0; i < kFishCount; ++i) hunger[i] = s_fish[i].hunger;
    portEXIT_CRITICAL(&s_state_mux);

    int fed = 0, mid = 0, hungry = 0;
    for (int i = 0; i < kFishCount; ++i) {
        if (!kBhv[s_fish[i].species].chases_food) continue;   // 魔鬼鱼/水母不进食
        if (hunger[i] >= kHungryLevel) ++hungry;
        else if (hunger[i] >= kMidLevel) ++mid;
        else ++fed;
    }
    snprintf(buf, buf_len,
             "鱼缸里有3条小丑鱼、1条魔鬼鱼、1只海龟、2只水母；"
             "会吃食的小丑鱼和海龟里，吃得饱饱的%d只，有点饿的%d只，很饿的%d只。",
             fed, mid, hungry);
}
