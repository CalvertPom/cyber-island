#pragma once
#include <Arduino.h>

// ============================================================
// 引脚定义 —— 与已跑通的 Pocket Reef / CyberSheep 8 针接线完全一致
// 换固件无需重插杜邦线
// ============================================================
#define TFT_SCLK   12
#define TFT_MOSI   11
#define TFT_DC      9
#define TFT_RST     8
#define TFT_CS     10
#define TFT_BL     -1      // 背光接 3V3 常亮
#define PIN_BOOT    0      // BOOT 键：短按两个都喂 / 长按切换天气

#define TFT_W      240
#define TFT_H      240
#define TFT_ROTATION 0
#define TFT_SPI_SPEED 30000000
#define FRAME_MS   40      // 固定 25 FPS

// 中国标准时间（手机下发 Unix UTC 秒，加此时区偏移得到本地小时）
#define TZ_OFFSET_HOURS 8

// WiFi 热点
#define AP_SSID "CyberIsland"

// ============================================================
// 天气代码（网页直选，纯手动控制）
// ============================================================
#define W_SUN   0
#define W_CLOUD 1
#define W_RAIN  2
#define W_STORM 3
#define W_FOG   4
#define W_WIND  5
#define WEATHER_COUNT 6

// ============================================================
// 动画时长与食物参数
// ============================================================
#define MAX_MEAT       8
#define MEAT_FALL_MS   650L    // 食物从空中落到地面
#define OWL_BLINK_MS   600L    // 吃完先眨眼
#define OWL_FLY_MS     3400L   // 绕岛飞一圈
#define FOX_DANCE_MS   3600L   // 站起来跳海草舞
#define COFFEE_MS      4600L   // 喝咖啡惬意时长
#define FISH_MS        30000L  // 钓鱼状态时长（30 秒）

#define FOOD_MEAT       0      // 肉排（原版）
#define FOOD_STRAWBERRY 1      // 草莓
#define FOOD_DRUMSTICK  2      // 鸡腿
#define MAX_COFFEE      2

// ============================================================
// 小岛、椰子树与两位居民的位置
// ============================================================
#define ISLAND_CX   120
#define ISLAND_CY   170
#define FOX_MINX     58
#define FOX_MAXX    122
#define FOX_HOME_X   88
#define FOX_HOME_Y  166
#define FOX_FISH_X   62       // 狐狸坐岸边钓鱼
#define COCONUT_X   180       // 椰子树树冠
#define COCONUT_Y    86
#define OWL_PERCH_X 166       // 椰子树挂绳末端的横木
#define OWL_PERCH_Y 128

// 状态衰减（每秒）
#define HUNGER_DECAY 0.035f
#define HAPPY_DECAY  0.025f

#define STATE_MAGIC 0x494C5331   // "ILS1"

struct AnimalState {
  float hunger;
  float happiness;
};

struct State {
  uint32_t magic;
  int64_t  lastEpoch;
  int      weather;
  uint32_t feedCount;
  AnimalState fox;
  AnimalState owl;
};
