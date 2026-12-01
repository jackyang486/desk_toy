#include "usb_camera.h"

#include <USB_STREAM.h>
#include <JPEGDEC.h>
#include <JPEGENC.h>
#include <SD_MMC.h>
#include "usb_disk.h"
#include "esp_heap_caps.h"
#include <new>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {

// 摄像头为 1MP 原生 1280×720（实测档位有 240×320 / 480×320 / 640×480 / 1080×608 等多档）。
// 初始请求用 480×320（一定匹配得上，保证能连上）；之后按用途惰性切档。
// ESP32-S3 USB Host 只有 Full Speed（12Mbps，有效 ~1MB/s）：
//   预览锁 ≤480×320（~30KB/帧）保证流畅；拍照切 240×320 档（与屏同尺寸竖版）。
constexpr uint16_t kFrameW = 480;
constexpr uint16_t kFrameH = 320;
constexpr uint16_t kPreviewMaxW = 480;    // 预览档上限：FS 带宽只够这个量级跑流畅帧率
constexpr uint16_t kPreviewMaxH = 320;
constexpr uint16_t kCapMaxW = 1280;       // 预览解码上限（防垃圾数据），拍照档另取
constexpr uint16_t kCapMaxH = 720;
constexpr uint16_t kPhotoMaxW = 240;      // 拍照保存档：240×320 正好满屏竖版，
constexpr uint16_t kPhotoMaxH = 320;      // 浏览无需缩放、识图上传体积小
// 库的 xfer_buffer_size 和 frame_buffer_size 都必须 >= 一整帧：
//   xfer_buffer_size 不够时驱动直接丢整帧（usb_stream.c 的 Transfer buffer overflow）
//   frame_buffer_size 同时是协商用的 dwMaxVideoFrameSize，给小了摄像头会压低
//   JPEG 质量甚至截断帧来塞进去，画面直接变糊/发花。
// 实测最高档一帧可达 ~374KB，256KB 会被 on_frame 当超长帧丢掉 → 给足 512KB。
constexpr uint32_t kBufSize = 512 * 1024;
constexpr uint16_t kOutW = 240;           // 预览显示尺寸：竖版 240×320（与屏同尺寸铺满）
constexpr uint16_t kOutH = 320;           //
constexpr size_t kPhotoJpegBuf = 128 * 1024;  // 240×320 重编码输出缓冲（实际约 20~40KB）

USB_STREAM* s_usb = nullptr;
bool s_inited = false;
bool s_host_started = false;  // OTG 已切到 host 模式后，TinyUSB 设备模式（U盘）不可再用
// 本次开机 OTG 曾被 esp-idf usb_host 驱动初始化过。esp32-hal-tinyusb.c 明确注释：
// S3 上 OTG 初始化后 shall never be deinited（除 bootrom 重启），TinyUSB device
// 无法再干净接管 → 本次开机 U 盘模式不可用，必须重启恢复。此标志永不清零。
bool s_otg_touched = false;
volatile bool s_cam_connected = false;
volatile bool s_busy = false;      // capture_to_file 进行中（release 时避让）
volatile bool s_preview_active = false;  // 预览模式：收流常开
volatile bool s_frame_locked = false;    // 正在拷贝/解码 s_jpeg_buf：on_frame 丢帧防撕裂
volatile uint32_t s_frame_seq = 0;       // 收到的帧序号（预览去重：只解码新帧）
uint32_t s_preview_last_seq = 0;         // 预览已解码到的帧序号（仅预览任务访问）
uint16_t s_cur_w = kFrameW;              // 当前协商档位（预览/拍照在两套档位间切换）
uint16_t s_cur_h = kFrameH;              // 仅 init/capture/start_preview 任务上下文访问，s_busy 互斥

uint8_t* s_xfer_a = nullptr;    // PSRAM：USB 传输缓冲（双缓冲）
uint8_t* s_xfer_b = nullptr;
uint8_t* s_frame_buf = nullptr; // PSRAM：驱动帧缓冲
uint8_t* s_jpeg_buf = nullptr;  // PSRAM：最新一帧 JPEG 的副本（回调任务写、拍照线程读）
uint8_t* s_rgb_buf = nullptr;   // PSRAM：解码后的整幅 RGB565，按实际解码尺寸按需分配
size_t s_rgb_cap = 0;           // 当前容量（字节），避免每帧重复分配
uint8_t* s_out_rgb = nullptr;   // PSRAM：缩放后的 240×320 RGB565
volatile size_t s_jpeg_len = 0;
volatile int s_dec_w = 0;       // 实际解码尺寸（按摄像头协商结果）
volatile int s_dec_h = 0;
SemaphoreHandle_t s_frame_sem = nullptr;

// USB 任务回调：收到一帧 MJPEG（即 JPEG）就拷进 s_jpeg_buf 并通知拍照线程。
// 预览解码期间 s_frame_locked=true：新帧直接丢弃，避免拷贝撕裂解码中的缓冲。
void on_frame(uvc_frame* frame, void* arg) {
    if (frame == nullptr || frame->data == nullptr || s_jpeg_buf == nullptr) return;
    const size_t len = frame->data_bytes;
    if (len < 2 || len > kBufSize) return;
    if (s_frame_locked) return;
    memcpy(s_jpeg_buf, frame->data, len);
    s_jpeg_len = len;
    s_frame_seq++;
    xSemaphoreGive(s_frame_sem);
}

void on_state(usb_stream_state_t state, void* arg) {
    s_cam_connected = (state == STREAM_CONNECTED);
}

// 按解码后尺寸准备整幅 RGB565 缓冲。720P 全解要 1.8MB，HALF 只要 460KB，
// 按需扩缩避免长期占用大块 PSRAM（与其他页面共存时很重要）。
bool ensure_rgb_buf(int w, int h) {
    const size_t need = (size_t)w * h * sizeof(uint16_t);
    if (need == 0) return false;
    if (s_rgb_buf != nullptr && s_rgb_cap >= need) return true;
    if (s_rgb_buf != nullptr) {
        heap_caps_free(s_rgb_buf);
        s_rgb_buf = nullptr;
        s_rgb_cap = 0;
    }
    s_rgb_buf = (uint8_t*)heap_caps_malloc(need, MALLOC_CAP_SPIRAM);
    if (s_rgb_buf == nullptr) return false;
    s_rgb_cap = need;
    return true;
}

// JPEGDEC 绘制回调：按 MCU 块拼进整幅 RGB565 缓冲。
// 注意 pDraw->iWidth 是"补齐到 MCU 边界"的块宽（源缓冲行距），iWidthUsed 才是
// 该块在图像内的有效宽度。用 iWidth 当拷贝长度会把补齐像素写到下一行开头，
// 造成整幅图像逐行错位、看起来发花/发糊 —— 必须按 iWidthUsed 拷贝，且不越过图像右边界。
int on_decode_draw(JPEGDRAW* pDraw) {
    if (s_rgb_buf == nullptr) return 0;
    uint16_t* dst = (uint16_t*)s_rgb_buf;
    const int w = s_dec_w;
    const int h = s_dec_h;
    int copy_w = (pDraw->iWidthUsed > 0) ? pDraw->iWidthUsed : pDraw->iWidth;
    if (pDraw->x + copy_w > w) copy_w = w - pDraw->x;
    if (copy_w <= 0) return 1;
    for (int j = 0; j < pDraw->iHeight; ++j) {
        const int y = pDraw->y + j;
        if (y >= h) break;
        memcpy(&dst[y * w + pDraw->x],
               pDraw->pPixels + j * pDraw->iWidth,   // 源缓冲行距是补齐后的 iWidth
               (size_t)copy_w * sizeof(uint16_t));
    }
    return 1;
}

// RGB565 双线性插值（fx/fy 为 0~255 的小数权重）
uint16_t bilerp565(uint16_t a, uint16_t b, uint16_t c, uint16_t d, int fx, int fy) {
    const int wa = (256 - fx) * (256 - fy), wb = fx * (256 - fy);
    const int wc = (256 - fx) * fy,       wd = fx * fy;
    const int r = (((a >> 11) & 31) * wa + ((b >> 11) & 31) * wb +
                   ((c >> 11) & 31) * wc + ((d >> 11) & 31) * wd) >> 16;
    const int g = (((a >> 5) & 63) * wa + ((b >> 5) & 63) * wb +
                   ((c >> 5) & 63) * wc + ((d >> 5) & 63) * wd) >> 16;
    const int bl = ((a & 31) * wa + (b & 31) * wb +
                    (c & 31) * wc + (d & 31) * wd) >> 16;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

// 面积平均（box filter）：把源矩形内所有像素按 RGB565 分量求均值。
// 大倍率缩小时双线性只采 2×2 邻域，会丢掉大部分源像素并走样，画面发糊发平；
// 面积平均把每个源像素的信息都压进目标像素，锐度和层次明显更好。
uint16_t box_avg565(const uint16_t* src, int stride,
                    int x0, int x1, int y0, int y1) {
    uint32_t r = 0, g = 0, b = 0, n = 0;
    for (int y = y0; y < y1; ++y) {
        const uint16_t* p = src + (size_t)y * stride + x0;
        for (int x = x0; x < x1; ++x, ++p) {
            r += (*p >> 11) & 31;
            g += (*p >> 5) & 63;
            b += *p & 31;
            ++n;
        }
    }
    if (n == 0) return 0;
    return (uint16_t)(((r / n) << 11) | ((g / n) << 5) | (b / n));
}

// 中心裁剪 + 缩放：横版 (s_dec_w×s_dec_h) → 竖版 kOutW×kOutH
// 裁剪宽 = h * (kOutW/kOutH)，保比例只切左右两侧。
// 缩小用面积平均，放大用双线性。
void crop_and_scale() {
    const int w = s_dec_w, h = s_dec_h;
    const int crop_w = h * kOutW / kOutH;
    const int crop_x = (w - crop_w) / 2;
    const uint16_t* src = (const uint16_t*)s_rgb_buf;
    uint16_t* dst = (uint16_t*)s_out_rgb;

    // 1:1 快速路径（无缩放，纯拷贝）
    if (crop_w == (int)kOutW && h == (int)kOutH) {
        for (int y = 0; y < (int)kOutH; ++y) {
            memcpy(dst + y * kOutW, src + y * w + crop_x,
                   (size_t)kOutW * sizeof(uint16_t));
        }
        return;
    }

    if (crop_w > (int)kOutW || h > (int)kOutH) {
        // 缩小：每个输出像素对应一块源矩形，整块求均值
        for (int oy = 0; oy < (int)kOutH; ++oy) {
            int ya = (int)((uint64_t)oy * h / kOutH);
            int yb = (int)((uint64_t)(oy + 1) * h / kOutH);
            if (yb <= ya) yb = ya + 1;
            if (yb > h) yb = h;
            for (int ox = 0; ox < (int)kOutW; ++ox) {
                int xa = (int)((uint64_t)ox * crop_w / kOutW);
                int xb = (int)((uint64_t)(ox + 1) * crop_w / kOutW);
                if (xb <= xa) xb = xa + 1;
                if (xb > crop_w) xb = crop_w;
                dst[oy * kOutW + ox] =
                    box_avg565(src, w, crop_x + xa, crop_x + xb, ya, yb);
            }
        }
        return;
    }

    // 放大：双线性插值
    const uint32_t sx_step = (uint32_t)(((uint64_t)crop_w << 16) / kOutW);
    const uint32_t sy_step = (uint32_t)(((uint64_t)h     << 16) / kOutH);
    for (int oy = 0; oy < (int)kOutH; ++oy) {
        const uint32_t sy = (uint32_t)oy * sy_step;
        const int y0 = sy >> 16;
        const int fy = (sy >> 8) & 255;
        const uint16_t* row0 = src + y0 * w + crop_x;
        const uint16_t* row1 = (y0 + 1 < h) ? row0 + w : row0;
        uint16_t* drow = dst + oy * kOutW;
        uint32_t sx = 0;
        for (int ox = 0; ox < (int)kOutW; ++ox, sx += sx_step) {
            const int x0 = sx >> 16;
            const int fx = (sx >> 8) & 255;
            const uint16_t* p = row0 + x0;
            const uint16_t* q = row1 + x0;
            const uint16_t b = (x0 + 1 < crop_w) ? p[1] : p[0];
            const uint16_t d = (x0 + 1 < crop_w) ? q[1] : q[0];
            drow[ox] = bilerp565(p[0], b, q[0], d, fx, fy);
        }
    }
}

// s_jpeg_buf 里的 JPEG（len 字节）→ 解码整幅 RGB565 → 中心裁剪缩放到 s_out_rgb（240×320）。
// 仅供实时预览（decode_latest_to）使用；拍照已改为直接存原始 MJPEG，不再经过此链路。
// JPEGDEC 对象（~18KB）不能放任务栈也不常驻——用时从堆分配，用完释放。
// 调用方负责互斥（s_busy / s_frame_locked）。
bool decode_to_out_rgb(size_t len) {
    if (len < 4 || s_jpeg_buf[0] != 0xFF || s_jpeg_buf[1] != 0xD8) return false;

    void* dec_mem = heap_caps_malloc(sizeof(JPEGDEC), MALLOC_CAP_8BIT);
    if (dec_mem == nullptr) dec_mem = heap_caps_malloc(sizeof(JPEGDEC), MALLOC_CAP_SPIRAM);
    if (dec_mem == nullptr) return false;
    JPEGDEC* dec = new (dec_mem) JPEGDEC();
    bool dec_ok = false;
    if (dec->openRAM(s_jpeg_buf, (int)len, on_decode_draw)) {
        const int jpg_w = dec->getWidth();   // JPEG 原始尺寸（不是缩放后的）
        const int jpg_h = dec->getHeight();
        if (jpg_w > 0 && jpg_h > 0 &&
            jpg_w <= (int)kCapMaxW && jpg_h <= (int)kCapMaxH) {
            dec->setPixelType(RGB565_LITTLE_ENDIAN);  // 与 LVGL 的 RGB565 内存图字节序一致
            // 720P 用 DCT 域半尺寸解码：每个 2×2 块做像素平均，天然抗混叠，
            // 比"全解 1280×720 再用双线性缩到 240×320"保留更多细节，且快约 4 倍。
            // 此时 draw 回调的坐标空间变为 (w+1)/2 × (h+1)/2，s_dec_w/h 必须同步。
            const bool half = (jpg_w >= 2 * (int)kOutW && jpg_h >= 2 * (int)kOutH);
            s_dec_w = half ? (jpg_w + 1) / 2 : jpg_w;
            s_dec_h = half ? (jpg_h + 1) / 2 : jpg_h;
            if (ensure_rgb_buf(s_dec_w, s_dec_h)) {
                dec_ok = (dec->decode(0, 0, half ? JPEG_SCALE_HALF : 0) == 1);
            }
            if (!dec_ok && half) {
                // 少数子采样/平台优化路径不支持 HALF，重新打开后退回全尺寸解码
                s_dec_w = jpg_w;
                s_dec_h = jpg_h;
                if (ensure_rgb_buf(s_dec_w, s_dec_h)) {
                    dec->close();
                    if (dec->openRAM(s_jpeg_buf, (int)len, on_decode_draw)) {
                        dec->setPixelType(RGB565_LITTLE_ENDIAN);
                        dec_ok = (dec->decode(0, 0, 0) == 1);
                    }
                }
            }
        }
        dec->close();
    }
    dec->~JPEGDEC();
    heap_caps_free(dec_mem);
    if (!dec_ok) return false;

    // 尺寸变化时才需要关注分辨率，但调试日志已按要求移除
    crop_and_scale();
    return true;
}

// 从 JPEG 的 SOF 段读宽高，避免"已经是 240×320 档还重编码一次"造成二次压缩。
bool jpeg_dimensions(const uint8_t* p, size_t len, int& w, int& h) {
    if (len < 4 || p[0] != 0xFF || p[1] != 0xD8) return false;
    size_t i = 2;
    while (i + 9 < len) {
        if (p[i] != 0xFF) { ++i; continue; }
        const uint8_t m = p[i + 1];
        if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) { i += 2; continue; }
        if (i + 4 > len) return false;
        const size_t seg = ((size_t)p[i + 2] << 8) | p[i + 3];
        if ((m >= 0xC0 && m <= 0xC3) || (m >= 0xC5 && m <= 0xC7) ||
            (m >= 0xC9 && m <= 0xCB) || (m >= 0xCD && m <= 0xCF)) {
            h = ((int)p[i + 5] << 8) | p[i + 6];
            w = ((int)p[i + 7] << 8) | p[i + 8];
            return true;
        }
        if (seg < 2) return false;
        i += 2 + seg;
    }
    return false;
}

// 摄像头描述符里没有 240×320 档（uvc_frame_size_reset 只接受列表中精确存在的
// 尺寸），拍照拿到的仍是 480×320 横版帧。这里解码后中心裁剪成 240×320 竖版
// 再重编码：与预览取景视野完全一致（所见即所得），照片在屏上正好满屏。
// 输出缓冲由调用方 heap_caps_free；任何失败返回 false 由调用方回退直存原始帧。
bool make_photo_jpeg(size_t src_len, uint8_t*& out_buf, size_t& out_len) {
    out_buf = nullptr;
    out_len = 0;
    if (!decode_to_out_rgb(src_len)) return false;   // s_out_rgb = 240×320 RGB565

    uint8_t* buf = (uint8_t*)heap_caps_malloc(kPhotoJpegBuf, MALLOC_CAP_SPIRAM);
    if (buf == nullptr) return false;
    void* mem = heap_caps_malloc(sizeof(JPEGENC), MALLOC_CAP_8BIT);
    if (mem == nullptr) {
        heap_caps_free(buf);
        return false;
    }
    // JPEGENC 内含 2KB 文件缓冲，放堆上避免挤占拍照任务栈
    JPEGENC* enc = new (mem) JPEGENC();
    JPEGENCODE jpe;
    int rc = enc->open(buf, (int)kPhotoJpegBuf);
    if (rc == JPEGE_SUCCESS) {
        rc = enc->encodeBegin(&jpe, kOutW, kOutH, JPEGE_PIXEL_RGB565,
                              JPEGE_SUBSAMPLE_444, JPEGE_Q_HIGH);
    }
    if (rc == JPEGE_SUCCESS) {
        rc = enc->addFrame(&jpe, s_out_rgb, (int)kOutW * 2);  // iPitch = 字节/行
    }
    const int sz = enc->close();   // 返回压缩后总字节数
    enc->~JPEGENC();
    heap_caps_free(mem);
    if (rc != JPEGE_SUCCESS || sz <= 0 || (size_t)sz > kPhotoJpegBuf) {
        heap_caps_free(buf);
        return false;
    }
    out_buf = buf;
    out_len = (size_t)sz;
    return true;
}

// 在摄像头声明的档位列表里选像素最多且不超过 max_w×max_h 的一档。
bool pick_frame(uint16_t max_w, uint16_t max_h,
                uint16_t& out_w, uint16_t& out_h, uint32_t& out_interval) {
    if (s_usb == nullptr) return false;
    size_t list_size = 0, cur_index = 0;
    s_usb->uvcCamGetFrameListSize(&list_size, &cur_index);
    if (list_size == 0 || list_size > 64) return false;
    uvc_frame_size_t* list = (uvc_frame_size_t*)heap_caps_malloc(
        list_size * sizeof(uvc_frame_size_t), MALLOC_CAP_8BIT);
    if (list == nullptr) return false;
    bool ok = false;
    if (s_usb->uvcCamGetFrameSize(list) != nullptr) {
        uint32_t best_px = 0;
        for (size_t i = 0; i < list_size; ++i) {
            const uvc_frame_size_t& f = list[i];
            if (f.width == 0 || f.height == 0 ||
                f.width > max_w || f.height > max_h) continue;
            const uint32_t px = (uint32_t)f.width * f.height;
            if (px > best_px) {
                best_px = px;
                out_w = f.width;
                out_h = f.height;
                // 用该档自己声明的间隔，否则 uvc_frame_size_reset 会判为不支持并回退
                out_interval = f.interval ? f.interval : FRAME_INTERVAL_FPS_15;
                ok = true;
            }
        }
    }
    heap_caps_free(list);
    return ok;
}

// 切到不超过 max_w×max_h 的最大档。uvcCamFrameReset 必须在流 suspend 状态下
// 调用才生效；返回后流保持 suspend，由调用方决定何时 resume。
// 已在目标档时不动流直接返回 true，调用方据此判断"本次是否真的切了档"。
bool switch_frame(uint16_t max_w, uint16_t max_h) {
    uint16_t w = 0, h = 0;
    uint32_t interval = FRAME_INTERVAL_FPS_15;
    if (!pick_frame(max_w, max_h, w, h, interval)) return false;
    if (w == s_cur_w && h == s_cur_h) return true;
    s_usb->uvcCamSuspend(nullptr);
    vTaskDelay(pdMS_TO_TICKS(120));   // suspend 异步生效
    s_usb->uvcCamFrameReset(w, h, interval);
    vTaskDelay(pdMS_TO_TICKS(120));   // reset 异步生效
    s_cur_w = w;
    s_cur_h = h;
    return true;
}
}  // namespace

Usb_camera& Usb_camera::GetInstance() {
    static Usb_camera inst;
    return inst;
}

bool Usb_camera::host_started() {
    return s_host_started;
}

bool Usb_camera::otg_touched() {
    return s_otg_touched;
}

bool Usb_camera::init(std::string& err_msg) {
    if (s_inited) return true;

    // 缓冲全放 PSRAM（usb_host_uvc 组件支持 Frame buffers in PSRAM），
    // 内部堆只剩 ~60KB，放不下这批缓冲
    s_xfer_a = (uint8_t*)heap_caps_malloc(kBufSize, MALLOC_CAP_SPIRAM);
    s_xfer_b = (uint8_t*)heap_caps_malloc(kBufSize, MALLOC_CAP_SPIRAM);
    s_frame_buf = (uint8_t*)heap_caps_malloc(kBufSize, MALLOC_CAP_SPIRAM);
    s_jpeg_buf = (uint8_t*)heap_caps_malloc(kBufSize, MALLOC_CAP_SPIRAM);
    s_out_rgb = (uint8_t*)heap_caps_malloc((size_t)kOutW * kOutH * 2, MALLOC_CAP_SPIRAM);
    // s_rgb_buf 由 ensure_rgb_buf() 在首次解码时按实际档位分配，不在此预占 1.8MB
    s_frame_sem = xSemaphoreCreateBinary();
    if (s_xfer_a == nullptr || s_xfer_b == nullptr || s_frame_buf == nullptr ||
        s_jpeg_buf == nullptr || s_out_rgb == nullptr || s_frame_sem == nullptr) {
        err_msg = "内存不足：无法分配摄像头缓冲";
        return false;
    }

    s_usb = new USB_STREAM();
    s_usb->uvcConfiguration(kFrameW, kFrameH,
                            FRAME_INTERVAL_FPS_15, kBufSize,
                            s_xfer_a, s_xfer_b, kBufSize, s_frame_buf);
    s_usb->uvcCamRegisterCb(on_frame, nullptr);
    s_usb->registerState(on_state, nullptr);
    s_usb->start();
    s_host_started = true;  // 从此 OTG 被 host 占用，U 盘模式（TinyUSB device）不可用
    s_otg_touched = true;   // host 驱动已接管 OTG：本次开机 U 盘模式不可用（重启恢复）
    s_usb->connectWait(6000);  // 首次上电摄像头枚举较慢，给足 6 秒

    if (!s_cam_connected) {
        err_msg = "未检测到 USB 摄像头，请确认已插好";
        // 彻底清理半初始化状态：否则下次 init() 会重复 new USB_STREAM、重复 start()，
        // 且已分配的 PSRAM 缓冲会泄漏
        if (s_usb != nullptr) {
            s_usb->stop();
            delete s_usb;
            s_usb = nullptr;
        }
        heap_caps_free(s_xfer_a);   heap_caps_free(s_xfer_b);
        heap_caps_free(s_frame_buf); heap_caps_free(s_jpeg_buf);
        heap_caps_free(s_rgb_buf);   heap_caps_free(s_out_rgb);
        if (s_frame_sem != nullptr) {
            vSemaphoreDelete(s_frame_sem);
            s_frame_sem = nullptr;
        }
        s_xfer_a = s_xfer_b = s_frame_buf = s_jpeg_buf = nullptr;
        s_rgb_buf = s_out_rgb = nullptr;
        s_rgb_cap = 0;
        s_host_started = false;
        return false;
    }
    s_usb->uvcCamSuspend(nullptr);  // 待机时不收流，拍照时再 resume
    vTaskDelay(pdMS_TO_TICKS(120)); // suspend 异步生效；uvc_frame_size_reset 会检查流已停

    // 档位在这里不切：预览/拍照各自惰性切档——
    //   camera 页 start_preview() → 切预览档（≤640×480，保帧率）
    //   capture_to_file()        → 拍照前切 240×320 保存档（对话页识图场景不做预览，
    //                              不必先切预览档再切回来，白耗两次切档时间）
    // 初始档就是 uvcConfiguration 请求的 480×320，s_cur_w/h 与之保持一致。

    s_inited = true;
    return true;
}

bool Usb_camera::capture_to_file(const char* path, std::string& err_msg) {
    // RAII 忙标志：函数任意路径退出都会清 s_busy，release() 据此避让拍照中的资源
    struct BusyGuard {
        ~BusyGuard() { s_busy = false; }
    } busy_guard;
    if (s_busy) {
        err_msg = "正在拍照，请稍候";
        return false;
    }
    s_busy = true;
    if (usb_disk_active()) {
        err_msg = "U盘模式运行中，无法使用摄像头";
        return false;
    }
    if (!init(err_msg)) return false;
    if (!s_cam_connected) {
        err_msg = "USB 摄像头未连接";
        return false;
    }

    // 先尝试切 240×320 档（部分摄像头描述符里有）；没有该档时库会保持原档
    // （uvc_frame_size_reset 只接受列表中精确存在的尺寸），随后由软件把帧
    // 裁剪重编码成 240×320 竖版。切档期间会停流一小会儿，属正常现象。
    const uint16_t prev_w = s_cur_w, prev_h = s_cur_h;
    const bool switched = switch_frame(kPhotoMaxW, kPhotoMaxH) &&
                          (s_cur_w != prev_w || s_cur_h != prev_h);

    s_jpeg_len = 0;
    while (xSemaphoreTake(s_frame_sem, 0) == pdTRUE) {}  // 清掉上次残留的信号量

    const uint32_t seq0 = s_frame_seq;
    const uint32_t t0 = millis();
    s_usb->uvcCamResume(nullptr);    // 开始收流
    // 恢复收流/切档后的头几帧，传感器自动曝光/白平衡还没收敛，直接拍下来会
    // 明显泛白/偏色。init() 结束时流是 suspend 的，对话页 AI 拍照恰好是"刚
    // resume 就取第一帧"；而 240×320 档在这颗摄像头上不生效（switched=false），
    // 原来只在 switched 时丢帧 → 这一路完全没等 AE 稳定，正是照片泛白的原因。
    // 预览模式收流常开、AE 早已收敛，只有真正切过档才需要重新等稳定。
    const uint32_t settle = s_preview_active ? (switched ? 3 : 0) : 8;
    const uint32_t min_ms = s_preview_active ? 0 : 400;   // 冷启动另给至少 400ms
    bool got = false;
    while (millis() - t0 < 5000) {
        if (xSemaphoreTake(s_frame_sem, pdMS_TO_TICKS(100)) == pdTRUE &&
            (uint32_t)(s_frame_seq - seq0) > settle && millis() - t0 >= min_ms) {
            got = true;   // s_jpeg_buf 里就是收敛后的最新一帧
            break;
        }
    }
    if (!s_preview_active) {
        s_usb->uvcCamSuspend(nullptr);   // 无论成败都停流（停在拍照档，下次拍照免切换）
    } else if (switched) {
        // 预览模式：切回预览档恢复取景器（switch_frame 内部会先 suspend）
        switch_frame(kPreviewMaxW, kPreviewMaxH);
        s_usb->uvcCamResume(nullptr);
    }
    if (!got || s_jpeg_len == 0) {
        err_msg = "拍照超时：摄像头无响应";
        return false;
    }

    // 摄像头没有 240×320 档时，把 480×320 原始帧解码后中心裁剪成 240×320 竖版
    // 再编码：与预览取景视野一致、浏览满屏。已是目标尺寸或转换失败则回退直存
    // 原始帧（零损失），保证拍照不会失败。
    // 写 SD / 解码期间锁住 s_jpeg_buf：预览模式下收流未停，不锁会被 on_frame 覆盖。
    s_frame_locked = true;
    const size_t src_len = s_jpeg_len;
    int jw = 0, jh = 0;
    uint8_t* photo_buf = nullptr;
    size_t photo_len = 0;
    bool converted = false;
    if (!(jpeg_dimensions(s_jpeg_buf, src_len, jw, jh) &&
          jw == (int)kPhotoMaxW && jh == (int)kPhotoMaxH)) {
        converted = make_photo_jpeg(src_len, photo_buf, photo_len);
    }
    const uint8_t* data = converted ? photo_buf : s_jpeg_buf;
    const size_t len = converted ? photo_len : src_len;

    File f = SD_MMC.open(path, FILE_WRITE);
    if (!f) {
        if (photo_buf != nullptr) heap_caps_free(photo_buf);
        s_frame_locked = false;
        err_msg = "无法写入 SD 卡";
        return false;
    }
    const size_t written = f.write(data, len);
    f.close();
    if (photo_buf != nullptr) heap_caps_free(photo_buf);
    s_frame_locked = false;
    if (written != len) {
        err_msg = "SD 卡写入不完整";
        return false;
    }
    return true;
}

bool Usb_camera::start_preview(std::string& err_msg) {
    if (s_busy) {
        err_msg = "正在拍照，请稍候";
        return false;
    }
    if (!init(err_msg)) return false;
    if (!s_cam_connected) {
        err_msg = "USB 摄像头未连接，请确认已插好";
        return false;
    }
    s_preview_active = true;
    // 拍过照后档位可能还停在最高档（或上次异常退出），确保回到预览档再收流
    switch_frame(kPreviewMaxW, kPreviewMaxH);
    s_usb->uvcCamResume(nullptr);   // 连续收流（capture_to_file 在预览模式下不再停流）
    return true;
}

void Usb_camera::stop_preview() {
    s_preview_active = false;
    if (s_inited && s_usb != nullptr) {
        s_usb->uvcCamSuspend(nullptr);
    }
}

bool Usb_camera::decode_latest_to(uint16_t* dst, int dst_w, int dst_h) {
    if (!s_inited || !s_preview_active || s_busy || s_frame_locked) return false;
    if (s_frame_seq == s_preview_last_seq) return false;   // 没有新帧
    if (dst == nullptr || dst_w != (int)kOutW || dst_h != (int)kOutH) {
        s_preview_last_seq = s_frame_seq;   // 尺寸不符也推进序号，避免反复解码
        return false;
    }

    s_frame_locked = true;   // 解码期间 on_frame 丢新帧，防撕裂
    const bool ok = decode_to_out_rgb(s_jpeg_len);
    s_frame_locked = false;
    s_preview_last_seq = s_frame_seq;
    if (ok) {
        memcpy(dst, s_out_rgb, (size_t)kOutW * kOutH * sizeof(uint16_t));
    }
    return ok;
}

bool Usb_camera::release() {
    if (s_busy) return false;   // 拍照进行中，不能动 USB/缓冲
    if (!s_host_started) return true;  // 未启动，视为已释放

    if (s_usb != nullptr) {
        s_usb->stop();  // 删除 USB 内部任务、释放驱动资源
        delete s_usb;
        s_usb = nullptr;
    }
    heap_caps_free(s_xfer_a);
    heap_caps_free(s_xfer_b);
    heap_caps_free(s_frame_buf);
    heap_caps_free(s_jpeg_buf);
    heap_caps_free(s_rgb_buf);
    heap_caps_free(s_out_rgb);
    if (s_frame_sem != nullptr) {
        vSemaphoreDelete(s_frame_sem);
        s_frame_sem = nullptr;
    }
    s_xfer_a = s_xfer_b = s_frame_buf = s_jpeg_buf = nullptr;
    s_rgb_buf = s_out_rgb = nullptr;
    s_rgb_cap = 0;
    s_inited = false;
    s_host_started = false;  // OTG 归还：U 盘模式（TinyUSB device）恢复可用
    s_cam_connected = false;
    s_preview_active = false;  // 预览状态一并复位
    s_frame_locked = false;
    s_frame_seq = 0;
    s_preview_last_seq = 0;
    s_cur_w = kFrameW;
    s_cur_h = kFrameH;
    return true;
}
