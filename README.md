# 七月的岛赛博版 CyberIsland

把一座被海水环绕的小岛放在桌面，透过 45° 分光棱镜看起来像浮在半空；岛上有椰子树、挂绳上的猫头鹰和一只狐狸。手机浏览器即可分别投喂草莓 / 鸡腿 / 肉排、请它们喝咖啡、叫它们钓鱼 30 秒、切换天气，白天黑夜随现实时间变化。ESP32-S3 + ST7789 彩屏 + 30 mm 分光棱镜，全程免焊接、杜邦线直插。

**[打开浏览器烧录](https://calvertpom.github.io/cyber-island/) · [下载稳定固件](https://github.com/CalvertPom/cyber-island/releases/latest) · [详细烧录说明](FLASHING.md) · [从买到玩（图文指引）](docs/从买到玩.html)**

![七月的岛赛博版游戏界面：棱镜屏幕画面与手机网页控制台](docs/images/ui-overview.png)

当前稳定版 **V1**，已在 ESP32-S3 N16R8 + 1.54 英寸 ST7789 240×240 上实机验证，帧缓冲整屏推送、固定 25 FPS，画面稳定不闪烁。

## 可以做什么

- **小岛与海**：四周滚动波纹的海，中央沙滩与青草丘；岛右侧一棵**椰子树**，树冠垂下两根挂绳，末端横木就是猫头鹰的落脚处，随风轻摆（大风/雷雨摆幅更大）。
- **分别投喂**：`狐狸·草莓` / `狐狸·鸡腿` / `狐狸·肉排` 与 `猫头鹰·草莓` / `猫头鹰·鸡腿` / `猫头鹰·肉排` 六个按钮，也可直接点网页 SVG 里的动物（默认肉排）；草莓红果绿叶白籽、鸡腿肉球骨柄、肉排带骨，从空中落到对应动物身边。
- **狐狸跳海草舞**：吃到食物后站起来，后腿直立、左右摇摆、前爪交替上下、大尾巴甩动、头顶飘音符，约 3.6 秒。
- **猫头鹰眨眼飞一圈**：吃到食物后先连眨两下眼（约 0.6 秒），再沿椭圆轨迹绕岛飞一圈（约 3.4 秒，扇翅、地面留影），最后落回挂绳横木。
- **请喝咖啡**：`请狐狸喝咖啡` / `请猫头鹰喝咖啡`，白瓷杯热咖啡落下并冒热气约 4.6 秒，期间站定惬意喝咖啡（猫头鹰慢眨眼），幸福度 +14。
- **钓鱼状态 30 秒**：`狐狸钓鱼` / `猫头鹰钓鱼` / `一起钓鱼`。狐狸走到左岸边坐下持竿，猫头鹰在挂绳横木上持竿，鱼线垂入海面、红白浮标上下浮动并偶尔溅水花；屏幕右上角显示 `FISH 剩余秒数`，网页状态栏同步倒计时，30 秒后自动恢复溜达。钓鱼期间仍可投喂。
- **天气手动直选**：晴 / 多云 / 小雨 / 雷雨（含闪电）/ 海雾 / 大风，点选即切换、当前项高亮，纯手动不会自动乱切，选择存入 NVS。BOOT 键长按也可按序切换。
- **昼夜随现实时间**：手机每 30 秒下发一次 Unix 时间（UTC+8）；6:00–8:00 日出、8:00–17:00 白天、17:00–19:30 黄昏、19:30–次日 6:00 夜晚，含太阳/月亮、星星、萤火虫与海面倒影。
- **手机网页互动**：全部页面资源嵌在固件里，无 App、无云服务；底部 HUD 显示时间、昼夜、天气与两位居民的饱食度。狐狸和猫头鹰不会死，长时间不喂只是饱食度下降。

> **说明**：本硬件未配扬声器，所有表演均为画面呈现。分光棱镜呈现的是佩珀尔幻象**悬浮虚像，不是真 3D 立体模型**，最佳观看角度固定；黑底之外的海天与岛屿在棱镜下会呈现为一块悬浮的微缩海岛舞台。

## 硬件与接线

预编译固件针对 **ESP32-S3 N16R8（16MB Flash / 8MB OPI PSRAM）** 和 **ST7789 SPI 240×240**。不是通用 ESP32 固件，不适用于 SSD1306 OLED 或 10P 排线屏。屏幕需为**已焊排针的 8 针模块**，板子需为**已焊排针**版本，靠母对母杜邦线直插，无需电烙铁。

| 屏幕标识 | ESP32-S3 引脚 |
| --- | --- |
| GND | GND |
| VCC | 3V3 |
| BL | 3V3 |
| SCL / SCK | GPIO12 |
| SDA / MOSI | GPIO11 |
| RST | GPIO8 |
| DC | GPIO9 |
| CS | GPIO10 |

**断电后接线。** BL 与 VCC 可以共用 3V3，GND 必须接 GND；这里的 SDA/SCL 是 **SPI 数据/时钟**，不是 I²C。本接线与 Pocket Reef / CyberSheep 实机验证一致，已烧过它们的板子无需重插线。另需 30×30 mm 5:5 半透半反分光棱镜与一根**能传数据的 Type-C 线**（普通充电版只有供电线芯，灯会亮但电脑认不到 COM 口）。

## 直接烧录

1. 断电按表接好 8 根线，用能传数据的 Type-C 线连接开发板标 **COM** 的接口与电脑。
2. 电脑 Chrome / Edge 打开 **[烧录页面](https://calvertpom.github.io/cyber-island/)**，选择串口并安装。首次安装可清空旧数据；更新现有小岛时不要勾选清空数据。
3. 烧录后等待启动，手机连接热点 **CyberIsland**（开放网络，无密码）。
4. 手机浏览器打开 **http://192.168.4.1/**，首次打开会同步手机现实时间；之后在网页里投喂、请喝咖啡、钓鱼或切换天气。

浏览器烧录需要电脑 Web Serial 支持；iPhone Safari 可用于互动，不用于 USB 烧录。也可下载 Release 中的一键包并按 [FLASHING.md](FLASHING.md) 用 Windows 双击 `一键烧录.bat` 烧录。

![手机网页控制台](docs/images/web-ui.png)

## 从源码编译

安装 Arduino CLI，使用下列已验证版本：

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.2.1
arduino-cli lib install "Adafruit GFX Library@1.13.0" "Adafruit ST7735 and ST7789 Library@1.12.0" "Adafruit BusIO@1.17.4"
python3 scripts/build.py
```

构建使用 `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi`。也可在 Arduino IDE 中打开 `island/island.ino`（主文件名必须与文件夹一致），选择 ESP32S3 Dev Module、16MB Flash、OPI PSRAM、USB CDC On Boot Disabled，上传速率设为 115200，然后编译上传。国内网络若 GitHub 拉取板卡包缓慢，可把索引换成 `https://arduino.me/packages/esp32.json` 镜像。

修改网页后必须重新编译并刷新手机网页才能加载新页面；更换 GPIO、屏幕驱动或尺寸时需自行适配 `config.h` 再重新编译。关键参数集中在 `config.h`：热点名、时区、动画时长、`OWL_PERCH_X/Y` 挂绳横木位置、`FOX_FISH_X` 狐狸钓点、`COCONUT_X/Y` 树冠位置。

## 测试与检查

```sh
python3 scripts/test.py
```

检查源码关键定义、8 针接线一致性、网页端点、文档与固件清单完整性。使用 `python3 scripts/flash.py --port COM3 --dry-run` 可只打印将要执行的烧录命令，不接触开发板。

## 常见问题

- **电脑找不到 COM 口：**优先确认 Type-C 线是「传数据版」而非「普通充电版」，并插板子标 `COM` 的接口；在设备管理器展开「端口 (COM 和 LPT)」，或用 `pnputil /enum-devices /connected` 生成插拔前后两份清单再 `fc` 对比，新增的 `USB 串行设备 (COMx)` / `USB-SERIAL CH340 (COMx)` 中的数字即端口号。
- **屏幕不亮或花屏：**先断电核对 8 根线与供电；若长杜邦线在 30 MHz 下花屏，把 `config.h` 的 `TFT_SPI_SPEED` 降到 `20000000` 或 `10000000` 后重烧。
- **有画面但手机搜不到热点：**断电 5 秒重插；仍不行时按住 BOOT 再上电，等待 2 秒后松开。
- **画面在棱镜下不够立体：**棱镜与屏幕约 45°，缓慢转动找虚像最亮最清晰的角度；环境光太强会冲淡虚像，建议在稍暗环境观看。四周贴黑胶布遮住屏幕发光边缘可增强悬浮感。
- **网页点了没反应：**手机必须连 `CyberIsland` 热点并打开 `http://192.168.4.1/`；更新固件后请下拉刷新网页，避免加载到旧缓存。
- **BOOT 键怎么用：**短按（<1.2 秒）两个都喂肉排；长按（≥1.2 秒）按序切换天气，不用手机也可操纵。

网页接口：`/a?act=feed&who=fox|owl|both&food=strawberry|drumstick|meat`、`/a?act=coffee_fox|coffee_owl|coffee_both`、`/a?act=fish_fox|fish_owl|fish_both`、`/a?act=weather&w=0..5`、`/t?e=<unix秒>`、`/s`。更多实现细节见 [技术说明](island/README.md)，从买件到开玩的新手向图文指引见 [从买到玩](docs/从买到玩.html)。现有固件不实现 OTA、账号系统或云同步。

## 开源许可

本项目原创部分采用 [MIT](LICENSE)。Adafruit 字体、Arduino-ESP32、ESP-IDF、ESP Web Tools 等依赖保留各自许可证，见 [第三方说明](THIRD_PARTY_NOTICES.md)。这是独立实现，不含其他创作者的原版源码或 UI 素材。
