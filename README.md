# ESP32-S3 多功能智能交互终端（ESP-IDF + FreeRTOS + LVGL）

基于 **ESP32-S3（双核 240MHz + 16MB Flash + 8MB Octal PSRAM）**、**ESP-IDF v5.3.6** 与 **LVGL v8.3.10** 构建的多功能便携式智能交互终端固件。项目采用清晰的单向组件分层与双核非对称并发架构，完整打通显示渲染、多媒体播放、网络校时、天气查询、双通道 A/B 分区 OTA 升级及三级低功耗管理。

---

## 一、核心功能一览

- **表盘与时间管理**：SD3078 外置硬件 RTC（共享 I2C0）+ SNTP 自动校时 + 编译时间兜底 + 每小时定时同步 + 手动时间校准。
- **高帧率 MJPEG 视频播放**：基于 ESP32-S3 ROM `tjpgd` 解码 + PSRAM 乒乓双缓冲（零逐帧 `malloc`），支持 SOF 分辨率防越界校验、30fps 节拍调度与实时性能 HUD（`fps / decode / flush / handler`）。
- **相册浏览与电子书阅读**：支持 SD 卡 `.jpg` / `.png` 图片异步解码与自适应缩放；支持 `.txt` UTF-8 中文小说分页阅读，并通过文件路径 CRC32 哈希将阅读进度持久化至 NVS（绕过 NVS 15 字符键名限制）。
- **双通道 A/B 分区 OTA 与自动回滚**：
  - **OneNET 云端 OTA**：HMAC-SHA256 + Base64 URL 编码鉴权、CDN 302 跟随、惰性分区擦除、ROM 流式 MD5 与字节数双重校验；
  - **本地 SD 卡 OTA**：异步扫描 `/sdcard/firmware/*.bin` 流式写入备用分区；
  - **两步式安全切换**：写入与分区切换解耦，基于 `ota_0(6MB)` + `ota_1(6MB)` 与 Bootloader Rollback 机制防变砖。
- **网络与天气**：Wi-Fi STA 连接与 NVS 自动记忆、HTTPS 心知天气查询与 `cJSON` 解析。
- **内置小游戏**：2048、贪吃蛇、4×4 记忆翻牌（剥离页面左滑返回手势冲突，提供显式退出按钮）。
- **三级低功耗管理**：无操作 15s 降背光 → 30s 灭屏 → 60s 进入 Light Sleep；长按 `KEY_OK` 3s 松手进入 Deep Sleep，支持 RTC 域 EXT0 按键唤醒及业务睡眠锁保护（视频/相册/网络/本地及云端 OTA 期间禁止休眠）。

---

## 二、系统架构与双核任务设计

```mermaid
flowchart TB
    subgraph Core1["Core 1（实时交互与唯一 LVGL 渲染核）"]
        UI["ui_task (Prio 6, 7KB)<br/>唯一 LVGL API 调用者<br/>watch_cb 200ms / clock 20ms / video 16ms"]
    end

    subgraph Core0["Core 0（阻塞 I/O、解码与网络核）"]
        Storage["storage (Prio 3, 4KB) — Queue 驱动 SD 扫描"]
        Net["net_task (Prio 4, 8KB) — Wi-Fi + SNTP"]
        Weather["weather (Prio 3, 6KB) — HTTPS + cJSON"]
        Photo["photo (Prio 3, 6KB) — tjpgd / lodepng"]
        Video["video (Prio 5, 8KB, 按需) — MJPEG 解码"]
        OTA["ota / onenet_chk / onenet_dl (按需) — 双通道 OTA"]
    end

    subgraph HW["硬件外设"]
        LCD["ST7789 240×284 (SPI2 80MHz + DMA)"]
        I2C["共享 I2C0 400kHz (递归互斥锁)<br/>CST816T 触摸 + SD3078 RTC"]
        SD["TF Card FATFS /sdcard (SPI3 20MHz + DMA)"]
        Key["物理按键 GPIO5/6/7 (KEY_OK EXT0 唤醒)"]
    end

    UI <-->|信号量 / 队列 / volatile / PSRAM Ping-Pong| Core0
    UI --> LCD
    UI & Net <--> I2C
    Core0 <--> SD
```

### 关键工程亮点
1. **片内 DMA 显存预分配与三级自适应降级**：`CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0` 将 LVGL 对象池、mbedTLS 与媒体缓冲路由至 8MB PSRAM，同时在 `app_main()` 堆碎片化前预分配 133KB（240×284×2）连续片内 DMA RAM 作为显存，彻底解决 PSRAM 走 80MHz SPI2 DMA 超时卡死问题，并提供自适应 N 行内部双缓冲降级保底（绝不退回 PSRAM）。
2. **单线程无锁 LVGL 模型**：仅 Core 1 的 `ui_task` 调用 LVGL API，消除全局 UI 互斥锁带来的卡顿与死锁风险。
3. **GUI Guider 悬垂指针治理**：针对页面自动销毁后 LVGL 堆地址复用导致的 `lv_obj_is_valid()` 假阳性问题，在 `ui_page.c` 中采用基于屏幕标题文本识别与父节点/类类型三重校验机制。
4. **共享 I2C0 递归互斥锁**：统一仲裁 Core 1 触摸轮询与 Core 0 / 定时器 RTC 访问，避免重初始化路径嵌套加锁自锁。

---

## 三、硬件引脚与 Flash 分区

### 外设引脚映射
| 外设模块 | 型号/参数 | 总线与引脚 |
|---|---|---|
| 显示屏 | ST7789（240×284, RGB565） | SPI2 80MHz + DMA：`CLK=12, MOSI=11, CS=13, DC=10, RST=14, BL=45(LEDC)` |
| 电容触摸 | CST816T（`0x15`） | I2C0 400kHz：`SCL=18, SDA=17, INT=16` |
| 实时时钟 | SD3078（`0x32`） | 共享 I2C0 400kHz：`SCL=18, SDA=17` |
| TF 卡 | FATFS（`/sdcard`） | SPI3 20MHz + DMA：`CLK=39, MOSI=40, MISO=41, CS=42` |
| 按键 | 3 路轻触（高有效，下拉） | `KEY_OK=7, KEY_UP=6, KEY_DOWN=5` |

### Flash 分区表（`partitions.csv`，16MB Flash）
| 分区名 | 类型 | 大小 | 用途 |
|---|---|---|---|
| `nvs` | data/nvs | 16 KB | 背光亮度、Wi-Fi 信息、小说阅读进度 |
| `otadata` | data/ota | 8 KB | A/B 启动分区与回滚状态 |
| `phy_init` | data/phy | 4 KB | RF 校准参数 |
| `ota_0` | app/ota_0 | 6 MB | A 槽位应用固件 |
| `ota_1` | app/ota_1 | 6 MB | B 槽位应用固件 |

---

## 四、目录结构

```text
.
├── main/                 # 启动入口 (main.c) 与业务初始化编排 (app_ui.c)
├── ui/                   # 按单功能拆分的 18 个 UI 业务与 LVGL 移植模块
├── components/
│   ├── bsp/              # ST7789、CST816T、SD3078、SD卡、I2C递归锁、Wi-Fi、NVS进度
│   ├── onenet/           # OneNET fuse-OTA HTTP 客户端与 HMAC-SHA256 Token 鉴权
│   ├── jpeg/             # 基于 ESP32-S3 ROM tjpgd 的 RGB565 解码封装
│   ├── game/             # 2048、贪吃蛇、记忆翻牌小游戏组件
│   ├── GUI/              # GUI Guider 导出的界面与字体资源
│   └── lvgl/             # LVGL v8.3.10 核心源码
├── partitions.csv        # 16MB A/B OTA 分区表
├── sdkconfig             # ESP32-S3 Octal PSRAM / Rollback / LVGL 配置
└── CMakeLists.txt
```

---

## 五、编译与配置说明

1. **开发环境**：ESP-IDF v5.3.x（目标芯片 `esp32s3`）。
2. **填入个人密钥**（上传前已做脱敏处理）：
   - OneNET OTA：修改 `components/onenet/onenet_ota.h` 中的 `ONENET_PRODUCT_ID`、`ONENET_DEVICE_NAME`、`ONENET_ACCESS_KEY`；
   - 心知天气：修改 `ui/ui_weather.c` 中的 `WEATHER_KEY` 与 `WEATHER_CITY`。
3. **编译烧录**：
   ```bash
   idf.py set-target esp32s3
   idf.py build
   idf.py -p COMx flash monitor
   ```
4. **SD 卡资源目录约定**：`/sdcard/videos/*.mjpeg`、`/sdcard/images/*.jpg|.png`、`/sdcard/novels/*.txt`、`/sdcard/firmware/*.bin`。
