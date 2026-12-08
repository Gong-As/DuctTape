# DuctTape

一个基于 **ESP32-C3** 的智能小车项目。手机连接小车发出的 Wi-Fi 热点后，通过浏览器里的网页控制台即可遥控小车、切换三档速度、播放旋律、切换 OLED 表情，以及自动走正方形。

> 说明：网页控制台通过 ESP32 的 SoftAP + WebServer 实现（连接热点后在浏览器访问 `http://192.168.4.1`），并非传统 BLE 蓝牙协议。

## 功能

- **运动控制**：前进、后退、左转、右转、停止（按住前进/后退/转向，松开停止）
- **三档调速**：慢速 `80`、中速 `150`、高速 `255`（PWM 占空比）
- **声音播放**：蜂鸣器播放《超级马里奥》和 TAKEDISKRUSH 旋律
- **自动特技**：一键自动走正方形（前进 1 秒 → 右转 2 秒，循环四次）
- **OLED 表情**：SSD1306 128×64 显示正常、开心、委屈、左看、右看，带自动眨眼动画
- **图片显示**：OLED 上显示内置的「豪」字位图
- **网页控制台**：手机/电脑浏览器直接操作，无需安装 App

## 硬件与引脚

| 功能 | GPIO |
| --- | --- |
| OLED SDA | 4 |
| OLED SCL | 5 |
| 电机待机 STBY | 10 |
| 电机 A：IN1 / IN2 / PWM | 0 / 1 / 2 |
| 电机 B：IN1 / IN2 / PWM | 3 / 6 / 7 |
| 蜂鸣器 | 20 |

- 开发板：`esp32-c3-devkitm-1`
- 显示屏：SSD1306 128×64 I²C（地址 `0x3C`）
- 电机驱动：双 H 桥（带 STBY 引脚，例如 TB6612FNG）

## 编译与烧录

项目使用 [PlatformIO](https://platformio.org/)：

```bash
# 在 VS Code 中安装 PlatformIO IDE 插件后打开本目录
pio run -e esp32-c3-devkitm-1          # 编译
pio run -e esp32-c3-devkitm-1 -t upload # 烧录
pio device monitor                      # 打开串口监视器，波特率 115200
```

依赖库（`platformio.ini` 中已声明）：

- `adafruit/Adafruit SSD1306@^2.5.7`
- `adafruit/Adafruit GFX Library@^1.11.9`

> 默认烧录端口为 `COM3`，可按实际情况修改 `platformio.ini` 中的 `upload_port`。

## 使用方法

1. 上电后，ESP32-C3 会创建名为 `DuctTape` 的 Wi-Fi 热点，密码为 `12345678`。
2. 手机或电脑连接该热点。
3. 浏览器打开 `http://192.168.4.1`（若被占用，请以串口监视器打印的 IP 为准）。
4. 在网页上点击方向键控制小车，或使用音乐、特技、速度、表情等按钮。

网页指令通过 `GET /cmd?action=<指令>` 发送：

| 指令 | 作用 |
| --- | --- |
| `F` / `B` / `L` / `R` / `S` | 前进 / 后退 / 左转 / 右转 / 停止 |
| `S1` / `S2` / `S3` | 慢速 / 中速 / 高速 |
| `M1` / `M2` | 播放超级马里奥 / TAKEDISKRUSH |
| `T1` | 自动走正方形 |
| `E0` ~ `E4` | 正常 / 开心 / 委屈 / 左看 / 右看 |
| `H` | 显示「豪」字图片 |

## 项目结构

```
├── platformio.ini     # PlatformIO 配置与依赖
├── src/
│   ├── main.cpp       # 主程序：电机、OLED、蜂鸣器、WebServer
│   └── pic.h          # OLED 位图数据
├── include/           # 头文件目录
├── lib/               # 本地库目录
└── test/              # 测试目录
```

## 许可证

MIT License，详见 [LICENSE](LICENSE)。
