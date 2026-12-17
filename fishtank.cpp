#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cmath>
#include <cstring>

#include "fishtank.h"
#include "aquarium_fish.h"         // 参考项目 18 种鱼 × 8 帧摆尾精灵（本次导入）
#include "aquarium_classic.h"      // 旧版 4 种经典精灵（小丑鱼/魔鬼鱼/海龟/水母，10 帧）
#include "aquarium_rocks.h"        // 缸底造景带（礁石+水草+白沙，来自参考 bg3）
#include "chat_robot.h"
#include "src/generated/gui_guider.h"
#include "src/generated/events_init.h"
#include "src/custom/custom.h"

// ================= 社区水族箱（移植自 Aquarium_Espresso 的行为逻辑） =================
// 渲染仍走 LVGL：静态水体渐变 + 程序化水草/气泡之上叠 lv_image 鱼精灵，
// 每帧只 lv_obj_set_pos / set_src，15fps 局部重绘。
//
// 鱼素材：来自 Aquarium_Espresso-main 的 18 种 RGBA8 写实鱼，离线烘焙成 8 帧
// 竖直摆尾动画（tools/fishtank_preview/import_aquarium.py 生成 aquarium_fish.h）。
// 朝右精灵直接引用 Flash，朝左运行时镜像到 PSRAM（单例常驻）。
//
// 行为逻辑（移植 sim.cpp 核心，适配 240x320 竖屏）：
//   - 放养：10 条霓虹灯分 3 群 + 随机 5+3+3+2 只其它物种，开机发牌固定
//   - 群游：每条群游鱼围绕所属群轨道游动（school orbit），群心缓慢漂移
//   - 个性：hoverer 悬停+突发冲刺、loafer 贴底/贴玻璃停留、gulper 上浮吞气
//   - 惊吓：点击水面产生冲击波（tapWater），附近鱼短暂加速逃逸
//   - 分离：个体间渐近斥力避免叠成一团
//   - 投喂（本项目保留）：鱼食下沉，饥饿/兴奋期驱动抢食，吃饱归零
// 本页不启用小智 AI，也不向 AI 暴露鱼缸工具；投喂与惊吓只由点击触发。

namespace {

constexpr int kTankX0 = 8, kTankX1 = 232;    // 鱼活动范围（精灵左上角）
constexpr int kTankY0 = 40, kTankY1 = 264;   // 顶栏 y<30，沙底从 y=286 起
constexpr int kFishCount = 30;               // 10 霓虹 + 13 其它 + 7 经典（3 小丑+魔鬼鱼+海龟+2 水母）
constexpr int kBubbleCount = 6;
constexpr int kFoodMax = 6;
constexpr int kTickMs = 66;                  // ~15fps
constexpr int kFrames = 8;                   // 参考项目鱼：8 帧摆尾
constexpr int kMaxFrames = 10;               // 最大帧数（经典 4 种为 10 帧）
constexpr uint32_t kFeedFrenzyMs = 8000;     // 撒食后群体兴奋期
constexpr float kHungryLevel = 25.0f;        // 超过该饥饿度开始主动找食

// ---- 物种 ----
enum Species {
    SP_NEON = 0, SP_GUPPY1, SP_GUPPY2, SP_GUPPY3, SP_GUPPY4, SP_GUPPY5,
    SP_BLACK, SP_CORY, SP_SHRIMP, SP_HATCHET, SP_TRANSLUCENT, SP_LOACH,
    SP_PUFFER, SP_MOLLY, SP_PLATY, SP_PANCHAX, SP_NOTHO, SP_EBI,
    SP_CLOWN, SP_MANTA, SP_TURTLE, SP_JELLY, SP_COUNT
};

// 行为参数：巡游速度、转向、帧间隔、活动水层、是否追食、个性
enum Pers { PERS_NONE = 0, PERS_HOVERER, PERS_LOAFER, PERS_GULPER };
struct Behavior {
    float cruise, chase, sprint, turn;
    uint32_t frame_ms;
    float y_min, y_max;
    bool chases_food;
    uint8_t pers;
};

// 各物种参数（速度 px/s，水层 y∈[40,264]，来自 rig.cpp 水层比例映射到竖屏）
// A[] 骨骼摆幅已被烘焙进帧，这里只保留运动层参数。
static const Behavior kBhv[SP_COUNT] = {
    /*NEON       */ {20.0f, 30.0f, 44.0f, 0.10f, 90,  120.0f, 205.0f, true,  PERS_HOVERER},
    /*GUPPY1     */ {15.0f, 24.0f, 34.0f, 0.08f, 105, 55.0f,  150.0f, true,  PERS_GULPER},
    /*GUPPY2     */ {15.0f, 24.0f, 34.0f, 0.08f, 105, 55.0f,  150.0f, true,  PERS_NONE},
    /*GUPPY3     */ {15.0f, 24.0f, 34.0f, 0.08f, 105, 55.0f,  150.0f, true,  PERS_LOAFER},
    /*GUPPY4     */ {15.0f, 24.0f, 34.0f, 0.08f, 105, 55.0f,  150.0f, true,  PERS_NONE},
    /*GUPPY5     */ {15.0f, 24.0f, 34.0f, 0.08f, 105, 55.0f,  150.0f, true,  PERS_GULPER},
    /*BLACK      */ {14.0f, 22.0f, 32.0f, 0.06f, 100, 110.0f, 178.0f, true,  PERS_HOVERER},
    /*CORY       */ {12.0f, 20.0f, 30.0f, 0.07f, 110, 225.0f, 258.0f, true,  PERS_NONE},
    /*SHRIMP     */ { 9.0f, 14.0f, 26.0f, 0.09f, 120, 228.0f, 260.0f, true,  PERS_LOAFER},
    /*HATCHET    */ {13.0f, 20.0f, 30.0f, 0.07f, 100, 48.0f,  82.0f,  true,  PERS_NONE},
    /*TRANSLUCENT*/ {14.0f, 22.0f, 32.0f, 0.05f, 110, 130.0f, 200.0f, true,  PERS_NONE},
    /*LOACH      */ {13.0f, 20.0f, 30.0f, 0.07f, 105, 225.0f, 258.0f, false, PERS_NONE},
    /*PUFFER     */ {10.0f, 16.0f, 24.0f, 0.09f, 130, 60.0f,  150.0f, true,  PERS_HOVERER},
    /*MOLLY      */ {13.0f, 21.0f, 30.0f, 0.07f, 115, 60.0f,  175.0f, true,  PERS_GULPER},
    /*PLATY      */ {14.0f, 22.0f, 32.0f, 0.08f, 105, 70.0f,  190.0f, true,  PERS_LOAFER},
    /*PANCHAX    */ {13.0f, 20.0f, 30.0f, 0.08f, 105, 52.0f,  110.0f, true,  PERS_HOVERER},
    /*NOTHO      */ {14.0f, 22.0f, 32.0f, 0.08f, 105, 130.0f, 200.0f, true,  PERS_NONE},
    /*EBI        */ { 9.0f, 14.0f, 22.0f, 0.09f, 120, 60.0f,  150.0f, true,  PERS_NONE},
    /*CLOWN      */ {22.0f, 38.0f, 52.0f, 0.12f, 70,  46.0f, 196.0f, true,  PERS_NONE},
    /*MANTA      */ {14.0f,  0.0f,  0.0f, 0.035f,130, 55.0f, 205.0f, false, PERS_NONE},
    /*TURTLE     */ {12.0f,  0.0f,  0.0f, 0.03f, 200, 70.0f, 210.0f, false, PERS_NONE},
    /*JELLY      */ { 8.0f,  0.0f,  0.0f, 0.05f, 210, 60.0f, 230.0f, false, PERS_NONE},
};

// 物种 → 帧数组/尺寸/帧数（参考鱼来自 aquarium_fish.h，经典鱼来自旧精灵）
struct FishAsset { const uint32_t *const *frames; int w, h, nframes; };
static const uint32_t *const kClownFrames[kMaxFrames] = {
    kSpriteClownfish_f0, kSpriteClownfish_f1, kSpriteClownfish_f2, kSpriteClownfish_f3,
    kSpriteClownfish_f4, kSpriteClownfish_f5, kSpriteClownfish_f6, kSpriteClownfish_f7,
    kSpriteClownfish_f8, kSpriteClownfish_f9};
static const uint32_t *const kMantaFrames[kMaxFrames] = {
    kSpriteManta_f0, kSpriteManta_f1, kSpriteManta_f2, kSpriteManta_f3, kSpriteManta_f4,
    kSpriteManta_f5, kSpriteManta_f6, kSpriteManta_f7, kSpriteManta_f8, kSpriteManta_f9};
static const uint32_t *const kTurtleFrames[kMaxFrames] = {
    kSpriteTurtle_f0, kSpriteTurtle_f1, kSpriteTurtle_f2, kSpriteTurtle_f3, kSpriteTurtle_f4,
    kSpriteTurtle_f5, kSpriteTurtle_f6, kSpriteTurtle_f7, kSpriteTurtle_f8, kSpriteTurtle_f9};
static const uint32_t *const kJellyFrames[kMaxFrames] = {
    kSpriteJellyfish_f0, kSpriteJellyfish_f1, kSpriteJellyfish_f2, kSpriteJellyfish_f3,
    kSpriteJellyfish_f4, kSpriteJellyfish_f5, kSpriteJellyfish_f6, kSpriteJellyfish_f7,
    kSpriteJellyfish_f8, kSpriteJellyfish_f9};
static const FishAsset s_asset[SP_COUNT] = {
    {Neon_frames,        12, 5,  8}, {Guppy1_frames,      24, 13, 8},
    {Guppy2_frames,      24, 12, 8}, {Guppy3_frames,      24, 12, 8},
    {Guppy4_frames,      24, 10, 8}, {Guppy5_frames,      24, 13, 8},
    {Black_frames,       24, 14, 8}, {Cory_frames,        24, 14, 8},
    {Shrimp_frames,      24, 8,  8}, {Hatchet_frames,      24, 11, 8},
    {Translucent_frames, 32, 12, 8}, {Loach_frames,       28, 12, 8},
    {Puffer_frames,      24, 9,  8}, {Molly_frames,       32, 18, 8},
    {Platy_frames,       24, 13, 8}, {Panchax_frames,     32, 10, 8},
    {Notho_frames,       24, 11, 8}, {EbiFry_frames,      24, 9,  8},
    {kClownFrames,  kSpriteClownfishW,  kSpriteClownfishH,  10},
    {kMantaFrames,  kSpriteMantaW,      kSpriteMantaH,      10},
    {kTurtleFrames, kSpriteTurtleW,     kSpriteTurtleH,     10},
    {kJellyFrames,  kSpriteJellyfishW,  kSpriteJellyfishH,  10},
};

// 运行时镜像帧（朝左），PSRAM 常驻
struct RtImg { lv_image_dsc_t dsc; uint32_t *buf; };
// 描述符数组也从内部 SRAM 挪到 PSRAM（保留 s_left[sp][f] 二维语法）。
RtImg (*s_left)[kMaxFrames] = nullptr;

// 缸底造景带（礁石+水草+白沙，参考 bg3，顶部渐隐）
lv_image_dsc_t s_rocks_dsc;
lv_obj_t *s_rocks_obj = nullptr;

// 气泡/鱼食（程序化）
RtImg s_bubble_img, s_food_img;

// ---- 状态 ----
struct Creature {
    int species;
    float x, y, vx, vy;
    float heading;             // 朝向角 rad（0 朝右，PI 朝左）
    float tx, ty;              // 巡游目标
    uint32_t next_turn_ms;
    uint32_t excite_ms;        // 撒食兴奋期截止
    uint32_t scare_ms;         // 惊吓逃逸截止
    float hunger;
    float phase;               // 悬停/脉动相位
    int frame;
    uint32_t last_frame_ms;
    int school;                // 群 id（0..2），-1 独行
    float orbit_phase;         // 群轨道相位
    float orbit_r;             // 群轨道半径
    float dart_in;             // 突发冲刺倒计时
    uint32_t dart_ms;          // 正在冲刺的截止时刻
    int facing;                // 0 右 1 左
};
struct Food { float x, y; bool alive; lv_obj_t *obj; };
struct Bubble { float x, base_x, y, speed, phase; };

// 鱼群行为状态同样放入 PSRAM（30 条 ≈2.4KB，进入页面时分配一次）。
Creature *s_fish = nullptr;
Food s_foods[kFoodMax];
Bubble s_bubbles[kBubbleCount];
lv_obj_t *s_fish_obj[kFishCount];
lv_image_dsc_t s_right_dsc[kFishCount];   // 每条鱼独立描述符（朝右帧在 Flash）
lv_obj_t *s_bubble_obj[kBubbleCount];
lv_timer_t *s_timer = nullptr;
uint32_t s_last_tick_ms = 0;
// 三个群的心（缓慢漂移）
float s_school_x[3] = {70.0f, 130.0f, 190.0f};
float s_school_y[3] = {150.0f, 175.0f, 140.0f};
float s_school_tx[3], s_school_ty[3];
uint32_t s_school_next_ms = 0;

bool s_assets_ready = false;

// ---- 图像工具 ----
uint32_t argb(uint32_t rgb, uint8_t a, float shade = 1.0f) {
    int r = (int)(((rgb >> 16) & 0xFF) * shade);
    int g = (int)(((rgb >> 8) & 0xFF) * shade);
    int b = (int)((rgb & 0xFF) * shade);
    r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; b = b > 255 ? 255 : b;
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

void draw_bubble(RtImg &img) {
    const int s = 10;
    if (!make_img(img, s, s)) return;
    for (int y = 0; y < s; ++y) {
        for (int x = 0; x < s; ++x) {
            const float dx = x - 4.5f, dy = y - 4.5f;
            const float d = sqrtf(dx * dx + dy * dy);
            if (d < 4.3f && d > 2.6f) {
                img.buf[y * s + x] = argb(0xBFEFFF, (uint8_t)(200 - d * 18), 1.0f);
            } else if (x == 3 && y == 3) {
                img.buf[y * s + x] = argb(0xFFFFFF, 220);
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

void ensure_assets() {
    // 把常驻数组从内部 SRAM 迁到 PSRAM（PSRAM 不足时退回内部堆，保证功能）
    if (s_left == nullptr) {
        s_left = (RtImg(*)[kMaxFrames])heap_caps_calloc(
            SP_COUNT * kMaxFrames, sizeof(RtImg), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (s_left == nullptr)
            s_left = (RtImg(*)[kMaxFrames])calloc(SP_COUNT * kMaxFrames, sizeof(RtImg));
    }
    if (s_fish == nullptr) {
        s_fish = (Creature *)heap_caps_calloc(
            kFishCount, sizeof(Creature), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (s_fish == nullptr)
            s_fish = (Creature *)calloc(kFishCount, sizeof(Creature));
    }
    // 鱼：朝右直接引用 Flash 帧；朝左运行时镜像到 PSRAM
    for (int sp = 0; sp < SP_COUNT; ++sp) {
        const FishAsset &a = s_asset[sp];
        for (int f = 0; f < a.nframes; ++f) {
            if (!make_img(s_left[sp][f], a.w, a.h)) continue;
            const uint32_t *src = a.frames[f];
            for (int y = 0; y < a.h; ++y) {
                for (int x = 0; x < a.w; ++x) {
                    s_left[sp][f].buf[y * a.w + x] = src[y * a.w + (a.w - 1 - x)];
                }
            }
        }
    }
    // 缸底造景带（数据在 Flash，直接引用）
    memset(&s_rocks_dsc, 0, sizeof(s_rocks_dsc));
    s_rocks_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_rocks_dsc.header.cf = LV_COLOR_FORMAT_ARGB8888;
    s_rocks_dsc.header.w = AQUARIUM_ROCKS_W;
    s_rocks_dsc.header.h = AQUARIUM_ROCKS_H_PIX;
    s_rocks_dsc.header.stride = AQUARIUM_ROCKS_W * 4;
    s_rocks_dsc.data_size = (uint32_t)AQUARIUM_ROCKS_W * AQUARIUM_ROCKS_H_PIX * 4;
    s_rocks_dsc.data = (const uint8_t *)aquarium_rocks;
    draw_bubble(s_bubble_img);
    draw_food(s_food_img);
}

// ---- 放养（开机发牌，类似 makeSim） ----
static int rnd_range(int a, int b) { return a + random(0, b - a + 1); }

void init_state() {
    // 三个群心随机分布，错开深度
    for (int k = 0; k < 3; ++k) {
        s_school_x[k] = 55.0f + k * 75.0f + rnd_range(-18, 18);
        s_school_y[k] = rnd_range(120, 200);
        s_school_tx[k] = s_school_x[k];
        s_school_ty[k] = s_school_y[k];
    }
    s_school_next_ms = 0;

    // 10 条霓虹灯分 3 群
    int i = 0;
    for (int k = 0; k < 10; ++k) {
        Creature &c = s_fish[i++];
        const int sid = k % 3;
        c.species = SP_NEON;
        c.school = sid;
        c.x = s_school_x[sid] + rnd_range(-26, 26);
        c.y = s_school_y[sid] + rnd_range(-18, 18);
        c.orbit_phase = random(0, 628) / 100.0f;
        c.orbit_r = rnd_range(10, 30);
        c.dart_in = rnd_range(1, 8);
        c.dart_ms = 0;
        c.frame = random(0, kFrames);
        // 其余字段统一初始化
        c.vx = c.vy = 0;
        c.heading = random(0, 2) == 0 ? 0 : (float)M_PI;
        c.facing = c.heading < (float)M_PI / 2 || c.heading > 3 * (float)M_PI / 2 ? 0 : 1;
        c.tx = c.x; c.ty = c.y;
        c.next_turn_ms = 0;
        c.excite_ms = c.scare_ms = 0;
        c.hunger = random(0, 300) / 10.0f;
        c.phase = random(0, 628) / 100.0f;
        c.last_frame_ms = millis() - random(0, 300);
    }
    // 其它 13 只：从候选物种随机发牌，保证多样
    const int pool[] = {SP_GUPPY1, SP_GUPPY2, SP_GUPPY3, SP_GUPPY4, SP_GUPPY5,
                        SP_BLACK, SP_CORY, SP_SHRIMP, SP_HATCHET, SP_TRANSLUCENT,
                        SP_LOACH, SP_PUFFER, SP_MOLLY, SP_PLATY, SP_PANCHAX, SP_NOTHO};
    for (int n = 0; n < 13 && i < kFishCount; ++n, ++i) {
        Creature &c = s_fish[i];
        c.species = pool[random(0, (int)(sizeof(pool) / sizeof(pool[0])))];
        const Behavior &bhv = kBhv[c.species];
        c.school = -1;
        c.x = rnd_range(kTankX0 + 8, kTankX1 - 8);
        c.y = rnd_range((int)bhv.y_min, (int)bhv.y_max);
        c.vx = random(0, 2) == 0 ? bhv.cruise : -bhv.cruise;
        c.vy = 0;
        c.heading = c.vx >= 0 ? 0 : (float)M_PI;
        c.facing = c.vx >= 0 ? 0 : 1;
        c.tx = c.x; c.ty = c.y;
        c.next_turn_ms = 0;
        c.excite_ms = c.scare_ms = 0;
        c.hunger = bhv.chases_food ? random(0, 300) / 10.0f : 0.0f;
        c.phase = random(0, 628) / 100.0f;
        c.orbit_phase = c.orbit_r = 0;
        c.dart_in = rnd_range(2, 10);
        c.dart_ms = 0;
        c.frame = random(0, kFrames);
        c.last_frame_ms = millis() - random(0, 300);
    }
    // 7 只经典鱼回归（旧版成员）：3 小丑成群 + 魔鬼鱼 + 海龟 + 2 水母（上下分层）
    static const int kClassicSp[7] = {
        SP_CLOWN, SP_CLOWN, SP_CLOWN, SP_MANTA, SP_TURTLE, SP_JELLY, SP_JELLY};
    for (int n = 0; n < 7 && i < kFishCount; ++n, ++i) {
        Creature &c = s_fish[i];
        c.species = kClassicSp[n];
        const Behavior &bhv = kBhv[c.species];
        const FishAsset &a = s_asset[c.species];
        c.school = -1;
        if (c.species == SP_CLOWN) {
            // 小丑鱼成群：围绕头鱼(i=23)的固定偏移，配合避让不会叠一起
            c.x = 150.0f + (n - 1) * 38.0f + rnd_range(-6, 6);
            c.y = rnd_range(120, 170);
        } else if (c.species == SP_MANTA) {
            c.x = rnd_range(kTankX0, kTankX1 - a.w);   // 100 宽，别超出右边界
            c.y = rnd_range(55, 165);                   // 底缘不探进沙里
        } else if (c.species == SP_JELLY) {
            c.x = rnd_range(kTankX0, kTankX1 - a.w);
            c.y = (n == 5) ? rnd_range(70, 120) : rnd_range(160, 210);  // 上下分层
        } else {  // 海龟
            c.x = rnd_range(kTankX0, kTankX1 - a.w);
            c.y = rnd_range(80, 180);
        }
        c.vx = random(0, 2) == 0 ? bhv.cruise : -bhv.cruise;
        c.vy = 0;
        c.heading = c.vx >= 0 ? 0 : (float)M_PI;
        c.facing = (c.species == SP_JELLY) ? 0 : (c.vx >= 0 ? 0 : 1);  // 水母左右对称，不翻转
        c.tx = c.x; c.ty = c.y;
        c.next_turn_ms = 0;
        c.excite_ms = c.scare_ms = 0;
        c.hunger = bhv.chases_food ? random(0, 300) / 10.0f : 0.0f;
        c.phase = random(0, 628) / 100.0f;
        c.orbit_phase = c.orbit_r = 0;
        c.dart_in = rnd_range(2, 10);
        c.dart_ms = 0;
        c.frame = random(0, a.nframes);
        c.last_frame_ms = millis() - random(0, 300);
    }

    for (int b = 0; b < kBubbleCount; ++b) {
        Bubble &bu = s_bubbles[b];
        bu.base_x = 30 + random(0, 180);
        bu.x = bu.base_x;
        bu.y = kTankY0 + random(0, 220);
        bu.speed = 14.0f + random(0, 90) / 10.0f;
        bu.phase = random(0, 628);
    }
    for (int f = 0; f < kFoodMax; ++f) s_foods[f].alive = false;
}

lv_obj_t *make_food_obj(lv_obj_t *parent, const Food &food) {
    lv_obj_t *obj = lv_image_create(parent);
    lv_image_set_src(obj, &s_food_img.dsc);
    lv_obj_set_pos(obj, (int)food.x, (int)food.y);
    return obj;
}

void spawn_food(float x, float y) {
    for (int i = 0; i < kFoodMax; ++i) {
        if (s_foods[i].alive) continue;
        s_foods[i].x = x; s_foods[i].y = y; s_foods[i].alive = true;
        s_foods[i].obj = make_food_obj(guider_ui.screen_fishtank, s_foods[i]);
        const uint32_t until = millis() + kFeedFrenzyMs;
        for (int k = 0; k < kFishCount; ++k)
            if (kBhv[s_fish[k].species].chases_food) s_fish[k].excite_ms = until;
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

void apply_separation(Creature &c, const FishAsset &asset, float dt) {
    for (int j = 0; j < kFishCount; ++j) {
        if (&s_fish[j] == &c) continue;
        const Creature &o = s_fish[j];
        const FishAsset &oa = s_asset[o.species];
        const float dx = (c.x + asset.w * 0.5f) - (o.x + oa.w * 0.5f);
        const float dy = (c.y + asset.h * 0.5f) - (o.y + oa.h * 0.5f);
        const float d = sqrtf(dx * dx + dy * dy) + 0.001f;
        const float min_d = (asset.w + oa.w) * 0.55f;
        if (d < min_d) {
            const float push = (min_d - d) * 7.0f * dt;
            c.vx += dx / d * push;
            c.vy += dy / d * push;
        }
    }
}

void set_fish_facing(Creature &c, int i) {
    if (s_fish_obj[i] == nullptr) return;
    const FishAsset &a = s_asset[c.species];
    if (c.facing == 0) {
        lv_image_dsc_t &dsc = s_right_dsc[i];
        memset(&dsc, 0, sizeof(dsc));
        dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
        dsc.header.cf = LV_COLOR_FORMAT_ARGB8888;
        dsc.header.w = a.w; dsc.header.h = a.h;
        dsc.header.stride = a.w * 4;
        dsc.data_size = (uint32_t)a.w * a.h * 4;
        dsc.data = (const uint8_t *)a.frames[c.frame];
        lv_image_set_src(s_fish_obj[i], &dsc);
    } else {
        lv_image_set_src(s_fish_obj[i], &s_left[c.species][c.frame].dsc);
    }
}

void tick_cb(lv_timer_t *timer) {
    (void)timer;
    const uint32_t now_ms = millis();
    float dt = (now_ms - s_last_tick_ms) / 1000.0f;
    if (dt <= 0.0f || dt > 0.5f) dt = 0.066f;
    s_last_tick_ms = now_ms;

    // 群心缓慢漂移
    if ((int32_t)(now_ms - s_school_next_ms) >= 0) {
        for (int k = 0; k < 3; ++k) {
            s_school_tx[k] = 45.0f + random(0, 160);
            s_school_ty[k] = rnd_range(110, 210);
        }
        s_school_next_ms = now_ms + 6000 + random(0, 4000);
    }
    for (int k = 0; k < 3; ++k) {
        s_school_x[k] += (s_school_tx[k] - s_school_x[k]) * 0.25f * dt;
        s_school_y[k] += (s_school_ty[k] - s_school_y[k]) * 0.25f * dt;
    }

    // 鱼食下沉
    for (int i = 0; i < kFoodMax; ++i) {
        if (!s_foods[i].alive) continue;
        s_foods[i].y += 18.0f * dt;
        if (s_foods[i].y > 278) { remove_food(i); continue; }
        if (s_foods[i].obj != nullptr)
            lv_obj_set_pos(s_foods[i].obj, (int)s_foods[i].x, (int)s_foods[i].y);
    }

    for (int i = 0; i < kFishCount; ++i) {
        Creature &c = s_fish[i];
        const Behavior &bhv = kBhv[c.species];
        const FishAsset &asset = s_asset[c.species];
        const bool excited = now_ms < c.excite_ms;
        const bool scared = now_ms < c.scare_ms;

        if (bhv.chases_food) c.hunger += 0.05f * dt;

        // ---- 寻食 ----
        int target = -1;
        if (bhv.chases_food && (c.hunger > kHungryLevel || excited)) {
            float best = 1e9f;
            for (int j = 0; j < kFoodMax; ++j) {
                if (!s_foods[j].alive) continue;
                const float dx = s_foods[j].x - c.x, dy = s_foods[j].y - c.y;
                const float d2 = dx * dx + dy * dy;
                if (d2 < best) { best = d2; target = j; }
            }
        }

        float speed = bhv.cruise;
        float turn = bhv.turn;

        if (target >= 0) {
            c.tx = s_foods[target].x;
            c.ty = s_foods[target].y;
            speed = excited ? bhv.sprint : bhv.chase;
            turn *= excited ? 2.2f : 1.4f;
        } else if (scared) {
            // 惊吓逃逸：朝远离冲击点的方向全速游
            speed = bhv.sprint;
            turn *= 2.0f;
        } else {
            // ---- 群游轨道 / 个性巡游 ----
            if (c.school >= 0) {
                c.orbit_phase += dt * 1.1f;
                const float cx = s_school_x[c.school];
                const float cy = s_school_y[c.school];
                c.tx = cx + cosf(c.orbit_phase) * c.orbit_r;
                c.ty = cy + sinf(c.orbit_phase) * c.orbit_r * 0.55f;
                // hoverer 个性：偶尔突发冲刺
                if (bhv.pers == PERS_HOVERER) {
                    c.dart_in -= dt;
                    if (c.dart_in <= 0) {
                        c.dart_ms = now_ms + 700;
                        c.dart_in = rnd_range(4, 12);
                    }
                }
            } else if (bhv.pers == PERS_LOAFER) {
                // 贴底/贴玻璃停留：目标长时间不变
                if ((int32_t)(now_ms - c.next_turn_ms) >= 0) {
                    c.tx = rnd_range(kTankX0, kTankX1);
                    c.ty = rnd_range((int)bhv.y_min, (int)bhv.y_max);
                    c.next_turn_ms = now_ms + 5000 + random(0, 6000);
                }
                speed *= 0.65f;
            } else if (bhv.pers == PERS_GULPER) {
                // 上浮吞气：周期性游向水面
                c.phase += dt * 0.35f;
                if ((int32_t)(now_ms - c.next_turn_ms) >= 0) {
                    const bool up = (sinf(c.phase) > 0.6f);
                    c.ty = up ? bhv.y_min : rnd_range((int)bhv.y_min, (int)bhv.y_max);
                    c.tx = rnd_range(kTankX0, kTankX1);
                    c.next_turn_ms = now_ms + 2500 + random(0, 3000);
                }
            } else if (c.species == SP_CLOWN && i >= 24 && i <= 25) {
                // 小丑鱼成群：跟随头鱼(i=23)位置 + 固定偏移，队形自带间距
                const Creature &lead = s_fish[23];
                c.tx = lead.x + (i == 24 ? -40.0f : 40.0f);
                c.ty = lead.y + (i == 24 ? 12.0f : -12.0f);
            } else if (c.species == SP_JELLY) {
                // 水母：上下脉动漂浮 + 水平缓慢漂移，不追食、不跟随
                c.phase += dt * 3.0f;
                if ((int32_t)(now_ms - c.next_turn_ms) >= 0) {
                    c.tx = rnd_range(kTankX0, kTankX1 - asset.w);
                    c.next_turn_ms = now_ms + 4000 + random(0, 4000);
                }
                // 在自身水层内上下漂，两只水母相位已错开（初值不同）
                const float mid = (bhv.y_min + bhv.y_max) * 0.5f;
                c.ty = mid + 45.0f * sinf(c.phase);
                speed = bhv.cruise * 0.6f;
            } else {
                if ((int32_t)(now_ms - c.next_turn_ms) >= 0) {
                    c.tx = rnd_range(kTankX0, kTankX1 - asset.w);
                    c.ty = rnd_range((int)bhv.y_min, (int)bhv.y_max);
                    c.next_turn_ms = now_ms + 2000 + random(0, 3000);
                }
            }
        }

        if (now_ms < c.dart_ms) speed *= 2.0f;

        // 朝目标缓转向
        float dx = c.tx - c.x, dy = c.ty - c.y;
        const float len = sqrtf(dx * dx + dy * dy) + 0.001f;
        dx = dx / len * speed;
        dy = dy / len * speed;
        c.vx += (dx - c.vx) * turn;
        c.vy += (dy - c.vy) * turn;
        apply_separation(c, asset, dt);
        c.x += c.vx * dt;
        c.y += c.vy * dt;

        // 边界反弹（按精灵尺寸留出右边/下边，避免魔鬼鱼等大精灵出屏）
        const float x_hi = (float)(kTankX1 - asset.w + 8);
        const float y_hi = bhv.y_max;
        if (c.x < kTankX0) { c.x = kTankX0; c.vx = fabsf(c.vx); }
        if (c.x > x_hi) { c.x = x_hi; c.vx = -fabsf(c.vx); }
        if (c.y < bhv.y_min) { c.y = bhv.y_min; c.vy = fabsf(c.vy); }
        if (c.y > y_hi) { c.y = y_hi; c.vy = -fabsf(c.vy); }

        c.heading = atan2f(c.vy, c.vx);

        // 吃食
        if (target >= 0) {
            const float ex = s_foods[target].x - (c.x + asset.w * 0.5f);
            const float ey = s_foods[target].y - (c.y + asset.h * 0.5f);
            if (ex * ex + ey * ey < 144.0f) {
                remove_food(target);
                c.hunger = 0.0f;
                c.next_turn_ms = now_ms + 1500;
            }
        }

        // 帧推进（兴奋/惊吓/冲刺时加倍）
        uint32_t step = bhv.frame_ms;
        if (excited || scared || now_ms < c.dart_ms) step /= 2;
        if ((int32_t)(now_ms - c.last_frame_ms) >= (int32_t)step) {
            c.frame = (c.frame + 1) % asset.nframes;
            c.last_frame_ms = now_ms;
            set_fish_facing(c, i);
        }

        // 朝向切换（水母左右对称，不翻转）
        const int want_facing = (c.species == SP_JELLY) ? 0 : (c.vx >= 0 ? 0 : 1);
        if (want_facing != c.facing) {
            c.facing = want_facing;
            set_fish_facing(c, i);
        }

        if (s_fish_obj[i] != nullptr) {
            float bob_amp = 1.2f;
            if (c.species == SP_TURTLE || c.species == SP_MANTA) bob_amp = 0.5f;  // 大鱼几乎不浮
            if (c.species == SP_JELLY) bob_amp = 0.0f;                           // 水母靠脉动帧
            const float bob = bob_amp * sinf(now_ms * 0.004f + i * 1.7f);
            lv_obj_set_pos(s_fish_obj[i], (int)c.x, (int)(c.y + bob));
        }
    }

    // 气泡上升
    for (int i = 0; i < kBubbleCount; ++i) {
        Bubble &b = s_bubbles[i];
        b.y -= b.speed * dt;
        if (b.y < kTankY0) {
            b.base_x = 30 + random(0, 180);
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

void fish_tank_init() {
    if (s_assets_ready) return;
    ensure_assets();
    init_state();
    s_assets_ready = true;
}

void create_fishtank_objs() {
    // 缸底造景带（先建，z 序在水草/鱼之下；顶边渐隐融入水体）
    s_rocks_obj = lv_image_create(guider_ui.screen_fishtank);
    lv_image_set_src(s_rocks_obj, &s_rocks_dsc);
    lv_obj_set_pos(s_rocks_obj, 0, 320 - AQUARIUM_ROCKS_H_PIX);

    // 鱼
    for (int i = 0; i < kFishCount; ++i) {
        s_fish_obj[i] = lv_image_create(guider_ui.screen_fishtank);
        set_fish_facing(s_fish[i], i);
        lv_obj_set_pos(s_fish_obj[i], (int)s_fish[i].x, (int)s_fish[i].y);
    }
    // 气泡
    for (int i = 0; i < kBubbleCount; ++i) {
        s_bubble_obj[i] = lv_image_create(guider_ui.screen_fishtank);
        lv_image_set_src(s_bubble_obj[i], &s_bubble_img.dsc);
        lv_obj_set_pos(s_bubble_obj[i], (int)s_bubbles[i].x, (int)s_bubbles[i].y);
    }
    // 未吃完的鱼食
    for (int i = 0; i < kFoodMax; ++i) {
        if (s_foods[i].alive)
            s_foods[i].obj = make_food_obj(guider_ui.screen_fishtank, s_foods[i]);
    }
}

void fishtank_screen_load(SCREEN_LOAD_STAUS loadStatus) {
    if (loadStatus == LOADED) {
        fish_tank_init();
        create_fishtank_objs();
        s_last_tick_ms = millis();
        if (s_timer == nullptr) s_timer = lv_timer_create(tick_cb, kTickMs, nullptr);
    } else {
        if (s_timer != nullptr) {
            lv_timer_delete(s_timer);
            s_timer = nullptr;
        }
        s_rocks_obj = nullptr;
        for (int i = 0; i < kFishCount; ++i) s_fish_obj[i] = nullptr;
        for (int i = 0; i < kBubbleCount; ++i) s_bubble_obj[i] = nullptr;
        for (int i = 0; i < kFoodMax; ++i) s_foods[i].obj = nullptr;
    }
}

// 点击鱼缸：投喂 + 惊吓（附近鱼逃逸）
void fishtank_on_tap(int x, int y) {
    if (x < 10) x = 10;
    if (x > 230) x = 230;
    if (y < kTankY0) y = kTankY0;
    if (y > 250) y = 250;
    spawn_food((float)x, (float)y);
    // tapWater：冲击波让附近鱼短暂逃逸
    const uint32_t until = millis() + 1200;
    for (int i = 0; i < kFishCount; ++i) {
        Creature &c = s_fish[i];
        const float dx = c.x - x, dy = c.y - y;
        if (dx * dx + dy * dy < 90.0f * 90.0f) {
            c.scare_ms = until;
            const float d = sqrtf(dx * dx + dy * dy) + 0.001f;
            c.vx += dx / d * 60.0f;
            c.vy += dy / d * 60.0f;
        }
    }
}
