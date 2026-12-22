#include <algorithm>
#include <cctype>
#include "chat_robot.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_tls.h"
#include "mbedtls/platform.h"
#include "mbedtls/ssl.h"
#include "mbedtls/base64.h"
#include "SD_MMC.h"
#include "ESP32_board.h"
#include "setting.h"
#include "ai_vox_engine.h"
#include "audio_device/audio_device_es8311.h"
#include "components/espressif/button/button_gpio.h"
#include "components/espressif/button/iot_button.h"
#include "components/espressif/esp_audio_codec/esp_audio_simple_dec.h"
#include "components/espressif/esp_audio_codec/esp_mp3_dec.h"
#include "components/wifi_configurator/wifi_configurator.h"
#include "HTTPClient.h"
#include "cJSON.h"
#include "photo_album.h"
#include "music.h"
#include "music_audio.h"
#include "usb_camera.h"
#include "esp_efc_codec.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "src/generated/gui_guider.h"

static bool screen_loaded = false;
static bool has_initial = false;
static volatile bool g_fishtank_active = false;   // 当前在鱼缸页：屏蔽 boot 键的 AI 唤醒
static std::string g_current_emotion = "";
static TaskHandle_t g_chat_task_handle = nullptr;
static volatile bool g_pending_next_photo = false;   // MCP 请求切下一张照片/图（LVGL 线程执行）
// ---- 识图模式：机器人屏直接显示 SD 卡随机图片（代替表情），AI 可对当前图片识图 ----
// 显示路径复用 Photo_album 单例的 lv_img_path 成员缓冲（取到指针立即用于 lv_*_set_src）
static volatile bool g_vision_mode = false;          // true：识图模式中，表情被图片占用
static volatile bool g_pending_vision_enter = false; // MCP 请求进入识图模式（LVGL 线程执行）
static volatile bool g_pending_vision_exit = false;  // MCP 请求退出识图模式（LVGL 线程执行）
static volatile bool g_pending_capture_show = false; // 拍照成功：机器人屏显示拍到照片（LVGL 线程执行）

// ---- MCP 后台播歌（不进音乐页，机器人页直接播）----
// 流程：MCP 回执 → AI TTS"好的" → 引擎进入 kListening（TTS 播完自动转）→ Suspend 睡眠
//       （停 TTS/断 WS/关麦克风与唤醒检测）→ music_audio 后台开播 → eof 播完 → Resume 唤醒
enum class BgMusicState { kIdle, kWaitListening, kPlaying };
static volatile BgMusicState g_bg_music_state = BgMusicState::kIdle;
static volatile uint16_t g_bg_music_idx = 0;   // 待播/正在播的曲库索引
static char g_bg_music_name[64];               // 当前播放歌名（文件名，msg label 显示用）

static volatile uint8_t g_chat_state_cache = static_cast<uint8_t>(ai_vox::ChatState::kIdle);  // 引擎状态缓存（StateChangedEvent 更新）

static const std::vector<std::string> kEmotionOrder = {
    "neutral", "happy", "laughing", "funny", "sad", "angry", "crying",
    "loving", "embarrassed", "surprised", "shocked", "thinking", "winking",
    "cool", "relaxed", "delicious", "kissy", "confident", "sleepy", "silly",
    "confused"
};   


namespace {

constexpr gpio_num_t kButtonBoot = GPIO_NUM_0;
constexpr gpio_num_t kLedPin = GPIO_NUM_2;
constexpr smartconfig_type_t kSmartConfigType = SC_TYPE_ESPTOUCH_AIRKISS;  // ESPTouch and AirKiss

auto g_observer = std::make_shared<ai_vox::Observer>();

button_handle_t g_button_boot_handle = nullptr;

void InitMcpTools() {
  auto& engine = ai_vox::Engine::GetInstance();
  engine.AddMcpTool("self.audio_speaker.set_volume",         // tool name
                    "Set the volume of the audio speaker.",  // tool description
                    {
                        {
                            "volume",  // parameter name

                            ai_vox::ParamSchema<int64_t>{
                                // parameter type can be bool, std::string or int64_t
                                .default_value = std::nullopt,  // default value, set to std::nullopt if not specified
                                .min = 0,                       // minimum value, set to std::nullopt if not specified
                                .max = 100,                     // maximum value, set to std::nullopt if not specified
                            },
                        },
                        // add more parameter schema as needed
                    }  // parameter schema
  );

  engine.AddMcpTool("self.audio_speaker.get_volume",         // tool name
                    "Get the volume of the audio speaker.",  // tool description
                    {
                        // empty
                    }  // parameter schema
  );

  engine.AddMcpTool("self.led.set",                                           // tool name
                    "Set the state of the LED, true for on, false for off.",  // tool description
                    {
                        {
                            "state",  // parameter name
                            ai_vox::ParamSchema<bool>{
                                // parameter type can be bool, std::string or int64_t
                                .default_value = std::nullopt,  // default value, set to std::nullopt if not specified
                            },                                  // parameter type
                        },
                        // add more parameter schema as needed
                    }  // parameter schema
  );

  engine.AddMcpTool("self.led.get",                                           // tool name
                    "Get the state of the LED, true for on, false for off.",  // tool description
                    {
                        // empty
                    }  // parameter schema
  );

  engine.AddMcpTool("self.screen.set_brightness",
                    "Set the brightness of the screen backlight, 0-100.",
                    {
                        {
                            "brightness",
                            ai_vox::ParamSchema<int64_t>{
                                .default_value = std::nullopt,
                                .min = 0,
                                .max = 100,
                            },
                        },
                    }
  );

  engine.AddMcpTool("self.screen.get_brightness",
                    "Get the current brightness of the screen backlight.",
                    {}
  );

  engine.AddMcpTool("self.screen.set_timeout",
                    "Set the screen timeout in minutes, 0 means never turn off.",
                    {
                        {
                            "minutes",
                            ai_vox::ParamSchema<int64_t>{
                                .default_value = std::nullopt,
                                .min = 0,
                                .max = 60,
                            },
                        },
                    }
  );

  engine.AddMcpTool("self.screen.get_timeout",
                    "Get the current screen timeout in minutes.",
                    {}
  );

  engine.AddMcpTool("self.photo_album.open",
                    "Enter image recognition (vision) mode: show a random picture from the "
                    "SD card on the robot screen instead of the emotion face. Use this when "
                    "the user asks to open the photo album / browse pictures / recognize an image.",
                    {}
  );

  engine.AddMcpTool("self.photo_album.close",
                    "Exit image recognition (vision) mode and restore the robot emotion face. "
                    "Use this when the user asks to close the picture / exit the photo album.",
                    {}
  );

  engine.AddMcpTool("self.photo_album.next_image",
                    "Switch to the next picture: in vision mode show another random picture on "
                    "the robot screen; in the photo album screen switch to the next album picture. "
                    "Use this when the user asks to see the next photo.",
                    {}
  );

  engine.AddMcpTool("self.photo_album.describe_image",
                    "Describe the picture currently displayed (in vision mode on the robot screen, "
                    "or in the photo album), or answer questions about it. Only usable while a "
                    "local picture is shown.",
                    {
                        {
                            "question",
                            ai_vox::ParamSchema<std::string>{
                                .default_value = std::string("请描述这张图片的内容"),
                            },
                        },
                    }
  );

  engine.AddMcpTool("self.camera.take_photo",
                    "Take a photo with the USB camera and answer a question about what it sees. "
                    "Use this when the user asks to take a photo and see what is in it, or asks "
                    "\u201cwho is this?\u201d while pointing the camera at someone.",
                    {
                        {
                            "question",
                            ai_vox::ParamSchema<std::string>{
                                .default_value = std::string("看看照片里有什么？如果有认得出的人物请说明是谁。"),
                            },
                        },
                    }
  );

  engine.AddMcpTool("self.music_player.play_song",
                    "Play a local song (music stored on the device / SD card) by name. Use this "
                    "when the user asks to play/listen to a song, music, or local music. The "
                    "song plays directly on the robot screen: the robot goes to sleep during "
                    "playback and wakes up after the song finishes.",
                    {
                        {
                            "name",
                            ai_vox::ParamSchema<std::string>{
                                .default_value = std::string(""),
                            },
                        },
                    }
  );
}

// ============ EFC 表情动画播放子系统 ============
// 表情 GIF 已离线转成 EFC 放 SD 卡：/emotion/<表情包>/<表情名>.efc
// 解码器引用 blob（不拷贝），帧间预测要求帧缓冲跨帧持久、顺序解码。
namespace {
constexpr int kEfcW = 240;
constexpr int kEfcH = 240;
constexpr uint32_t kEfcFrameIntervalMs = 60;   // ~16.7fps
constexpr int kEfcImgY = 35;                   // 表情下移 35px（屏幕上部，消息条在其下方）
// 4 套表情包（长按切换），素材目录 /emotion/<包名>/<表情名>.efc
static const char* const kEfcPacks[] = {
    "big_black_eyes", "cartoon_girl", "pikachu", "plush_car"
};
constexpr int kEfcPackCount = sizeof(kEfcPacks) / sizeof(kEfcPacks[0]);
static int g_efc_pack_idx = 1;                 // 当前表情包索引（1 = cartoon_girl 默认）
// 表情透明区（GIF 转 EFC 时填洋红 0xF81F）替换成此色，与屏幕背景一致以融合
constexpr uint16_t kEfcBgColor = 0xFFFF;       // RGB565 白色

static lv_obj_t*       g_efc_img = nullptr;     // 表情动画显示控件（240x240）
static lv_image_dsc_t  g_efc_dsc;                // 图像描述符，data 指向显示缓冲
static uint8_t*        g_efc_blob = nullptr;     // 当前 EFC 文件数据（PSRAM）
static size_t          g_efc_blob_size = 0;      // EFC 文件字节数
static uint16_t*       g_efc_frame = nullptr;    // 解码器帧缓冲（PSRAM，保留原始帧供帧间预测）
static uint16_t*       g_efc_display = nullptr;  // 显示缓冲（PSRAM，洋红已替换为背景色）
static esp_efc_dec_handle_t g_efc_dec = nullptr;
static lv_timer_t*     g_efc_timer = nullptr;
static int             g_efc_index = 0;          // 下一帧索引（顺序解码）
static int             g_efc_count = 0;

// 停止播放并释放当前 EFC 资源（不销毁 image 控件）
static void efc_stop() {
  if (g_efc_timer != nullptr) {
    lv_timer_delete(g_efc_timer);
    g_efc_timer = nullptr;
  }
  if (g_efc_dec != nullptr) {
    esp_efc_dec_close(g_efc_dec);
    g_efc_dec = nullptr;
  }
  if (g_efc_blob != nullptr) {
    heap_caps_free(g_efc_blob);
    g_efc_blob = nullptr;
  }
  g_efc_index = 0;
  g_efc_count = 0;
}

// 把解码帧复制到显示缓冲，并将透明填充色（洋红 0xF81F）替换为背景色。
// 容差匹配洋红（R 高、G 低、B 高），覆盖量化后近似色，避免表情周围残留洋红边。
static void efc_copy_to_display() {
  if (g_efc_frame == nullptr || g_efc_display == nullptr) return;
  const int n = kEfcW * kEfcH;
  for (int i = 0; i < n; i++) {
    uint16_t px = g_efc_frame[i];
    int r = (px >> 11) & 0x1F;   // RGB565: R 5bit
    int g = (px >> 5) & 0x3F;    // G 6bit
    int b = px & 0x1F;           // B 5bit
    if (r >= 28 && g <= 3 && b >= 28) {
      g_efc_display[i] = kEfcBgColor;
    } else {
      g_efc_display[i] = px;
    }
  }
}

// 帧播放回调（LVGL 线程）：解码下一帧并刷新显示
static void efc_timer_cb(lv_timer_t* /*timer*/) {
  if (g_efc_dec == nullptr || g_efc_frame == nullptr || g_efc_img == nullptr) {
    return;
  }
  if (g_efc_index >= g_efc_count) {
    g_efc_index = 0;  // 循环播放
  }
  esp_efc_err_t err = esp_efc_dec_frame(g_efc_dec, g_efc_index, g_efc_frame);
  if (err != ESP_EFC_OK) {
    // 解码失败：回到第一帧需要重新 open（帧间预测状态已乱）
    esp_efc_dec_close(g_efc_dec);
    g_efc_dec = nullptr;
    if (esp_efc_dec_open(g_efc_blob, g_efc_blob_size, &g_efc_dec) == ESP_EFC_OK) {
      esp_efc_dec_frame(g_efc_dec, 0, g_efc_frame);
      efc_copy_to_display();
      g_efc_index = 1;
    }
    return;
  }
  efc_copy_to_display();
  g_efc_index++;
  lv_image_cache_drop(&g_efc_dsc);   // 丢弃该源缓存，确保显示最新帧缓冲
  lv_obj_invalidate(g_efc_img);
}

// 创建表情动画控件（只调一次，robot_ui_attach_once 里调用）
static void efc_img_create() {
  if (g_efc_img != nullptr) return;
  if (guider_ui.screen_robot == nullptr) return;

  g_efc_frame = (uint16_t*)heap_caps_malloc(kEfcW * kEfcH * 2,
                                            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  g_efc_display = (uint16_t*)heap_caps_malloc(kEfcW * kEfcH * 2,
                                              MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (g_efc_frame == nullptr || g_efc_display == nullptr) {
    ESP_LOGE("EFC", "no PSRAM for frame buffers");
    if (g_efc_frame) { heap_caps_free(g_efc_frame); g_efc_frame = nullptr; }
    if (g_efc_display) { heap_caps_free(g_efc_display); g_efc_display = nullptr; }
    return;
  }
  memset(g_efc_frame, 0, kEfcW * kEfcH * 2);
  memset(g_efc_display, 0, kEfcW * kEfcH * 2);

  g_efc_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
  g_efc_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
  g_efc_dsc.header.w = kEfcW;
  g_efc_dsc.header.h = kEfcH;
  g_efc_dsc.header.stride = kEfcW * 2;
  g_efc_dsc.header.flags = 0;
  g_efc_dsc.data_size = kEfcW * kEfcH * 2;
  g_efc_dsc.data = (const uint8_t*)g_efc_display;

  // EFC 动画占屏幕上部 240x240，去掉整屏默认背景图，背景色与表情透明区一致以融合
  lv_obj_set_style_bg_img_src(guider_ui.screen_robot, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(guider_ui.screen_robot, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(guider_ui.screen_robot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

  g_efc_img = lv_image_create(guider_ui.screen_robot);
  lv_obj_set_pos(g_efc_img, 0, kEfcImgY);
  lv_obj_set_size(g_efc_img, kEfcW, kEfcH);
  lv_image_set_src(g_efc_img, &g_efc_dsc);
}

// 播放指定表情：读取 EFC 文件、open 解码器、解码首帧、启动 timer
// 加载失败时填充明显提示色（洋红），便于区分"素材缺失"与"程序卡死"
static void efc_show_error() {
  if (g_efc_display == nullptr || g_efc_img == nullptr) return;
  for (int i = 0; i < kEfcW * kEfcH; i++) g_efc_display[i] = 0xF81F;  // RGB565 洋红
  lv_obj_clear_flag(g_efc_img, LV_OBJ_FLAG_HIDDEN);
  lv_image_cache_drop(&g_efc_dsc);
  lv_obj_invalidate(g_efc_img);
}

static void efc_play(const char* name) {
  if (g_efc_img == nullptr || g_efc_frame == nullptr || g_efc_display == nullptr) return;

  efc_stop();

  // 注意：SD_MMC.open 用 POSIX 路径（/emotion/...），S: 只是 LVGL 显示盘符
  // 当前包缺该表情时（如 plush_car 缺 shocked/thinking），回退到 neutral
  const char* pack = kEfcPacks[g_efc_pack_idx];
  char check[128];
  snprintf(check, sizeof(check), "/emotion/%s/%s.efc", pack, name);
  if (!SD_MMC.exists(check)) {
    ESP_LOGW("EFC", "missing %s, fallback to neutral", check);
    name = "neutral";
  }
  char path[128];
  snprintf(path, sizeof(path), "/emotion/%s/%s.efc", pack, name);
  File f = SD_MMC.open(path, "r");
  if (!f) {
    ESP_LOGW("EFC", "open failed: %s", path);
    efc_show_error();
    return;
  }
  const size_t sz = f.size();
  if (sz == 0 || sz > 4 * 1024 * 1024) {
    f.close();
    ESP_LOGW("EFC", "bad size: %s %u", path, (unsigned)sz);
    efc_show_error();
    return;
  }
  g_efc_blob = (uint8_t*)heap_caps_malloc(sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (g_efc_blob == nullptr) {
    f.close();
    ESP_LOGE("EFC", "no PSRAM for blob");
    efc_show_error();
    return;
  }
  if (f.read(g_efc_blob, sz) != sz) {
    f.close();
    heap_caps_free(g_efc_blob);
    g_efc_blob = nullptr;
    ESP_LOGE("EFC", "read incomplete: %s", path);
    efc_show_error();
    return;
  }
  f.close();
  g_efc_blob_size = sz;

  if (esp_efc_dec_open(g_efc_blob, sz, &g_efc_dec) != ESP_EFC_OK) {
    ESP_LOGE("EFC", "dec_open failed: %s", path);
    heap_caps_free(g_efc_blob);
    g_efc_blob = nullptr;
    efc_show_error();
    return;
  }
  esp_efc_dec_info_t info;
  esp_efc_dec_get_info(g_efc_dec, &info);
  g_efc_count = info.frame_count > 0 ? info.frame_count : 1;
  g_efc_index = 0;
  memset(g_efc_frame, 0, kEfcW * kEfcH * 2);
  esp_efc_dec_frame(g_efc_dec, 0, g_efc_frame);
  efc_copy_to_display();
  g_efc_index = 1;
  lv_obj_clear_flag(g_efc_img, LV_OBJ_FLAG_HIDDEN);
  lv_obj_invalidate(g_efc_img);

  g_efc_timer = lv_timer_create(efc_timer_cb, kEfcFrameIntervalMs, nullptr);
  ESP_LOGI("EFC", "play %s: %dx%d %d frames", path, info.width, info.height, g_efc_count);
}

// 显示/隐藏表情控件（识图模式切换用）
static void efc_set_visible(bool visible) {
  if (g_efc_img == nullptr) return;
  if (visible) {
    lv_obj_clear_flag(g_efc_img, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(g_efc_img, LV_OBJ_FLAG_HIDDEN);
  }
}

// 切换到下一个表情包（长按调用）：返回切换后的包名
static const char* efc_switch_pack() {
  g_efc_pack_idx = (g_efc_pack_idx + 1) % kEfcPackCount;
  ESP_LOGI("EFC", "switch pack -> %s", kEfcPacks[g_efc_pack_idx]);
  return kEfcPacks[g_efc_pack_idx];
}
}  // namespace (EFC 播放子系统)
}  // namespace (InitMcpTools 等)

void SetEmotion(const std::string& emotion) {
  if (guider_ui.screen_robot == nullptr) {
    return;
  }
  if (g_vision_mode) {
    return;  // 识图模式中：机器人屏背景被图片占用，退出识图模式后统一恢复表情
  }

  // 校验表情名合法性（素材目录里每个表情名对应一个 .efc）
  const std::string normalized = emotion.empty() ? "neutral" : emotion;
  bool valid = std::find(kEmotionOrder.begin(), kEmotionOrder.end(), normalized)
               != kEmotionOrder.end();
  const char* name = valid ? normalized.c_str() : "neutral";

  if (g_current_emotion != normalized) {
    // 鱼缸页承载会话时 screen_robot 可能尚未创建（直接开机进鱼缸页）：
    // 跳过播放只记去重标记，表情等回到机器人页后随下一次表情事件刷新
    efc_play(name);
    g_current_emotion = normalized;
  }
}

static char g_pending_emotion[24];            // 表情名最长 "embarrassed"(12)，24B 足够
static volatile bool g_pending_emotion_valid = false;
// 状态标签枚举：聊天任务只传枚举，中文文本由 chat_ui_apply_timer_cb（LVGL 线程）统一设置
enum class PendingStatus {
  kNone,
  kIdle,          // 空闲中...
  kLoading,       // 加载中...
  kLoadingFailed, // 加载失败...
  kStandby,       // 待命中...
  kConnecting,    // 连接中...
  kListening,     // 聆听中...
  kSpeaking,      // 说话中...
  kCustom,        // 自定义文本（如激活码，走 g_pending_status 缓冲）
};
static volatile PendingStatus g_pending_status_id = PendingStatus::kNone;
static char g_pending_status[10];             // 仅 kCustom 时使用
static volatile bool g_pending_status_valid = false;
 static QueueHandle_t g_msg_queue = nullptr;
static constexpr size_t kMsgQueueLen = 4;     // 队列深度：满时丢弃新消息并打日志

// UI 待应用数据的统一消费者：表情 / 状态文字 / 聊天消息 / MCP 打开相册
static void chat_ui_apply_timer_cb(lv_timer_t *timer) {
  if (g_pending_status_valid) {
    g_pending_status_valid = false;
    const PendingStatus status = g_pending_status_id;
    g_pending_status_id = PendingStatus::kNone;
    if (screen_loaded && page_head.time_label != nullptr) {
      switch (status) {
        case PendingStatus::kIdle:          lv_label_set_text(page_head.time_label, "空闲中..."); break;
        case PendingStatus::kLoading:       lv_label_set_text(page_head.time_label, "加载中..."); break;
        case PendingStatus::kLoadingFailed: lv_label_set_text(page_head.time_label, "加载失败..."); break;
        case PendingStatus::kStandby:       lv_label_set_text(page_head.time_label, "待命中..."); break;
        case PendingStatus::kConnecting:    lv_label_set_text(page_head.time_label, "连接中..."); break;
        case PendingStatus::kListening:     lv_label_set_text(page_head.time_label, "聆听中..."); break;
        case PendingStatus::kSpeaking:      lv_label_set_text(page_head.time_label, "说话中..."); break;
        case PendingStatus::kCustom:        lv_label_set_text(page_head.time_label, g_pending_status); break;
        case PendingStatus::kNone:          break;
      }
    }
  }
  // 聊天消息队列：一次性排空所有待显示消息（保留最新一条实际生效，
  // 因为 UI 只需要显示最新内容）
  if (g_msg_queue != nullptr) {
    char* msg = nullptr;
    char* latest = nullptr;
    while (xQueueReceive(g_msg_queue, &msg, 0) == pdTRUE) {
      free(latest);  // 前一条被更新覆盖，释放
      latest = msg;
    }
    if (latest != nullptr) {
      if (screen_loaded && guider_ui.screen_robot_label_msg != nullptr) {
        lv_label_set_text(guider_ui.screen_robot_label_msg, latest);
      }
      free(latest);
    }
  }
  if (g_pending_emotion_valid) {
    g_pending_emotion_valid = false;
    SetEmotion(g_pending_emotion);
  }
  if (g_pending_capture_show) {
    g_pending_capture_show = false;
    if (lv_scr_act() == guider_ui.screen_robot && guider_ui.screen_robot != nullptr) {
      // 照片已在保存阶段缩放为竖版 230×320，与识图模式同一机制：背景图直接
      // 显示（字面量常驻 rodata，LVGL 异步解码安全）。置 g_vision_mode 让
      // 表情更新跳过，退出靠 self.photo_album.close 或离页复位
      g_vision_mode = true;
      efc_stop();                 // 停止表情动画，让整屏显示照片
      efc_set_visible(false);
      lv_obj_set_style_bg_img_src(guider_ui.screen_robot, "S:/capture.jpg",
                                  LV_PART_MAIN | LV_STATE_DEFAULT);
      lv_obj_set_style_bg_image_opa(guider_ui.screen_robot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
  }
  if (g_pending_vision_enter) {
    g_pending_vision_enter = false;
    if (lv_scr_act() == guider_ui.screen_robot && guider_ui.screen_robot != nullptr) {
      const char* path = Photo_album::GetInstance().getRandomImagePath();
      if (path != nullptr && path[0] != '\0') {
        g_vision_mode = true;
        // 识图模式：停止表情动画并隐藏控件，整屏显示随机图片
        efc_stop();
        efc_set_visible(false);
        lv_obj_set_style_bg_img_src(guider_ui.screen_robot, path, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_image_opa(guider_ui.screen_robot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
      }
    }
  }
  if (g_pending_vision_exit) {
    g_pending_vision_exit = false;
    if (g_vision_mode) {
      g_vision_mode = false;
      // 恢复表情模式的融合背景（识图时背景被换成照片）
      lv_obj_set_style_bg_img_src(guider_ui.screen_robot, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
      lv_obj_set_style_bg_color(guider_ui.screen_robot, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
      lv_obj_set_style_bg_opa(guider_ui.screen_robot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
      g_current_emotion = "";  // 清空去重标记，强制表情重绘
      SetEmotion("happy");
    }
  }
  if (g_pending_next_photo) {
    g_pending_next_photo = false;
    if (g_vision_mode) {
      // 识图模式：换一张随机图片（保持识图模式）
      const char* path = Photo_album::GetInstance().getRandomImagePath();
      if (path != nullptr && path[0] != '\0') {
        lv_obj_set_style_bg_img_src(guider_ui.screen_robot, path, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_image_opa(guider_ui.screen_robot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
      }
    }
  }
}

// ---- 图片理解（识图）----
// 参考小智官方固件 esp32_camera.cc 的 Explain()：把 JPEG 以 multipart 上传到
// 服务端 MCP initialize 下发的 vision url，服务端调大模型识图后返回文本。
static bool VisionDescribeImage(const std::string& question,
                                const std::string& image_path,
                                std::string& out_answer) {
  const auto vision = ai_vox::Engine::GetInstance().GetVisionConfig();
  if (!vision || vision->url.empty()) {
    out_answer = "识图服务不可用：服务端未下发 vision 配置";
    return false;
  }

  File file = SD_MMC.open(image_path.c_str(), "r");
  if (!file) {
    out_answer = "识图失败：无法打开图片 " + image_path;
    return false;
  }
  const size_t file_size = file.size();
  if (file_size == 0 || file_size > 2 * 1024 * 1024) {
    file.close();
    out_answer = "识图失败：图片大小超出限制(0~2MB)";
    return false;
  }

  uint8_t* jpeg = (uint8_t*)heap_caps_malloc(file_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (jpeg == nullptr) {
    file.close();
    out_answer = "识图失败：内存不足";
    return false;
  }
  const size_t read_len = file.read(jpeg, file_size);
  file.close();
  if (read_len != file_size) {
    free(jpeg);
    out_answer = "识图失败：读取图片不完整";
    return false;
  }

  static const char* kBoundary = "xiaozhi-vision-boundary";
  std::string head;
  head += std::string("--") + kBoundary + "\r\n";
  head += "Content-Disposition: form-data; name=\"question\"\r\n\r\n";
  head += question;
  head += std::string("\r\n--") + kBoundary + "\r\n";
  head += "Content-Disposition: form-data; name=\"file\"; filename=\"image.jpg\"\r\n";
  head += "Content-Type: image/jpeg\r\n\r\n";
  const std::string tail = std::string("\r\n--") + kBoundary + "--\r\n";

  const size_t body_size = head.size() + file_size + tail.size();
  uint8_t* body = (uint8_t*)heap_caps_malloc(body_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (body == nullptr) {
    free(jpeg);
    out_answer = "识图失败：内存不足";
    return false;
  }
  memcpy(body, head.data(), head.size());
  memcpy(body + head.size(), jpeg, file_size);
  memcpy(body + head.size() + file_size, tail.data(), tail.size());
  free(jpeg);

  HTTPClient http;
  http.begin(vision->url.c_str());
  const String device_id = WiFi.macAddress();
  http.addHeader("Device-Id", device_id);
  http.addHeader("Client-Id", device_id);
  if (!vision->token.empty()) {
    http.addHeader("Authorization", String("Bearer ") + vision->token.c_str());
  }
  http.addHeader("Content-Type", String("multipart/form-data; boundary=") + kBoundary);
  http.setTimeout(60000);

  bool ok = false;
  const int http_code = http.POST(body, body_size);
  if (http_code > 0) {
    const String resp = http.getString();
    cJSON* root = cJSON_Parse(resp.c_str());
    if (root != nullptr) {
      const cJSON* success = cJSON_GetObjectItem(root, "success");
      const cJSON* message = cJSON_GetObjectItem(root, "message");
      if (cJSON_IsTrue(success) && message != nullptr && message->valuestring != nullptr) {
        out_answer = message->valuestring;
        ok = true;
      } else if (message != nullptr && message->valuestring != nullptr) {
        out_answer = std::string("识图失败：") + message->valuestring;
      } else {
        out_answer = std::string("识图失败：") + resp.c_str();
      }
      cJSON_Delete(root);
    } else {
      out_answer = std::string("识图失败：响应格式异常 ") + resp.c_str();
    }
  } else {
    out_answer = std::string("识图失败：HTTP ") + http.errorToString(http_code).c_str();
  }
  http.end();
  free(body);
  return ok;
}

// 当前正显示的本地图片 SD 路径（如 /photo/001.jpg）；
// 识图模式返回机器人屏上显示的图片（getRandomImagePath 已把 current_img 指向它）；
// 相册页返回当前图；其余返回空串
static std::string GetShownImagePath() {
  auto& album = Photo_album::GetInstance();
  if (g_vision_mode) {
    const char* name = album.getCurrentImagePath();
    if (name == nullptr || name[0] == '\0') {
      return "";
    }
    return std::string("/photo/") + name;
  }
  if (!album.playLocal) {
    return "";
  }
  const char* name = album.getCurrentImagePath();
  if (name == nullptr || name[0] == '\0') {
    return "";
  }
  return std::string("/photo/") + name;
}

// 歌名模糊匹配：在后台扫描的曲库（文件名）里找用户说的歌。
// 规则：整体转小写 + 双向子串（歌名∈文件名 或 文件名∈歌名），中文不受 tolower 影响。
// 返回曲库索引；没找到返回 -1。
static int match_song_index(const std::string& want) {
  std::string want_low = want;
  for (auto& c : want_low) c = tolower(static_cast<unsigned char>(c));
  const auto& songs = music_player.getMusicPaths();
  for (size_t i = 0; i < songs.size(); i++) {
    std::string name = songs.at(i);
    if (name.empty()) continue;   // 空条目（若池曾损坏残留）不能参与匹配，否则 find(空串) 必然误匹配
    // 去掉扩展名（.mp3）
    const size_t dot = name.rfind('.');
    if (dot != std::string::npos && dot > 0) {
      name.resize(dot);
    }
    for (auto& c : name) c = tolower(static_cast<unsigned char>(c));
    if (name.find(want_low) != std::string::npos || want_low.find(name) != std::string::npos) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

// 长按：切换表情包（4 套循环），用当前表情在新包里重新播放
static void RobotWinLongPressCb(lv_event_t *event) {
  if (event == nullptr) {
    return;
  }

  const auto code = lv_event_get_code(event);
  // 只响应首次长按，忽略 LONG_PRESSED_REPEAT，避免按住不放连续切包
  if (code != LV_EVENT_LONG_PRESSED) {
    return;
  }

  efc_switch_pack();  // 切到下一个表情包

  // 强制用新包重播当前表情：清空去重标记
  std::string cur = g_current_emotion.empty() ? std::string("neutral") : g_current_emotion;
  g_current_emotion.clear();
  SetEmotion(cur);
}

// 短按：切换表情（21 个循环），与长按互斥
static void RobotWinShortClickCb(lv_event_t *event) {
  if (event == nullptr) {
    return;
  }
  if (lv_event_get_code(event) != LV_EVENT_SHORT_CLICKED) {
    return;
  }

  std::string cur = g_current_emotion.empty() ? std::string("neutral") : g_current_emotion;
  auto it = std::find(kEmotionOrder.begin(), kEmotionOrder.end(), cur);
  size_t index = (it == kEmotionOrder.end()) ? 0 : std::distance(kEmotionOrder.begin(), it);
  index = (index + 1) % kEmotionOrder.size();
  SetEmotion(kEmotionOrder[index]);
}

// ============ AI 会话宿主抽象 ============
// 原本 AI 只挂在机器人页（chat_init 只在首次进机器人页时调用）。现在把
// "引擎级初始化"与"机器人页专属 UI 挂接"拆开：机器人页是唯一 AI 会话宿主，
// 进页复用同一套初始化，离页走同一套资源回收；鱼缸页不参与 AI 会话。

static bool robot_ui_attached = false;
static void xiaozhi_chat_task(void *pvParam);     // 定义在文件后部
static volatile bool g_chat_task_exit = false;    // 离开宿主页：任务在安全点自删（原定义在任务旁）

// 引擎级初始化（与页面无关，进程内只跑一次）：按键设备 / MCP 注册 / 引擎启动 /
// 消息队列 / UI apply 定时器。不含任何 screen_robot 引用，仅由机器人页调用。
static void chat_engine_init_once() {
  if (has_initial) return;
  has_initial = true;

  srand(esp_random());  // 每次上电用硬件随机数作种，随机推荐曲目每次开机不同

  const button_config_t btn_cfg = {
      .long_press_time = 1000,
      .short_press_time = 50,
  };
  const button_gpio_config_t gpio_cfg = {
      .gpio_num = kButtonBoot,
      .active_level = 0,
      .enable_power_save = false,
      .disable_pull = false,
  };
  ESP_ERROR_CHECK(iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &g_button_boot_handle));
  InitMcpTools();

  auto& ai_vox_engine = ai_vox::Engine::GetInstance();
  ai_vox_engine.SetObserver(g_observer);
  ai_vox_engine.SetOtaUrl("https://api.tenclass.net/xiaozhi/ota/");
  ai_vox_engine.ConfigWebsocket("wss://api.tenclass.net/xiaozhi/v1/",
                                {
                                    {"Authorization", "Bearer test-token"},
                                });

  ai_vox_engine.Start(board.getAudioDeviceEs8311(), board.getAudioDeviceEs8311());

  ESP_ERROR_CHECK(iot_button_register_cb(
      g_button_boot_handle,
      BUTTON_PRESS_DOWN,
      nullptr,
      [](void* button_handle, void* usr_data) {
        printf("boot button pressed\n");
        if (g_fishtank_active) return;  // 鱼缸页不启用 AI：boot 键不唤醒引擎
        if (g_bg_music_state == BgMusicState::kPlaying) {
          // 后台播歌期间 AI 处于睡眠（麦克风/WS 已关）：Advance 会连 WS 且开输入引擎，
          // 与音乐播放冲突。忽略按键，播完自动唤醒。
          return;
        }
        ai_vox::Engine::GetInstance().Advance();
      },
      nullptr));

  // 开机扫描 SD 卡相册（相册页尚未创建，show_image 内部有空指针保护不会显示），
  // 供识图模式随机选图；图片列表常驻（识图模式不随页面进出反复扫描）
  Photo_album::GetInstance().scan_image();
  // 开机后台扫描曲库（同样不进音乐页、不碰 screen_music），供 MCP "播放xxx歌曲"匹配
  music_player.scan_songs();

  // 聊天消息队列：先于 UI 定时器与聊天任务创建（生产/消费双方都用到）
  if (g_msg_queue == nullptr) {
    g_msg_queue = xQueueCreate(kMsgQueueLen, sizeof(char*));
  }

  // UI 待应用数据消费者：表情/状态文字/聊天消息/MCP 打开相册（LVGL 线程）
  lv_timer_create(chat_ui_apply_timer_cb, 100, NULL);
  printf("Free INTERNAL heap: %lu\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  printf("Largest INTERNAL free block: %lu\n", heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

// 机器人页专属 UI 挂接（screen_robot 已创建后才可调，只跑一次）：
// 长按设置入口、消息标签字体、初始表情。鱼缸页不得调用。
static void robot_ui_attach_once() {
  if (robot_ui_attached) return;
  robot_ui_attached = true;

  lv_obj_set_style_text_font(page_head.time_label, &font_puhui_16_4, LV_PART_MAIN|LV_STATE_DEFAULT);  //lv_font_source_han_sans_normal_16

  // 长按必须绑定到真正可交互的对象，并允许事件冒泡到父对象，否则容器在某些页面状态下不会触发。
  lv_obj_add_flag(guider_ui.screen_robot, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(guider_ui.screen_robot, RobotWinLongPressCb, LV_EVENT_LONG_PRESSED, nullptr);
  lv_obj_add_event_cb(guider_ui.screen_robot, RobotWinShortClickCb, LV_EVENT_SHORT_CLICKED, nullptr);
  lv_obj_set_style_text_font(guider_ui.screen_robot_label_msg, &font_puhui_16_4,  LV_PART_MAIN|LV_STATE_DEFAULT);
  efc_img_create();   // 创建 EFC 表情动画控件（240x240，屏幕上部）
  SetEmotion("happy");
}

// 聊天任务只在首次需要时创建（离开页面会自删，回来再建）
static void chat_task_create_once() {
  if (g_chat_task_handle != nullptr) return;
  const BaseType_t xCoreID = 1;
  const BaseType_t ret = xTaskCreatePinnedToCore(
                  xiaozhi_chat_task,
                  "xiaozhi_chat_task",
                  1024 * 20,
                  NULL,
                  2 | portPRIVILEGE_BIT,
                  &g_chat_task_handle,
                  xCoreID
    );
  if (ret != pdPASS) {
    g_chat_task_handle = nullptr;  // 创建失败允许下次重试
  }
}

// 离开 AI 宿主页（机器人页/鱼缸页）共同的资源回收：
// 无后台任务占用时挂起引擎、释放 USB 摄像头、聊天任务安全点自删
static void chat_host_teardown() {
  if (g_bg_music_state != BgMusicState::kIdle) return;  // 播歌/通话中离页则不动，资源归任务管
  // 1) 引擎睡眠：收掉输入/输出引擎（音频缓冲）、断 WS、停唤醒检测任务
  auto& engine = ai_vox::Engine::GetInstance();
  const auto st = engine.GetChatState();
  if (st != ai_vox::ChatState::kIdle && st != ai_vox::ChatState::kSuspended &&
      st != ai_vox::ChatState::kStandby) {
    engine.Suspend();  // 会话进行中离页：中止并睡眠（异步入队，自然完成）
  }
  // 2) USB 摄像头整体释放：USB host 任务 + 全部 PSRAM 缓冲，OTG 归还
  //    （U 盘模式恢复可用）；下次拍照重新枚举（约 5 秒）
  Usb_camera::GetInstance().release();
  // 3) 聊天任务在安全点自删：省 20KB 任务栈（MCP/拍照 HTTP 等都在此栈）
  g_chat_task_exit = true;
}


// UI 更新只写待应用缓冲/枚举（由 chat_ui_apply_timer_cb 在 LVGL 线程真正应用），
// 聊天任务内禁止直接调用任何 lv_* 函数
static void set_status_label(PendingStatus status) {
  g_pending_status_id = status;
  g_pending_status_valid = true;
}

// 自定义文本状态（如激活码）
static void set_status_label_custom(const char* text) {
  strncpy(g_pending_status, text, sizeof(g_pending_status) - 1);
  g_pending_status[sizeof(g_pending_status) - 1] = '\0';
  g_pending_status_id = PendingStatus::kCustom;
  g_pending_status_valid = true;
}

static void set_msg_label(const char* text) {
  if (g_msg_queue == nullptr || text == nullptr) {
    return;
  }
  // 生产者（聊天任务）堆上分配字符串，消费者应用后释放
  char* copy = strdup(text);
  if (copy == nullptr) {
    return;  // 内存不足，放弃本条
  }
  if (xQueueSend(g_msg_queue, &copy, 0) != pdTRUE) {
    // 队列满（LVGL 定时器间隔 100ms，正常不会积压）：丢弃并打日志
    printf("[chat] msg queue full, drop: %s\n", text);
    free(copy);
  }
}

// engine.Resume() 只是异步入队，必须确认 ResumeInternal 真正跑完
//（GetChatState 从 kSuspended 落回 kStandby：suspended_ 已清、wake_net 已重启）。
// 否则 suspended_ 卡 true，之后服务器超时断连的回调被早退分支吞掉，
// 唤醒词检测永远不重启 → "播放完歌后唤不醒"。
// auto_wake_up：恢复成功后自动 Advance 重连 WS 进入 Listening，
// 用户直接说话即可继续对话，无需再喊唤醒词。
static void ensure_engine_resumed(bool auto_wake_up = true) {
  auto& engine = ai_vox::Engine::GetInstance();
  engine.Resume();
  const uint32_t t = millis();
  while (engine.GetChatState() != ai_vox::ChatState::kStandby &&
         millis() - t < 2000) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (engine.GetChatState() != ai_vox::ChatState::kStandby) {
    engine.Resume();  // 重试一次
    const uint32_t t2 = millis();
    while (engine.GetChatState() != ai_vox::ChatState::kStandby &&
           millis() - t2 < 500) {
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
  if (auto_wake_up && engine.GetChatState() == ai_vox::ChatState::kStandby) {
    engine.Advance();  // kStandby → ConnectWebSocket → Listening，自动续上对话
  }
}

// 把一段文字当作"听到的话"发给服务器（listen/detect，同唤醒词检测的文本路径），
// 小智会口头回应这段文字 —— 用于歌播完后主动播报提示语。
// 注意：Advance 建连是异步的，需等 WS 真正建立（进入 Listening）再发，否则发送被丢弃。
static void chat_send_detect_text(const char* text) {
  auto& engine = ai_vox::Engine::GetInstance();
  const uint32_t t0 = millis();
  while (engine.GetChatState() != ai_vox::ChatState::kListening &&
         millis() - t0 < 4000) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  char msg[256];
  snprintf(msg, sizeof(msg),
           "{\"session_id\":\"\",\"type\":\"listen\",\"state\":\"detect\",\"text\":\"%s\"}",
           text);
  engine.SendText(msg);
}

void chat_loop() {

  auto& engine = ai_vox::Engine::GetInstance();
  const auto events = g_observer->PopEvents();

  for (auto& event : events) {
    if (auto text_received_event = std::get_if<ai_vox::TextReceivedEvent>(&event)) {
      printf("on text received: %s\n", text_received_event->content.c_str());
    } else if (auto activation_event = std::get_if<ai_vox::ActivationEvent>(&event)) {
      printf("activation code: %s, message: %s\n", activation_event->code.c_str(), activation_event->message.c_str());
      set_status_label_custom(activation_event->code.c_str());
    } else if (auto state_changed_event = std::get_if<ai_vox::StateChangedEvent>(&event)) {
      printf("state changed from %" PRIu8 " to %" PRIu8 "\n",
             static_cast<uint8_t>(state_changed_event->old_state),
             static_cast<uint8_t>(state_changed_event->new_state));
      g_chat_state_cache = static_cast<uint8_t>(state_changed_event->new_state);  // 后台播歌状态机观测用
      switch (state_changed_event->new_state) {
        case ai_vox::ChatState::kIdle: {
          printf("Idle\n");
          set_status_label(PendingStatus::kIdle);
          break;
        }
        case ai_vox::ChatState::kInitted: {
          printf("kInitted\n");
          break;
        }
        case ai_vox::ChatState::kLoading: {
          printf("Loading...\n");
          set_status_label(PendingStatus::kLoading);
          break;
        }
        case ai_vox::ChatState::kLoadingFailed: {
          printf("Loading failed, please retry\n");
          set_status_label(PendingStatus::kLoadingFailed);
          break;
        }
        case ai_vox::ChatState::kStandby: {
          printf("Standby\n");
          set_status_label(PendingStatus::kStandby);
          break;
        }
        case ai_vox::ChatState::kConnecting: {
          printf("Connecting...\n");
          set_status_label(PendingStatus::kConnecting);
          break;
        }
        case ai_vox::ChatState::kListening: {
          printf("Listening...\n");
          set_status_label(PendingStatus::kListening);
          break;
        }
        case ai_vox::ChatState::kSpeaking: {
          printf("Speaking...\n");
          set_status_label(PendingStatus::kSpeaking);
          break;
        }
        default: {
          break;
        }
      }
    } else if (auto emotion_event = std::get_if<ai_vox::EmotionEvent>(&event)) {
      // 不在 LVGL 线程外操作 UI：只记录待切换表情，由 emotion_switch_timer_cb 应用
      g_pending_emotion_valid = false;
      strncpy(g_pending_emotion, emotion_event->emotion.c_str(), sizeof(g_pending_emotion) - 1);
      g_pending_emotion[sizeof(g_pending_emotion) - 1] = '\0';
      g_pending_emotion_valid = true;
    } else if (auto chat_message_event = std::get_if<ai_vox::ChatMessageEvent>(&event)) {
      switch (chat_message_event->role) {
        case ai_vox::ChatRole::kAssistant: {
          set_msg_label(chat_message_event->content.c_str());
          break;
        }
        case ai_vox::ChatRole::kUser: {
          set_msg_label(chat_message_event->content.c_str());
          break;
        }
      }
    } else if (auto mcp_tool_call_event = std::get_if<ai_vox::McpToolCallEvent>(&event)) {
      if ("self.audio_speaker.set_volume" == mcp_tool_call_event->name) {
        const auto volume_ptr = mcp_tool_call_event->param<int64_t>("volume");
        if (volume_ptr != nullptr) {
          auto& setting = Setting::GetInstance();
          uint8_t vol = static_cast<uint8_t>(std::max(0, std::min(100, (int)*volume_ptr)));
          volume_value_change(vol);
          engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
        } else {
          engine.SendMcpCallError(mcp_tool_call_event->id, "Missing valid argument: volume");
        }
      } else if ("self.audio_speaker.get_volume" == mcp_tool_call_event->name) {
        auto& setting = Setting::GetInstance();
        uint16_t volume = setting.GetVolume();
        engine.SendMcpCallResponse(mcp_tool_call_event->id, volume);
      } else if ("self.led.set" == mcp_tool_call_event->name) {
        const auto state_ptr = mcp_tool_call_event->param<bool>("state");
        if (state_ptr != nullptr) {
          digitalWrite(kLedPin, *state_ptr);
          engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
        } else {
          engine.SendMcpCallError(mcp_tool_call_event->id, "Missing valid argument: state");
        }
      } else if ("self.led.get" == mcp_tool_call_event->name) {
        const auto state = digitalRead(kLedPin) == HIGH;
        engine.SendMcpCallResponse(mcp_tool_call_event->id, state);
      } else if ("self.screen.set_brightness" == mcp_tool_call_event->name) {
        const auto brightness_ptr = mcp_tool_call_event->param<int64_t>("brightness");
        if (brightness_ptr != nullptr) {
          int percent = std::max(0, std::min(100, (int)*brightness_ptr));
          auto& setting = Setting::GetInstance();
          sun_value_change(percent);
          engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
        } else {
          engine.SendMcpCallError(mcp_tool_call_event->id, "Missing valid argument: brightness");
        }
      } else if ("self.screen.get_brightness" == mcp_tool_call_event->name) {
        auto& setting = Setting::GetInstance();
        int percent = setting.GetScreenBrightness() * 100 / 255;
        engine.SendMcpCallResponse(mcp_tool_call_event->id, percent);
      } else if ("self.screen.set_timeout" == mcp_tool_call_event->name) {
        const auto minutes_ptr = mcp_tool_call_event->param<int64_t>("minutes");
        if (minutes_ptr != nullptr) {
          int minutes = static_cast<int>(*minutes_ptr);
          time_value_change(minutes);
          engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
        } else {
          engine.SendMcpCallError(mcp_tool_call_event->id, "Missing valid argument: minutes");
        }
      } else if ("self.screen.get_timeout" == mcp_tool_call_event->name) {
        auto& setting = Setting::GetInstance();
        int minutes = static_cast<int>(setting.GetScreenTimeout() / 60000);
        engine.SendMcpCallResponse(mcp_tool_call_event->id, minutes);
      } else if ("self.photo_album.open" == mcp_tool_call_event->name) {
        // 进入识图模式（不切屏）：机器人屏背景换成随机图片，表情隐藏
        if (Photo_album::GetInstance().getImageFilesSize() == 0) {
          engine.SendMcpCallError(mcp_tool_call_event->id, "相册为空，SD 卡上没有图片");
        } else {
          engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
          g_pending_vision_enter = true;
        }
      } else if ("self.photo_album.close" == mcp_tool_call_event->name) {
        // 退出识图模式：恢复进入前的表情显示
        engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
        g_pending_vision_exit = true;
      } else if ("self.photo_album.next_image" == mcp_tool_call_event->name) {
        // 先回结果，再由 chat_ui_apply_timer_cb 在 LVGL 线程切图（show_image 会动 LVGL 对象）
        engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
        g_pending_next_photo = true;
      } else if ("self.photo_album.describe_image" == mcp_tool_call_event->name) {
        const auto question_ptr = mcp_tool_call_event->param<std::string>("question");
        std::string question =
            (question_ptr != nullptr && !question_ptr->empty()) ? *question_ptr : "请描述这张图片的内容";
        std::string answer;
        const std::string image_path = GetShownImagePath();
        if (image_path.empty()) {
          engine.SendMcpCallError(mcp_tool_call_event->id,
                                  "当前没有显示本地图片（相册为空或为网络图片），无法识图");
        } else if (VisionDescribeImage(question, image_path, answer)) {
          engine.SendMcpCallResponse(mcp_tool_call_event->id, answer);
        } else {
          engine.SendMcpCallError(mcp_tool_call_event->id, answer);
        }
      } else if ("self.camera.take_photo" == mcp_tool_call_event->name) {
        if (music_audio.is_active()) {
          engine.SendMcpCallError(mcp_tool_call_event->id,
                                  "正在播放音乐，无法使用摄像头，请先等歌曲播完");
        } else {
          const auto question_ptr = mcp_tool_call_event->param<std::string>("question");
          std::string question =
              (question_ptr != nullptr && !question_ptr->empty())
                  ? *question_ptr
                  : "看看照片里有什么？如果有认得出的人物请说明是谁。";
          std::string err;
          set_msg_label("拍照中...");
          if (Usb_camera::GetInstance().capture_to_file("/capture.jpg", err)) {
            g_pending_capture_show = true;  // LVGL 线程把拍到照片显示到机器人屏
            std::string answer;
            if (VisionDescribeImage(question, "/capture.jpg", answer)) {
              engine.SendMcpCallResponse(mcp_tool_call_event->id, answer);
            } else {
              engine.SendMcpCallError(mcp_tool_call_event->id, answer);
            }
          } else {
            engine.SendMcpCallError(mcp_tool_call_event->id, err);
          }
        }
      } else if ("self.music_player.play_song" == mcp_tool_call_event->name) {
        const auto name_ptr = mcp_tool_call_event->param<std::string>("name");
        if (name_ptr == nullptr || name_ptr->empty()) {
          engine.SendMcpCallError(mcp_tool_call_event->id, "Missing valid argument: name");
        } else {
          const int idx = match_song_index(*name_ptr);
          if (idx < 0) {
            std::string lib;
            const auto& songs = music_player.getMusicPaths();
            const size_t total = songs.size();
            if (total > 0) {
              const size_t win = total < 5 ? total : 5;
              const size_t start = total <= win ? 0 : rand() % (total - win + 1);
              for (size_t i = 0; i < win; i++) {
                lib += songs.at(start + i);
                if (i + 1 < win) lib += "、";
              }
            }
            engine.SendMcpCallError(mcp_tool_call_event->id,
                                    "曲库里没有找到\"" + *name_ptr + "\"" +
                                    (lib.empty() ? "（曲库为空）" : "。曲库里有一些歌：" + lib));
          } else {
            engine.SendMcpCallResponse(mcp_tool_call_event->id, true);
            g_bg_music_idx = static_cast<uint16_t>(idx);
            strncpy(g_bg_music_name, music_player.getMusicPaths().at(idx), sizeof(g_bg_music_name) - 1);
            g_bg_music_name[sizeof(g_bg_music_name) - 1] = '\0';
            char* dot = strrchr(g_bg_music_name, '.');
            if (dot != nullptr) *dot = '\0';
            g_bg_music_state = BgMusicState::kWaitListening;  // 等 TTS 播完（kListening）再睡眠开播
          }
        }
      }
    }
  }

  if (g_bg_music_state == BgMusicState::kWaitListening) {
    // TTS 应答播完 → 引擎转 kListening；会话自然结束则 kStandby。两者都说明扬声器已空闲，
    // 可以让 AI 睡眠并开播（避免 TTS 与音乐同时写 codec）
    if (g_chat_state_cache == static_cast<uint8_t>(ai_vox::ChatState::kListening) ||
        g_chat_state_cache == static_cast<uint8_t>(ai_vox::ChatState::kStandby)) {
      engine.Suspend();  // 停 TTS/断 WS/关麦克风与唤醒检测 → kStandby（异步入队）
      // Suspend 只是入队，必须等 SuspendInternal 真正跑完（引擎落到 kStandby，
      // WS 已关闭）再开播。否则 WS 还没断，服务器残余 TTS 的 "tts start" 会把
      // 引擎拉回 kSpeaking 重建输出引擎，与音乐解码任务并发写同一个 I2S 通道，
      // 写操作互相卡死 → 音乐无声。等不到就放弃本次播放。
      const uint32_t t0 = millis();
      while (engine.GetChatState() != ai_vox::ChatState::kSuspended &&
             millis() - t0 < 3000) {
        vTaskDelay(pdMS_TO_TICKS(10));
      }
      vTaskDelay(pdMS_TO_TICKS(100));  // 给 ws close 收尾留缓冲
      if (engine.GetChatState() == ai_vox::ChatState::kSuspended && music_audio.begin()) {
        // 不可见的第二行，所以只显示 "♪ 歌名"，把宽度留给歌名
        if (music_player.play_song_bg(g_bg_music_idx)) {
          char buf[80];
          snprintf(buf, sizeof(buf), "%s", g_bg_music_name);
          set_msg_label(buf);
          g_bg_music_state = BgMusicState::kPlaying;
        } else {
          // 曲库条目异常（索引越界/空条目）：不播，直接唤醒
          music_audio.end();
          ensure_engine_resumed();
          g_bg_music_state = BgMusicState::kIdle;
        }
      } else {
        // 两种失败：Suspend 超时（引擎还在会话中，不动它，会话自然流转）；
        // 或 begin 失败（引擎已睡 kSuspended，恢复唤醒并自动续上对话）
        if (engine.GetChatState() == ai_vox::ChatState::kSuspended) {
          ensure_engine_resumed();
        }
        g_bg_music_state = BgMusicState::kIdle;
      }
    }
  } else if (g_bg_music_state == BgMusicState::kPlaying) {
    // 引擎意外醒来（kSpeaking/kListening：服务器残留 TTS 通过未断的 WS 触发）
    // 说明没睡干净，此时输出引擎与音乐解码任务会并发写 codec → 必须停歌让 TTS 播完
    if (g_chat_state_cache == static_cast<uint8_t>(ai_vox::ChatState::kSpeaking) ||
        g_chat_state_cache == static_cast<uint8_t>(ai_vox::ChatState::kListening)) {
      music_audio.end();
      // 引擎正在会话中自己流转（TTS/收音），只清 suspended_ 停歌即可，
      // 不能 Advance（kSpeaking 下 Advance 会把 TTS 打断）
      ensure_engine_resumed(false);
      g_bg_music_state = BgMusicState::kIdle;
    } else if (music_audio.take_eof()) {
      // 播完（eof 含解码失败）：释放解码任务恢复 codec 默认配置，
      // 确认 ResumeInternal 真正跑完（wake_net 已重启）后 Advance 自动续上对话
      music_audio.end();
      ensure_engine_resumed();
      g_bg_music_state = BgMusicState::kIdle;
      // 歌播完了：让小智口头提示"xxx 播放完了，要不要再来一首"
      if (g_bg_music_name[0] != '\0') {
        char prompt[160];
        snprintf(prompt, sizeof(prompt),
                 "《%s》播放完了，请简短告诉我歌曲已播放完毕，并询问我要不要再来一首。",
                 g_bg_music_name);
        chat_send_detect_text(prompt);
        g_bg_music_name[0] = '\0';  // 已播报，防止重复提示
      }
    }
  }

  vTaskDelay(pdMS_TO_TICKS(10));
}

static void xiaozhi_chat_task(void *pvParam){
  while(1) {
     chat_loop();
     // 安全点自删：chat_loop 已完整返回（C++ 锁全部出作用域、无阻塞调用），
     // 此时 vTaskDelete(NULL) 不会把任务删在持锁/网络中间。下次进页由
     // robot_win_load 重建任务。
     if (g_chat_task_exit) {
       g_chat_task_exit = false;
       g_chat_task_handle = nullptr;
       vTaskDelete(NULL);
     }
  }
}

void robot_win_load(SCREEN_LOAD_STAUS loadstatus){
   if(loadstatus == LOADED){
        if(WiFi.status() != WL_CONNECTED){
          show_toast(lv_scr_act(), "WIFI未连接!");
          return;
        }
        screen_loaded = true;
        chat_engine_init_once();
        robot_ui_attach_once();
        chat_task_create_once();
   }else{
        screen_loaded = false;
        // 离开机器人页：屏幕对象即将销毁/重建，识图模式显示状态失效，复位防止下次进页卡在"表情不显示"
        g_vision_mode = false;
        g_pending_vision_enter = false;
        g_pending_vision_exit = false;
        g_pending_capture_show = false;
        g_pending_next_photo = false;
        g_current_emotion.clear();   // 清空表情去重标记，下次进页强制重绘表情
        efc_stop();                  // 停止 EFC 动画，释放 blob/解码器资源
        // 无后台任务占用时挂起引擎、释放摄像头、聊天任务自删（播歌/通话中离页则不动）
        chat_host_teardown();
   }
}
