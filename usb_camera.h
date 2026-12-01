#pragma once

#include <Arduino.h>
#include <string>

// USB 摄像头（UVC）拍照模块。
// 依赖 ESP32_USB_Stream 库（espressif 官方 Arduino 库，封装 esp-iot-solution 的
// usb_stream 组件，与 esp-iot-solution usb_camera_mic_spk 示例同一驱动）。
//
// 用法：MCP "拍照看看有什么" 时调 capture_to_file 拍一帧 JPEG 存进 SD 卡，
// 之后走 VisionDescribeImage 上传识图。USB host 任务与摄像头常驻（非拍照时
// 流保持 suspend 不收帧），首次调用 init 需要几秒枚举摄像头。
class Usb_camera {
public:
    static Usb_camera& GetInstance();

    Usb_camera(const Usb_camera&) = delete;
    Usb_camera& operator=(const Usb_camera&) = delete;

    // 拍一帧并保存到 path（SD_MMC 路径，如 "/capture.jpg"，每次覆盖）。
    // 直接写入摄像头原始 MJPEG 帧：零重压缩、零解码耗时（~100ms 级完成）。
    // 照片为横版原图（宽高随摄像头协商档位），浏览端需用 LVGL COVER 居中裁剪显示。
    // 失败时 err_msg 给出可读原因（摄像头未接 / 超时 / SD 写失败等）。
    // 注意：SD_MMC 与音乐解码任务互斥，播歌期间不能调用（调用方守卫）。
    bool capture_to_file(const char* path, std::string& err_msg);

    // ---- 实时预览（取景器）----
    // start_preview：枚举摄像头（首次约 5 秒，阻塞，须在独立任务里调）并开始连续收流。
    // stop_preview：停流（suspend），摄像头与缓冲保持，可随时重新 start。
    bool start_preview(std::string& err_msg);
    void stop_preview();

    // 把最新一帧解码成 dst_w×dst_h 的 RGB565（目前仅支持 240×320，与内部缩放缓冲同尺寸）。
    // 仅供预览任务循环调用：没有新帧 / 正在拍照 / 解码中 均立即返回 false。
    // 解码期间新到的帧会被丢弃（防撕裂），返回 false 不代表出错。
    bool decode_latest_to(uint16_t* dst, int dst_w, int dst_h);

    // USB host 是否已启动（与 U 盘 MSC 设备模式互斥：S3 只有一个 OTG 外设）
    static bool host_started();

    // 本次开机 OTG 是否曾被 usb_host 驱动初始化过（包括 init 失败、release 归还）。
    // S3 上 OTG 初始化后无法在运行中还给 TinyUSB device（esp32-hal-tinyusb.c：
    // shall never be deinited），因此置位后 U 盘模式必须重启后才能进入。
    static bool otg_touched();

    // 释放摄像头全部资源（USB host 任务、缓冲、控件）：离开功能页时调用。
    // 拍照进行中则不释放（返回 false）；释放后 host_started 变 false，
    // 下次拍照重新枚举（约需 5 秒）。注意：OTG 并不会真正归还——
    // otg_touched() 仍为 true，U 盘模式本次开机不可用（需重启）。
    bool release();

private:
    Usb_camera() = default;
    bool init(std::string& err_msg);  // 懒初始化（只执行一次）
};
