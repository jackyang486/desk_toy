#include "camera.h"

#include <Arduino.h>
#include <SD_MMC.h>
#include <esp_heap_caps.h>
#include <string>

#include "ESP32_board.h"
#include "usb_camera.h"
#include "usb_disk.h"              // usb_disk_active()：U 盘模式占用 OTG 时禁拍
#include "src/generated/gui_guider.h"
#include "src/custom/custom.h"     // show_toast

/*==================== 常量 ====================*/
static const char *kCameraLvDir = "S:/camera";   // LVGL 显示用路径前缀（S: = SD_MMC）
static const char *kCameraSdDir = "/camera";     // SD 卡存储目录（capture_to_file 用 SD_MMC 路径）
static constexpr int kPreviewW = 240;            // 预览尺寸 = 内部缩放缓冲尺寸（decode_latest_to 要求）
static constexpr int kPreviewH = 320;
static constexpr size_t kPreviewBufSize = (size_t)kPreviewW * kPreviewH * sizeof(uint16_t);

/*==================== 状态 ====================*/
static MusicPathList g_photo_files;       // 已拍照片文件名（PSRAM 路径池）
static int g_photo_index = 0;
// lv_image_set_src() 对文件路径只保存指针不拷贝，解码在之后的绘制阶段，
// 路径缓冲必须常驻（单例静态成员满足），否则是野指针
static char g_photo_lv_path[256] = {0};

static lv_timer_t *g_ui_timer = nullptr;  // 50ms：收拍照结果 + 上预览帧
static TaskHandle_t g_capture_task = nullptr;

static volatile bool g_page_active = false;

// 拍照任务 → LVGL 线程的结果交接（真正的 lv_* 调用必须在 LVGL 线程做）
static volatile bool g_capture_finished = false;
static volatile bool g_capture_ok = false;
static char g_capture_err[96] = {0};

/*==================== 实时预览 ====================*/
// 三缓冲流水：预览任务写 fill，写完翻到 show；LVGL 定时器把 show 挂给 img_photo。
// LVGL 绘制 show 的同时任务在写 fill，互不踩踏（偶发撕裂可接受，取景器够用）。
static lv_obj_t *g_preview_img = nullptr;                  // cont_camera 里的取景画面
static uint16_t *g_preview_bufs[3] = {nullptr, nullptr, nullptr};
static lv_image_dsc_t g_preview_dsc[3] = {};
static int g_fill_idx = 0;                                 // 预览任务正在写的缓冲
static int g_show_idx = 0;                                 // LVGL 正在显示的缓冲
static volatile bool g_preview_new = false;                // 有新帧待显示
static volatile bool g_preview_stop = false;               // 通知预览任务退出
static volatile bool g_preview_failed = false;             // 启动失败（LVGL 线程 toast）
static char g_preview_err[96] = {0};
static TaskHandle_t g_preview_task = nullptr;

static void free_preview_bufs(void) {
    for (int i = 0; i < 3; ++i) {
        if (g_preview_bufs[i] != nullptr) {
            heap_caps_free(g_preview_bufs[i]);
            g_preview_bufs[i] = nullptr;
        }
        g_preview_dsc[i].data = nullptr;   // 防止定时器把已释放的缓冲挂给 img
    }
}

// 预览任务：start_preview 首次枚举摄像头约 5 秒（阻塞，不能放 LVGL 线程），
// 之后循环"解码最新帧 → 翻缓冲"。拍照中（s_busy）自动跳过，拍完自动恢复。
// 首次上电摄像头常来不及枚举，失败后清理 host 并重试，避免"首次进页黑屏"。
static void preview_task(void *param) {
    (void)param;

    std::string err;
    bool started = false;
    for (int attempt = 0; attempt < 3 && !g_preview_stop; ++attempt) {
        if (Usb_camera::GetInstance().start_preview(err)) {
            started = true;
            break;
        }
        // init() 失败时 s_usb 已 start 但 s_inited 仍为 false，必须先彻底清理，
        // 否则下一次 init() 会重复 new USB_STREAM / 重复 uvcConfiguration
        Usb_camera::GetInstance().release();
        // 分段等待，保证 UNLOAD 置 g_preview_stop 后能及时退出，不卡住切页
        for (int i = 0; i < 20 && !g_preview_stop; ++i) {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
    }
    if (!started) {
        if (!g_preview_stop) {
            snprintf(g_preview_err, sizeof(g_preview_err), "%s", err.c_str());
            g_preview_failed = true;
        }
        g_preview_task = nullptr;
        vTaskDelete(NULL);
        return;
    }

    bool alloc_ok = true;
    for (int i = 0; i < 3; ++i) {
        if (g_preview_bufs[i] == nullptr) {
            g_preview_bufs[i] = static_cast<uint16_t *>(
                heap_caps_malloc(kPreviewBufSize, MALLOC_CAP_SPIRAM));
        }
        if (g_preview_bufs[i] == nullptr) alloc_ok = false;
    }
    if (!alloc_ok) {
        snprintf(g_preview_err, sizeof(g_preview_err), "内存不足：无法分配预览缓冲");
        g_preview_failed = true;
        Usb_camera::GetInstance().stop_preview();
        free_preview_bufs();
        g_preview_task = nullptr;
        vTaskDelete(NULL);
        return;
    }
    for (int i = 0; i < 3; ++i) {
        lv_image_dsc_t *dsc = &g_preview_dsc[i];
        memset(dsc, 0, sizeof(*dsc));
        dsc->header.magic = LV_IMAGE_HEADER_MAGIC;   // 同 music_tag.cpp 封面图的 RGB565 内存图
        dsc->header.cf = LV_COLOR_FORMAT_RGB565;
        dsc->header.w = kPreviewW;
        dsc->header.h = kPreviewH;
        dsc->header.stride = kPreviewW * sizeof(uint16_t);
        dsc->data_size = kPreviewBufSize;
        dsc->data = reinterpret_cast<const uint8_t *>(g_preview_bufs[i]);
    }

    while (!g_preview_stop) {
        uint16_t *back = g_preview_bufs[g_fill_idx];
        if (Usb_camera::GetInstance().decode_latest_to(back, kPreviewW, kPreviewH)) {
            g_show_idx = g_fill_idx;               // 这帧写完了，交给 LVGL 显示
            g_fill_idx = (g_fill_idx + 1) % 3;     // 下一帧写第三个缓冲
            g_preview_new = true;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }

    Usb_camera::GetInstance().stop_preview();
    g_preview_task = nullptr;
    vTaskDelete(NULL);
}

/*==================== 照片列表与显示 ====================*/
// scanDirEach 回调：文件名直接拷进 PSRAM 路径池
static bool photo_path_sink(void *ctx, const char *name) {
    return static_cast<MusicPathList *>(ctx)->push(name);
}

static void refresh_photo_list(void) {
    g_photo_files.clear();
    board.scanDirEach(kCameraLvDir, photo_path_sink, &g_photo_files, IMG_TYPE);
}

static void show_current_photo(void) {
    if (guider_ui.screen_camera_img_photo == nullptr) return;
    // CONTAIN 完整显示会留黑边：照片外的区域用黑色打底，避免露出底层控件
    lv_obj_set_style_bg_color(guider_ui.screen_camera_img_photo,
                              lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(guider_ui.screen_camera_img_photo, 255,
                            LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_remove_flag(guider_ui.screen_camera_img_photo, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(guider_ui.screen_camera_img_photo, LV_OBJ_FLAG_EVENT_BUBBLE);
    if (guider_ui.screen_camera_cont_photo != nullptr) {
        lv_obj_add_flag(guider_ui.screen_camera_cont_photo, LV_OBJ_FLAG_EVENT_BUBBLE);
    }
    if (g_photo_files.empty()) {
        lv_image_set_src(guider_ui.screen_camera_img_photo, NULL);
        return;
    }
    if (g_photo_index >= static_cast<int>(g_photo_files.size())) g_photo_index = 0;
    if (g_photo_index < 0) g_photo_index = 0;
    lv_snprintf(g_photo_lv_path, sizeof(g_photo_lv_path), "%s/%s",
                kCameraLvDir, g_photo_files.at(g_photo_index));
    lv_image_set_src(guider_ui.screen_camera_img_photo, g_photo_lv_path);
    lv_image_set_inner_align(guider_ui.screen_camera_img_photo, LV_IMAGE_ALIGN_CONTAIN);
}

// 切到照片浏览视图（与 events_init.c 里手势 DIR_RIGHT 的动画一致）
static void switch_to_photo_view(void) {
    if (guider_ui.screen_camera_cont_photo == nullptr) return;
    ui_animation(guider_ui.screen_camera_cont_photo, 500, 0,
                 lv_obj_get_x(guider_ui.screen_camera_cont_photo), 0,
                 &lv_anim_path_linear, 0, 0, 0, 0,
                 (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
    ui_animation(guider_ui.screen_camera_cont_camera, 500, 0,
                 lv_obj_get_x(guider_ui.screen_camera_cont_camera), 240,
                 &lv_anim_path_linear, 0, 0, 0, 0,
                 (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
}

/*==================== 拍照 ====================*/
// 拍照任务：capture_to_file 内含解码 + 重编码 + 写 SD（约 1~2 秒），不能占 LVGL 线程。
// 预览模式下收流保持，capture_to_file 直接取最新帧，拍完取景器自动恢复。
// 文件名自动递增，不覆盖旧照片。
static void capture_task(void *param) {
    (void)param;

    if (!SD_MMC.exists(kCameraSdDir)) {
        SD_MMC.mkdir(kCameraSdDir);
    }
    char path[64];
    int idx = 1;
    for (; idx < 10000; ++idx) {
        snprintf(path, sizeof(path), "%s/cap%04d.jpg", kCameraSdDir, idx);
        if (!SD_MMC.exists(path)) break;
    }

    std::string err;
    g_capture_ok = false;
    if (Usb_camera::GetInstance().capture_to_file(path, err)) {
        g_capture_ok = true;
    } else {
        snprintf(g_capture_err, sizeof(g_capture_err), "%s", err.c_str());
    }
    g_capture_finished = true;
    g_capture_task = nullptr;
    vTaskDelete(NULL);
}

static void capture_btn_cb(lv_event_t *e) {
    (void)e;
    if (g_capture_task != nullptr) return;   // 正在拍照，忽略连点
    if (usb_disk_active()) {
        show_toast(lv_scr_act(), "U盘模式运行中，无法拍照");
        return;
    }
    show_toast(lv_scr_act(), "拍照中...");
    if (xTaskCreatePinnedToCore(capture_task, "cam_cap", 8192, NULL, 1,
                                &g_capture_task, 1) != pdPASS) {
        g_capture_task = nullptr;
        show_toast(lv_scr_act(), "拍照任务创建失败");
    }
}

/*==================== LVGL 定时器（50ms）====================*/
static void camera_ui_timer_cb(lv_timer_t *t) {
    (void)t;
    if (!g_page_active) return;   // 页面未激活：不触碰任何 lv_obj

    // 1) 拍照结果
    if (g_capture_finished) {
        g_capture_finished = false;
        if (g_capture_ok) {
            refresh_photo_list();
            g_photo_index = static_cast<int>(g_photo_files.size()) - 1;   // 显示最新一张
            show_current_photo();
            switch_to_photo_view();
        } else if (g_capture_err[0] != '\0') {
            show_toast(lv_scr_act(), g_capture_err);
            g_capture_err[0] = '\0';
        }
    }

    // 2) 预览启动结果（失败提示一次性）
    if (g_preview_failed) {
        g_preview_failed = false;
        if (g_preview_err[0] != '\0') {
            show_toast(lv_scr_act(), g_preview_err);
            g_preview_err[0] = '\0';
        }
    }

    // 3) 预览帧上屏（set_src 本身会触发重绘）
    if (g_preview_new && g_preview_img != nullptr) {
        g_preview_new = false;
        if (g_preview_dsc[g_show_idx].data != nullptr) {
            lv_image_set_src(g_preview_img, &g_preview_dsc[g_show_idx]);
        }
    }
}

/*==================== 照片浏览 ====================*/
static void photo_pre_cb(lv_event_t *e) {
    (void)e;
    if (g_photo_files.empty()) return;
    g_photo_index = g_photo_index <= 0
                        ? static_cast<int>(g_photo_files.size()) - 1
                        : g_photo_index - 1;
    show_current_photo();
}

static void photo_next_cb(lv_event_t *e) {
    (void)e;
    if (g_photo_files.empty()) return;
    g_photo_index = (g_photo_index + 1 >= static_cast<int>(g_photo_files.size()))
                        ? 0
                        : g_photo_index + 1;
    show_current_photo();
}

/*==================== 页面加载 ====================*/
static void camera_page_init(void) {
    // 不能用"只建一次"的静态布尔：首次进页时 screen_camera_del==true 会重建整页，
    // 若之后又发生重建，g_preview_img 就成了野指针。以父容器指针是否变化为准。
    static lv_obj_t *s_init_parent = nullptr;
    if (s_init_parent == guider_ui.screen_camera_cont_camera &&
        g_preview_img != nullptr && g_ui_timer != nullptr) return;
    s_init_parent = guider_ui.screen_camera_cont_camera;

    // cont_camera 里的取景画面（铺满 240×320）
    g_preview_img = lv_image_create(guider_ui.screen_camera_cont_camera);
    lv_obj_set_pos(g_preview_img, 0, 0);
    lv_obj_set_size(g_preview_img, kPreviewW, kPreviewH);
    lv_obj_set_style_bg_color(g_preview_img, lv_color_hex(0x000000),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(g_preview_img, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // "拍照"按钮（GUI Guider 生成的页面上没有，代码补建），浮在取景画面底部居中：
    // 35×35 半透明圆形快门样式，无文字
    lv_obj_t *btn = lv_button_create(guider_ui.screen_camera_cont_camera);
    lv_obj_set_pos(btn, 102, 260);   // (240-35)/2 底部居中
    lv_obj_set_size(btn, 35, 35);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn, LV_OPA_50, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(btn, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(btn, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(btn, LV_OPA_70, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(btn, capture_btn_cb, LV_EVENT_CLICKED, NULL);

    // 照片左右切换按钮（生成的页面上没有事件，这里注册）
    lv_obj_add_event_cb(guider_ui.screen_camera_btn_pre, photo_pre_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(guider_ui.screen_camera_btn_next, photo_next_cb, LV_EVENT_CLICKED, NULL);

    // UI 定时器：收拍照结果 + 上预览帧。常驻（页面卸载后空转开销可忽略）
    if (g_ui_timer == nullptr) {
        g_ui_timer = lv_timer_create(camera_ui_timer_cb, 50, NULL);
    }
}

void camera_win_load(SCREEN_LOAD_STAUS status) {
    if (status == UNLOAD) {
        // 0) 先关页面激活标志：定时器立即停止触碰任何 lv_obj / 已释放的缓冲
        g_page_active = false;
        // 1) 停预览任务：connectWait(6000) 不可中断，等待上限须覆盖一次完整枚举，
        //    否则超时后 free_preview_bufs/release 会与仍在运行的任务撞成野指针
        if (g_preview_task != nullptr) {
            g_preview_stop = true;
            const uint32_t t0 = millis();
            while (g_preview_task != nullptr && millis() - t0 < 7000) {
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            g_preview_stop = false;
        }
        // 2) 等拍照任务退出（capture_to_file 最坏 ~6.5s：切档 240ms +
        //    丢切档后 2 帧稳定画面 2s + 等正式帧 4s）
        if (g_capture_task != nullptr) {
            const uint32_t t0 = millis();
            while (g_capture_task != nullptr && millis() - t0 < 8000) {
                vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
        // 3) 挂起的结果作废，避免定时器在页面销毁后触碰对象
        g_capture_finished = false;
        g_capture_err[0] = '\0';
        g_preview_new = false;
        g_preview_failed = false;
        g_preview_err[0] = '\0';
        if (g_preview_img != nullptr) {
            lv_image_set_src(g_preview_img, NULL);   // 先断开，再释放缓冲
        }
        free_preview_bufs();
        // 4) 释放 USB 摄像头资源（host 任务 + PSRAM 缓冲），把 OTG 还回去：
        //    U 盘模式恢复可用；下次进页重新枚举摄像头（约 5 秒）
        Usb_camera::GetInstance().release();
        return;
    }
    if (status != LOADED) {
        return;
    }

    camera_page_init();
    g_page_active = true;   // 定时器从此可以上预览帧 / 收拍照结果
    refresh_photo_list();
    show_current_photo();
    // 启动取景器（任务内部处理枚举耗时与失败提示）
    if (g_preview_task == nullptr) {
        g_preview_stop = false;
        if (xTaskCreatePinnedToCore(preview_task, "cam_prev", 8192, NULL, 1,
                                    &g_preview_task, 1) != pdPASS) {
            g_preview_task = nullptr;
            show_toast(lv_scr_act(), "预览任务创建失败");
        }
    }
}
