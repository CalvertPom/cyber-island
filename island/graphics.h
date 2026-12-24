#pragma once
#include <Adafruit_GFX.h>
#include "config.h"

extern FrameCanvas g;

#define C565(r, g_, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g_) & 0xFC) << 3) | (((b) & 0xF8) >> 3)))

// ---------- 颜色工具 ----------
inline uint16_t blend(uint16_t a, uint16_t b, float t) {
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  int r1 = (a >> 11) & 31, g1 = (a >> 5) & 63, b1 = a & 31;
  int r2 = (b >> 11) & 31, g2 = (b >> 5) & 63, b2 = b & 31;
  int r  = (int)(r1 + (r2 - r1) * t);
  int gg = (int)(g1 + (g2 - g1) * t);
  int bb = (int)(b1 + (b2 - b1) * t);
  return (uint16_t)((r << 11) | (gg << 5) | bb);
}
inline uint16_t shade(uint16_t c, float light) {
  return blend(0x0821, c, constrain(light, 0.0f, 1.0f)); // 深夜保留极暗蓝底
}

// 昼夜亮度：0 深夜，1 白天；6-8 点日出、17-19.5 点日落
inline float dayLight(float hour) {
  if (hour < 6.0f) return 0.0f;
  if (hour < 8.0f) return (hour - 6.0f) / 2.0f;
  if (hour < 17.0f) return 1.0f;
  if (hour < 19.5f) return 1.0f - (hour - 17.0f) / 2.5f;
  return 0.0f;
}
inline float duskGlow(float hour) {
  if (hour >= 16.5f && hour <= 19.5f) return sin((hour - 16.5f) / 3.0f * PI);
  if (hour >= 5.5f && hour <= 8.0f)   return sin((hour - 5.5f) / 2.5f * PI) * 0.7f;
  return 0.0f;
}

// ---------- 星空与天体 ----------
inline void drawStars(float light, uint32_t ms) {
  if (light > 0.55f) return;
  float vis = constrain((0.55f - light) / 0.45f, 0.0f, 1.0f);
  static const uint8_t sx[26] = {12,28,44,58,74,92,108,126,140,156,172,188,204,222,
                                  20,50,82,116,148,180,212,34,98,164,198,230};
  static const uint8_t sy[26] = {14,38,22,56,16,44,28,62,18,50,26,40,12,54,
                                  76,68,84,72,92,80,66,100,88,104,96,74};
  for (int i = 0; i < 26; i++) {
    float tw = 0.55f + 0.45f * sin(ms / 420.0f + i * 1.7f);
    uint16_t c = blend(0x0000, C565(235, 242, 255), vis * tw);
    int r = (i % 5 == 0) ? 1 : 0;
    if (r) g.fillCircle(sx[i], sy[i], 1, c);
    else   g.drawPixel(sx[i], sy[i], c);
  }
}

inline void drawSunMoon(float hour, float light, float dusk, uint32_t ms) {
  if (light > 0.02f) {
    // 太阳：6 点从东边升起，18 点从西边落下
    float p = constrain((hour - 6.0f) / 12.0f, 0.0f, 1.0f);
    int x = (int)(18 + p * 204);
    int y = (int)(106 - sin(p * PI) * 78);
    uint16_t core = blend(C565(255, 226, 120), C565(255, 245, 190), light);
    uint16_t halo = blend(0x0000, C565(255, 180, 80), 0.18f + dusk * 0.22f);
    g.fillCircle(x, y, 18, halo);
    g.fillCircle(x, y, 11, halo);
    g.fillCircle(x, y, 7, core);
  } else {
    // 月亮：18 点升起、次日 6 点落下
    float p = (hour >= 18.0f) ? (hour - 18.0f) / 12.0f : (hour + 6.0f) / 12.0f;
    p = constrain(p, 0.0f, 1.0f);
    int x = (int)(18 + p * 204);
    int y = (int)(100 - sin(p * PI) * 68);
    uint16_t halo = blend(0x0000, C565(150, 190, 255), 0.16f);
    g.fillCircle(x, y, 14, halo);
    g.fillCircle(x, y, 8, C565(235, 240, 220));
    g.fillCircle(x + 3, y - 2, 7, blend(0x061024, C565(235, 240, 220), 0.12f)); // 月牙缺口
  }
  (void)ms;
}

// 椰子树挂绳的轻微摆动（大风/雷雨时更明显）
inline float ropeSway(int weather, uint32_t ms) {
  float amp = (weather == W_WIND || weather == W_STORM) ? 3.2f : 1.0f;
  return sin(ms / (weather == W_WIND ? 300.0f : 620.0f)) * amp;
}

// ---------- 云 ----------
inline void drawCloud(int x, int y, uint16_t c, float scale) {
  int r = (int)(11 * scale);
  g.fillEllipse(x, y, (int)(34 * scale), (int)(11 * scale), c);
  g.fillCircle(x - r, y + 2, (int)(8 * scale), c);
  g.fillCircle(x - 2, y - 4, (int)(12 * scale), c);
  g.fillCircle(x + r, y + 1, (int)(9 * scale), c);
}

// ============================================================
// 椰子树 + 挂绳秋千（猫头鹰站在绳末端横木上）
// ============================================================
inline void drawCoconutTree(int weather, float light, uint32_t ms) {
  float vis = 0.30f + 0.70f * light;
  uint16_t trunk  = shade(C565(138, 94, 58), vis);
  uint16_t trunkD = shade(C565(98, 64, 40), vis);
  uint16_t trunkH = shade(C565(176, 128, 82), vis);
  uint16_t leaf   = shade(C565(60, 148, 76), vis);
  uint16_t leafH  = shade(C565(104, 184, 92), vis);
  uint16_t leafD  = shade(C565(38, 108, 58), vis);
  uint16_t nut    = shade(C565(118, 76, 42), vis);
  uint16_t nutH   = shade(C565(156, 110, 64), vis);
  uint16_t rope   = shade(C565(226, 200, 146), vis);
  uint16_t bar    = shade(C565(146, 102, 62), vis);

  // 弯曲树干：根部在岛右侧 (164,168)，向上弯到树冠 (180,88)
  for (int i = 0; i <= 16; i++) {
    float t = i / 16.0f;
    int tx = (int)(164 + 16 * t + sin(t * PI) * 7);
    int ty = (int)(168 - 80 * t);
    int r  = (int)(6 - 2.2f * t);
    g.fillCircle(tx, ty, r, (i % 2) ? trunk : trunkD);
    g.fillCircle(tx - 1, ty, max(1, r - 2), trunkH);
  }
  // 树干节纹
  for (int i = 1; i < 6; i++) {
    int t = i;
    int tx = (int)(164 + 16 * (t / 6.0f) + sin(t / 6.0f * PI) * 7);
    int ty = (int)(168 - 80 * (t / 6.0f));
    g.drawFastHLine(tx - 3, ty, 6, trunkD);
  }

  // 椰叶：6 片羽状叶向外舒展、末端自然下垂
  static const float ANG[6] = {-2.95f, -2.45f, -1.85f, -1.25f, -0.62f, -0.18f};
  float leafSway = sin(ms / 680.0f) * (weather == W_WIND ? 3.0f : 0.8f);
  for (int k = 0; k < 6; k++) {
    float a = ANG[k] + leafSway * 0.02f;
    float dx = cos(a), dy = sin(a);
    for (int s = 1; s <= 7; s++) {
      float t = s / 7.0f;
      int lx = (int)(COCONUT_X + dx * t * 38);
      int ly = (int)(COCONUT_Y + dy * t * 32 + t * t * 14);
      int rw = (int)(7 * (1.0f - t * 0.65f)) + 2;
      g.fillEllipse(lx, ly, rw, 3, (s % 2) ? leaf : leafH);
      if (s >= 4) g.drawPixel(lx, ly + 3, leafD);
    }
  }

  // 三颗椰子
  g.fillCircle(COCONUT_X - 5, COCONUT_Y + 7, 4, nut);
  g.fillCircle(COCONUT_X + 4, COCONUT_Y + 9, 4, nut);
  g.fillCircle(COCONUT_X + 10, COCONUT_Y + 4, 3, nut);
  g.drawPixel(COCONUT_X - 6, COCONUT_Y + 6, nutH);
  g.drawPixel(COCONUT_X + 3, COCONUT_Y + 8, nutH);

  // 横枝伸向挂绳
  g.drawLine(COCONUT_X - 2, COCONUT_Y + 2, OWL_PERCH_X - 8, COCONUT_Y + 4, trunkD);
  g.drawLine(COCONUT_X - 2, COCONUT_Y + 3, OWL_PERCH_X + 8, COCONUT_Y + 4, trunkH);

  // 两根垂绳 + 末端横木（猫头鹰站在横木上）
  float sw = ropeSway(weather, ms);
  int topY = COCONUT_Y + 4;
  int barY = OWL_PERCH_Y + 16;
  g.drawLine(OWL_PERCH_X - 8, topY, (int)(OWL_PERCH_X - 8 + sw), barY, rope);
  g.drawLine(OWL_PERCH_X + 8, topY, (int)(OWL_PERCH_X + 8 + sw), barY, rope);
  g.fillRoundRect((int)(OWL_PERCH_X - 12 + sw), barY, 24, 4, 2, bar);
  g.drawFastHLine((int)(OWL_PERCH_X - 10 + sw), barY, 20, trunkH);
}

// ============================================================
// 天空 + 海 + 小岛
// ============================================================
inline void drawWorld(float hour, int weather, uint32_t ms) {
  float light = dayLight(hour);
  float dusk  = duskGlow(hour);
  float vis   = 0.30f + 0.70f * light;     // 夜间保持可见度，棱镜下不糊成纯黑

  // ---- 天空：12 段竖向渐变 ----
  uint16_t skyTop = shade(C565(24, 78, 148), vis);
  uint16_t skyBot = shade(C565(74, 152, 206), vis);
  if (dusk > 0.01f) {
    skyTop = blend(skyTop, C565(92, 52, 112), dusk * 0.65f);
    skyBot = blend(skyBot, C565(235, 128, 78), dusk * 0.75f);
  }
  if (weather == W_STORM || weather == W_RAIN) {
    skyTop = blend(skyTop, C565(22, 30, 48), weather == W_STORM ? 0.72f : 0.48f);
    skyBot = blend(skyBot, C565(48, 64, 86), weather == W_STORM ? 0.68f : 0.42f);
  } else if (weather == W_CLOUD || weather == W_FOG) {
    skyTop = blend(skyTop, C565(88, 106, 128), 0.30f);
    skyBot = blend(skyBot, C565(126, 148, 168), 0.30f);
  }
  for (int i = 0; i < 12; i++) {
    uint16_t c = blend(skyTop, skyBot, i / 11.0f);
    g.fillRect(0, i * 11, TFT_W, 12, c);
  }

  drawStars(light, ms);
  if (weather != W_STORM && weather != W_FOG && weather != W_RAIN) drawSunMoon(hour, light, dusk, ms);

  // 云层
  if (weather == W_CLOUD || weather == W_RAIN || weather == W_STORM || weather == W_WIND) {
    uint16_t cc = shade(weather == W_STORM ? C565(62, 70, 86) : C565(225, 232, 240),
                        0.35f + 0.65f * light);
    int drift = (int)((ms / (weather == W_WIND ? 35 : 110)) % 320);
    drawCloud((drift + 20) % 320 - 40, 40, cc, weather == W_STORM ? 1.35f : 1.0f);
    drawCloud((drift + 175) % 320 - 40, 66, cc, 0.85f);
    if (weather == W_STORM) drawCloud((drift + 245) % 320 - 40, 28, cc, 1.15f);
  }

  // ---- 海面 y=132..240 ----
  uint16_t seaTop = shade(C565(20, 108, 170), vis);
  uint16_t seaBot = shade(C565(8, 58, 112), vis);
  if (dusk > 0.01f) {
    seaTop = blend(seaTop, C565(150, 88, 108), dusk * 0.55f);
    seaBot = blend(seaBot, C565(58, 42, 96), dusk * 0.45f);
  }
  if (weather == W_STORM) {
    seaTop = blend(seaTop, C565(28, 42, 60), 0.55f);
    seaBot = blend(seaBot, C565(12, 22, 38), 0.55f);
  }
  for (int y = 132; y < 240; y++) {
    g.drawFastHLine(0, y, TFT_W, blend(seaTop, seaBot, (y - 132) / 108.0f));
  }
  // 水平线高光
  g.drawFastHLine(0, 132, TFT_W, blend(seaTop, C565(200, 230, 245), 0.22f + 0.18f * light));

  // 波纹：大风/雷雨浪更高更密
  int waveStep = (weather == W_WIND || weather == W_STORM) ? 9 : 12;
  int waveLen  = (weather == W_WIND || weather == W_STORM) ? 22 : 16;
  uint16_t waveC = blend(seaTop, C565(190, 230, 245), 0.28f + 0.22f * light);
  uint16_t waveD = blend(seaBot, C565(140, 200, 230), 0.20f);
  int speed = (weather == W_WIND || weather == W_STORM) ? 55 : 22;
  for (int y = 140; y < 236; y += waveStep) {
    int amp = (weather == W_WIND || weather == W_STORM) ? 2 : 1;
    int offset = (int)((ms / speed) + y * 3) % 60;
    for (int x = -60 + offset; x < TFT_W; x += 60) {
      int yy = y + (int)(sin((x + ms / 90.0f) / 18.0f) * amp);
      g.drawFastHLine(x, yy, waveLen, ((y / waveStep) % 2) ? waveC : waveD);
    }
  }
  // 日月倒影
  float p = (light > 0.02f) ? constrain((hour - 6.0f) / 12.0f, 0.0f, 1.0f)
                            : ((hour >= 18.0f) ? (hour - 18.0f) / 12.0f : (hour + 6.0f) / 12.0f);
  int reflX = (int)(18 + constrain(p, 0.0f, 1.0f) * 204);
  uint16_t reflC = blend(seaTop, light > 0.02f ? C565(255, 228, 140) : C565(200, 220, 255), 0.35f);
  for (int y = 136; y < 190; y += 7) {
    int w = 14 - (y - 136) / 5;
    int jx = (int)(sin(ms / 260.0f + y) * 4);
    g.drawFastHLine(reflX - w + jx, y, w * 2, reflC);
  }

  // ---- 小岛：沙滩 + 青草丘 ----
  uint16_t sand   = shade(C565(232, 202, 138), vis);
  uint16_t grass  = shade(C565(78, 170, 92), vis);
  uint16_t grassD = shade(C565(46, 122, 68), vis);
  uint16_t shadow = shade(C565(20, 64, 58), vis);

  // 水下浅滩光圈
  g.fillEllipse(ISLAND_CX, ISLAND_CY + 14, 96, 30, blend(seaTop, C565(150, 220, 210), 0.20f));
  // 沙滩（底部略压在水面上）
  g.fillEllipse(ISLAND_CX, ISLAND_CY + 6, 86, 28, sand);
  g.fillEllipse(ISLAND_CX, ISLAND_CY + 2, 82, 24, blend(sand, C565(255, 236, 180), 0.25f));
  // 草丘
  g.fillEllipse(ISLAND_CX, ISLAND_CY - 4, 70, 21, grassD);
  g.fillEllipse(ISLAND_CX, ISLAND_CY - 8, 66, 19, grass);
  g.fillEllipse(ISLAND_CX - 18, ISLAND_CY - 14, 34, 12, blend(grass, C565(130, 210, 120), 0.22f));

  // 小岛左侧礁石与草丛
  uint16_t rock = shade(C565(124, 130, 140), vis);
  g.fillEllipse(52, 174, 11, 7, rock);
  g.fillEllipse(62, 178, 8, 5, blend(rock, C565(180, 186, 196), 0.3f));
  for (int i = 0; i < 5; i++) {
    int gx = 46 + i * 7;
    g.drawLine(gx, 166, gx + (i % 2 ? 2 : -2), 158 - (i % 3) * 2, grassD);
  }

  // 椰子树与挂绳（猫头鹰站在绳末端横木上）
  drawCoconutTree(weather, light, ms);

  // 夜间萤火虫
  if (light < 0.35f) {
    for (int i = 0; i < 7; i++) {
      int fx = 55 + (i * 23 + (int)(sin(ms / 900.0f + i) * 10)) % 130;
      int fy = 128 + (i * 11 + (int)(cos(ms / 700.0f + i * 1.3f) * 8)) % 40;
      float tw = 0.5f + 0.5f * sin(ms / 280.0f + i * 2.1f);
      g.drawPixel(fx, fy, blend(0x0000, C565(255, 240, 120), tw * (1.0f - light)));
    }
  }
  (void)shadow;
}

// ============================================================
// 食物：肉排 / 草莓 / 鸡腿（空中落下 / 落地）
// ============================================================
inline void drawFood(int x, int y, bool landed, int food, float light, uint32_t ms) {
  if (!landed) {
    g.fillEllipse(x, y + 26, 9, 3, shade(C565(60, 56, 48), light));
  }
  if (food == FOOD_STRAWBERRY) {
    uint16_t red  = shade(C565(232, 62, 82), light);
    uint16_t redH = shade(C565(252, 118, 128), light);
    uint16_t leaf = shade(C565(66, 168, 74), light);
    uint16_t seed = shade(C565(255, 240, 190), light);
    g.fillTriangle(x - 7, y - 3, x + 7, y - 3, x, y + 9, red);
    g.fillEllipse(x, y + 1, 7, 7, red);
    g.fillCircle(x - 3, y - 1, 2, redH);
    g.fillEllipse(x, y - 5, 7, 3, leaf);
    g.drawLine(x, y - 6, x, y - 10, leaf);
    g.drawPixel(x - 3, y + 1, seed);
    g.drawPixel(x + 3, y + 2, seed);
    g.drawPixel(x, y + 5, seed);
  } else if (food == FOOD_DRUMSTICK) {
    uint16_t meatC = shade(C565(186, 106, 50), light);
    uint16_t meatH = shade(C565(226, 152, 82), light);
    uint16_t boneC = shade(C565(248, 240, 220), light);
    g.fillEllipse(x + 4, y - 1, 10, 8, meatC);
    g.fillEllipse(x + 3, y - 3, 7, 4, meatH);
    g.fillRect(x - 10, y + 2, 12, 4, boneC);
    g.fillCircle(x - 11, y + 1, 3, boneC);
    g.fillCircle(x - 11, y + 6, 3, boneC);
  } else {
    uint16_t meatC = shade(C565(196, 72, 68), light);
    uint16_t meatH = shade(C565(235, 122, 106), light);
    uint16_t boneC = shade(C565(246, 238, 218), light);
    g.fillCircle(x - 10, y + 3, 3, boneC);
    g.fillCircle(x - 10, y - 3, 3, boneC);
    g.fillRect(x - 11, y - 2, 7, 5, boneC);
    g.fillEllipse(x + 2, y, 11, 8, meatC);
    g.fillEllipse(x + 1, y - 2, 7, 4, meatH);
    g.drawPixel(x + 5, y - 1, boneC);
  }
  (void)ms;
}

// ============================================================
// 咖啡杯：白杯 + 棕咖啡 + 袅袅热气
// ============================================================
inline void drawCoffee(int x, int y, float light, uint32_t ms) {
  float vis = 0.32f + 0.68f * light;
  uint16_t cup  = shade(C565(246, 242, 232), vis);
  uint16_t cupD = shade(C565(198, 198, 196), vis);
  uint16_t brew = shade(C565(108, 62, 36), vis);
  uint16_t steam= blend(0x0000, C565(240, 244, 248), 0.35f + 0.35f * light);
  g.fillEllipse(x, y + 8, 8, 3, shade(C565(48, 86, 60), vis));
  g.fillRect(x - 6, y - 5, 12, 12, cup);
  g.fillRect(x - 6, y + 4, 12, 3, cupD);
  g.fillEllipse(x, y - 5, 6, 2, brew);
  g.drawLine(x + 6, y - 2, x + 9, y - 2, cup);
  g.drawLine(x + 9, y - 2, x + 9, y + 3, cup);
  g.drawLine(x + 9, y + 3, x + 6, y + 3, cup);
  for (int k = 0; k < 2; k++) {
    int sy = y - 10 - (int)((ms / 12 + k * 10) % 14);
    int sx = x - 3 + k * 6 + (int)(sin(ms / 280.0f + k) * 2);
    g.drawPixel(sx, sy, steam);
    g.drawPixel(sx + 1, sy - 2, steam);
  }
}

// ============================================================
// 钓鱼：鱼竿 + 鱼线 + 浮标 + 偶尔水花
// who=0 狐狸坐左岸边朝左，who=1 猫头鹰站挂绳上朝右
// ============================================================
inline void drawFishingRod(int x, int y, int who, float light, uint32_t ms) {
  float vis = 0.32f + 0.68f * light;
  uint16_t rod  = shade(C565(158, 112, 66), vis);
  uint16_t line = shade(C565(230, 236, 240), vis);
  uint16_t bob  = shade(C565(232, 72, 68), vis);
  uint16_t bobW = shade(C565(250, 248, 240), vis);
  int tipX, tipY, bx, by;
  if (who == 0) {
    tipX = x - 34; tipY = y - 22;
    bx = x - 40;   by = 196;
  } else {
    tipX = x + 38; tipY = y - 16;
    bx = x + 46;   by = 186;
  }
  g.drawLine(x, y - 6, tipX, tipY, rod);
  g.drawLine(tipX, tipY, bx, by - 3, line);
  int bobY = by + (int)(sin(ms / 320.0f + who * 1.7f) * 2);
  g.fillCircle(bx, bobY, 3, bob);
  g.drawFastHLine(bx - 2, bobY, 4, bobW);
  // 浮标周围涟漪
  g.drawFastHLine(bx - 8, bobY + 4, 5, blend(0x0000, C565(180, 224, 240), 0.30f));
  g.drawFastHLine(bx + 4, bobY + 4, 5, blend(0x0000, C565(180, 224, 240), 0.30f));
  // 每 3.6 秒轻微提竿溅一点水花
  if ((ms + (uint32_t)(who * 1400)) % 3600 < 240) {
    uint16_t splash = blend(0x0000, C565(220, 242, 252), 0.55f);
    g.drawPixel(bx - 3, bobY - 5, splash);
    g.drawPixel(bx + 3, bobY - 7, splash);
    g.drawPixel(bx, bobY - 9, splash);
  }
}

// ============================================================
// 狐狸：平时溜达摇尾；吃到肉后站起来跳海草舞
// danceT < 0 平时，>=0 为跳舞已过秒数
// ============================================================
inline void drawFox(int cx, int cy, int dir, float danceT, float light, uint32_t ms,
                    bool fishing = false) {
  float vis = 0.32f + 0.68f * light;
  uint16_t fur   = shade(C565(232, 112, 42), vis);
  uint16_t furD  = shade(C565(186, 76, 26), vis);
  uint16_t furL  = shade(C565(250, 152, 76), vis);
  uint16_t white = shade(C565(255, 248, 232), vis);
  uint16_t dark  = shade(C565(38, 30, 32), vis);
  uint16_t nose  = shade(C565(20, 18, 22), vis);
  uint16_t eyeC  = C565(24, 20, 24);

  // 地面阴影（跳舞时缩小一点，表现离地弹跳）
  float bob = 0.0f, sway = 0.0f, wag = 0.0f;
  bool dancing = (danceT >= 0.0f);
  if (dancing) {
    bob  = fabs(sin(danceT * 2.0f * PI * 2.6f)) * 6.0f;
    sway = sin(danceT * 2.0f * PI * 1.3f) * 6.0f;
    wag  = sin(danceT * 2.0f * PI * 2.0f) * 14.0f;
    g.fillEllipse(cx, cy + 16, 15, 4, shade(C565(40, 90, 62), vis));
  } else {
    wag = sin(ms / 320.0f) * 5.0f;
    g.fillEllipse(cx, cy + 15, 24, 5, shade(C565(40, 90, 62), vis));
  }
  int y = cy - (int)bob;
  int x = cx + (int)sway;

  if (!dancing && fishing) {
    // ---- 钓鱼：坐岸边，前爪持竿，尾巴轻晃 ----
    int bx = x, by = y + 3;
    int tailWag = (int)(sin(ms / 420.0f) * 4);
    g.fillEllipse(cx, cy + 15, 22, 5, shade(C565(40, 90, 62), vis));
    g.fillEllipse(bx - dir * 18, by + 2 + tailWag / 2, 16, 8, furD);
    g.fillEllipse(bx - dir * 26, by - 3 + tailWag, 12, 6, fur);
    g.fillCircle(bx - dir * 34, by - 5 + tailWag, 5, white);
    // 坐姿后腿
    g.fillEllipse(bx - dir * 6, by + 8, 9, 6, furD);
    g.fillRect(bx - dir * 12, by + 8, 5, 7, dark);
    // 上身
    g.fillEllipse(bx, by - 4, 13, 17, furD);
    g.fillEllipse(bx, by - 5, 12, 16, fur);
    g.fillEllipse(bx + dir * 6, by - 1, 6, 10, white);
    // 前爪前伸握竿
    g.fillRect(bx + dir * 8 - (dir < 0 ? 6 : 0), by - 6, 6, 10, fur);
    g.fillCircle(bx + dir * 13, by + 2, 3, dark);
    // 头与耳
    int hx = bx + dir * 9, hy = by - 20;
    g.fillEllipse(hx, hy, 11, 9, fur);
    g.fillEllipse(hx + dir * 6, hy + 3, 6, 4, white);
    g.fillTriangle(hx - 7, hy - 5, hx - 3, hy - 17, hx + 1, hy - 6, fur);
    g.fillTriangle(hx + 1, hy - 6, hx + 5, hy - 17, hx + 9, hy - 5, fur);
    g.fillTriangle(hx - 5, hy - 9, hx - 3, hy - 17, hx - 1, hy - 9, dark);
    g.fillTriangle(hx + 3, hy - 9, hx + 5, hy - 17, hx + 7, hy - 9, dark);
    g.drawFastHLine(hx + dir * 1 - 2, hy - 1, 4, eyeC);   // 专注眯眼
    g.fillCircle(hx + dir * 11, hy + 2, 2, nose);
    return;
  }
  if (!dancing) {
    // ---- 平时：四足站立，朝 dir 方向 ----
    int bx = x;
    int by = y;
    // 大尾巴（位于后方）
    int tailBaseX = bx - dir * 20;
    g.fillEllipse(tailBaseX - dir * 8, by - 5 + (int)(wag * 0.4f), 17, 9, furD);
    g.fillEllipse(tailBaseX - dir * 14, by - 8 + (int)wag, 13, 7, fur);
    g.fillCircle(tailBaseX - dir * 23, by - 9 + (int)wag, 5, white);   // 白尾尖
    // 四条黑腿
    g.fillRect(bx - 16, by + 4, 5, 12, dark);
    g.fillRect(bx - 6,  by + 5, 5, 11, dark);
    g.fillRect(bx + 7,  by + 4, 5, 12, dark);
    g.fillRect(bx + 15, by + 5, 5, 11, dark);
    // 身体
    g.fillEllipse(bx, by - 2, 25, 12, furD);
    g.fillEllipse(bx, by - 4, 24, 11, fur);
    // 白胸
    g.fillEllipse(bx + dir * 12, by + 1, 7, 8, white);
    // 头（朝 dir）
    int hx = bx + dir * 23, hy = by - 10;
    g.fillEllipse(hx, hy, 12, 9, fur);
    g.fillEllipse(hx + dir * 7, hy + 3, 7, 5, white);  // 白脸颊
    // 尖耳朵 + 黑耳尖
    g.fillTriangle(hx - 7, hy - 5, hx - 2, hy - 18, hx + 2, hy - 6, fur);
    g.fillTriangle(hx + 2, hy - 6, hx + 6, hy - 18, hx + 10, hy - 5, fur);
    g.fillTriangle(hx - 5, hy - 9, hx - 2, hy - 18, hx, hy - 9, dark);
    g.fillTriangle(hx + 4, hy - 9, hx + 6, hy - 18, hx + 8, hy - 9, dark);
    // 眼鼻
    g.fillCircle(hx + dir * 3, hy - 1, 2, eyeC);
    g.drawPixel(hx + dir * 4, hy - 2, white);
    g.fillCircle(hx + dir * 12, hy + 3, 2, nose);
  } else {
    // ---- 海草舞：站起来、左右摇摆、前爪交替上下、尾巴大幅甩 ----
    int bx = x, by = y;
    // 后腿直立
    g.fillRect(bx - 9, by + 4, 6, 13, dark);
    g.fillRect(bx + 3, by + 4, 6, 13, dark);
    // 大尾巴在身后甩动
    int tx = bx - dir * 10;
    g.fillEllipse(tx - dir * 8, by - 2 + (int)(wag * 0.5f), 14, 9, furD);
    g.fillEllipse(tx - dir * 16, by - 6 + (int)wag, 13, 7, fur);
    g.fillCircle(tx - dir * 25, by - 8 + (int)wag, 5, white);
    // 竖起的身体
    g.fillEllipse(bx, by - 9, 14, 20, furD);
    g.fillEllipse(bx, by - 10, 13, 19, fur);
    // 白肚皮
    g.fillEllipse(bx + dir * 4, by - 7, 7, 13, white);
    // 前爪交替抬举（海草舞标志性动作）
    float paw = sin(danceT * 2.0f * PI * 2.6f) * 9.0f;
    int ly = by - 14 - (int)paw;
    int ry = by - 14 + (int)paw;
    g.fillRect(bx - 14, ly, 6, 13, fur);
    g.fillCircle(bx - 11, ly + 1, 3, dark);
    g.fillRect(bx + 8,  ry, 6, 13, fur);
    g.fillCircle(bx + 11, ry + 1, 3, dark);
    // 头
    int hx = bx + dir * 2, hy = by - 28;
    g.fillEllipse(hx, hy, 11, 9, fur);
    g.fillEllipse(hx + dir * 6, hy + 3, 6, 4, white);
    g.fillTriangle(hx - 7, hy - 5, hx - 3, hy - 17, hx + 1, hy - 6, fur);
    g.fillTriangle(hx + 1, hy - 6, hx + 5, hy - 17, hx + 9, hy - 5, fur);
    g.fillTriangle(hx - 5, hy - 9, hx - 3, hy - 17, hx - 1, hy - 9, dark);
    g.fillTriangle(hx + 3, hy - 9, hx + 5, hy - 17, hx + 7, hy - 9, dark);
    // 眯眼享受 + 张嘴笑
    g.drawFastHLine(hx + dir * 1 - 2, hy - 1, 4, eyeC);
    g.drawFastHLine(hx + dir * 6, hy + 4, 4, dark);
    g.fillCircle(hx + dir * 11, hy + 2, 2, nose);
    // 音符
    int ny = (int)(ms / 8) % 16;
    uint16_t noteC = shade(C565(255, 232, 130), vis);
    int nx = bx + 20;
    g.fillEllipse(nx, by - 38 - ny, 3, 2, noteC);
    g.drawLine(nx + 2, by - 38 - ny, nx + 2, by - 28 - ny, noteC);
    g.fillCircle(nx, by - 28 - ny, 2, noteC);
  }
}

// ============================================================
// 猫头鹰：平时站栖木眨眼；吃完眨眼后绕岛飞一圈
// flap: 飞行时 -1..1 翅膀扇动；blink: 正在眨眼
// ============================================================
inline void drawOwl(int cx, int cy, int dir, bool blink, float flap, bool flying, float light, uint32_t ms) {
  float vis = 0.32f + 0.68f * light;
  uint16_t body  = shade(C565(146, 102, 64), vis);
  uint16_t bodyD = shade(C565(104, 70, 44), vis);
  uint16_t belly = shade(C565(232, 208, 162), vis);
  uint16_t eyeW  = shade(C565(252, 246, 222), vis);
  uint16_t iris  = shade(C565(242, 186, 52), vis);
  uint16_t beak  = shade(C565(240, 164, 46), vis);
  uint16_t dark  = shade(C565(28, 22, 20), vis);

  if (!flying) {
    g.fillEllipse(cx, cy + 18, 12, 4, shade(C565(40, 90, 62), vis));
  } else {
    g.fillEllipse(cx, cy + 52, 10, 3, shade(C565(30, 76, 58), vis));
  }

  // 翅膀（飞行时大幅展开扇动）
  if (flying) {
    int wy = (int)(flap * 11);
    g.fillEllipse(cx - 15, cy - 2 + wy, 13, 6, bodyD);
    g.fillEllipse(cx + 15, cy - 2 + wy, 13, 6, bodyD);
    g.fillEllipse(cx - 21, cy - 2 + wy, 7, 4, body);
    g.fillEllipse(cx + 21, cy - 2 + wy, 7, 4, body);
  } else {
    g.fillEllipse(cx - 11, cy + 2, 6, 10, bodyD);
    g.fillEllipse(cx + 11, cy + 2, 6, 10, bodyD);
  }

  // 圆胖身体
  g.fillEllipse(cx, cy + 2, 15, 16, bodyD);
  g.fillEllipse(cx, cy,    14, 15, body);
  g.fillEllipse(cx, cy + 5, 9, 10, belly);
  // 耳羽
  g.fillTriangle(cx - 11, cy - 10, cx - 9, cy - 19, cx - 3, cy - 12, bodyD);
  g.fillTriangle(cx + 11, cy - 10, cx + 9, cy - 19, cx + 3, cy - 12, bodyD);
  // 大眼睛
  int ex1 = cx - 6, ex2 = cx + 6, ey = cy - 4;
  if (blink) {
    g.drawFastHLine(ex1 - 4, ey, 8, dark);
    g.drawFastHLine(ex2 - 4, ey, 8, dark);
  } else {
    g.fillCircle(ex1, ey, 5, eyeW);
    g.fillCircle(ex2, ey, 5, eyeW);
    g.fillCircle(ex1 + dir, ey, 3, iris);
    g.fillCircle(ex2 + dir, ey, 3, iris);
    g.fillCircle(ex1 + dir, ey, 2, dark);
    g.fillCircle(ex2 + dir, ey, 2, dark);
    g.drawPixel(ex1 + dir - 1, ey - 1, eyeW);
    g.drawPixel(ex2 + dir - 1, ey - 1, eyeW);
  }
  // 黄喙 + 爪
  g.fillTriangle(cx - 2, ey + 4, cx + 2, ey + 4, cx, ey + 8, beak);
  g.drawPixel(cx, ey + 7, beak);
  if (!flying) {
    g.drawLine(cx - 5, cy + 15, cx - 6, cy + 18, beak);
    g.drawLine(cx + 5, cy + 15, cx + 6, cy + 18, beak);
  }
  (void)ms;
}

// ============================================================
// 天气前景：雨、闪电、海雾、风
// ============================================================
inline void drawWeatherFront(int weather, float light, uint32_t ms) {
  if (weather == W_RAIN || weather == W_STORM) {
    uint16_t rc = blend(0x0000, C565(175, 215, 245), 0.45f + 0.35f * light);
    int n = (weather == W_STORM) ? 46 : 28;
    for (int i = 0; i < n; i++) {
      int x = (i * 47 + (int)(ms / 14)) % 250 - 5;
      int y = (i * 71 + (int)(ms / 8)) % 235;
      g.drawLine(x, y, x - 3, y + 9, rc);
    }
    if (weather == W_STORM) {
      // 周期性闪电（每 4.2 秒一次，亮 120 ms）
      uint32_t ph = ms % 4200;
      if (ph < 120) {
        uint16_t lc = (ph < 60) ? C565(255, 252, 220) : C565(180, 205, 255);
        g.drawLine(150, 12, 138, 48, lc);
        g.drawLine(138, 48, 152, 52, lc);
        g.drawLine(152, 52, 136, 96, lc);
        if (ph < 50) {
          for (int y = 132; y < 200; y += 9) {
            g.drawFastHLine(126 + (int)(sin(y + ms) * 8), y, 26, blend(0x0000, lc, 0.25f));
          }
        }
      }
    }
  } else if (weather == W_FOG) {
    uint16_t fogC = blend(0x0000, C565(210, 224, 232), 0.22f + 0.18f * light);
    for (int k = 0; k < 4; k++) {
      int y = 118 + k * 28;
      int drift = (int)((ms / 60) + k * 70) % 300;
      g.fillRect(drift - 150, y, 150, 5, fogC);
      g.fillRect(drift, y + 8, 120, 4, fogC);
    }
  } else if (weather == W_WIND) {
    uint16_t wc = blend(0x0000, C565(210, 232, 240), 0.30f + 0.20f * light);
    for (int i = 0; i < 7; i++) {
      int x = (i * 61 + (int)(ms / 12)) % 280 - 30;
      int y = 36 + i * 27;
      g.drawFastHLine(x, y, 22, wc);
      g.drawFastHLine(x + 6, y + 3, 14, wc);
    }
  }
}

// ---------- 粒子：爱心/音符/水花 ----------
struct Particle {
  int x, y;
  int vx, vy;
  int life;
  uint16_t color;
};
#define MAX_PARTICLES 40

inline void spawnParticles(Particle* ps, int x, int y, uint16_t color, int n) {
  for (int i = 0; i < n; i++) {
    for (int k = 0; k < MAX_PARTICLES; k++) {
      if (ps[k].life <= 0) {
        ps[k].x = x + random(-8, 9);
        ps[k].y = y + random(-6, 7);
        ps[k].vx = random(-1, 2);
        ps[k].vy = random(-3, -1);
        ps[k].life = random(22, 38);
        ps[k].color = color;
        break;
      }
    }
  }
}
inline void updateAndDrawParticles(Particle* ps) {
  for (int k = 0; k < MAX_PARTICLES; k++) {
    Particle& p = ps[k];
    if (p.life <= 0) continue;
    p.x += p.vx;
    p.y += p.vy;
    p.vy += 0.06f;
    p.life--;
    uint16_t c = blend(0x0000, p.color, constrain(p.life / 24.0f, 0.0f, 1.0f));
    g.fillCircle(p.x, p.y, (p.life > 16) ? 2 : 1, c);
  }
}

// ---------- HUD：时间、天气、两位居民的饱食度 ----------
inline void drawHUD(float hour, int weather, int foxFood, int owlFood, float light,
                    int fishFox, int fishOwl) {
  int hh = (int)hour % 24;
  int mm = (int)((hour - (int)hour) * 60) % 60;
  static const char* WNAME[6] = {"晴", "多云", "小雨", "雷雨", "海雾", "大风"};
  const char* phase = (hour >= 6 && hour < 17) ? "白天" :
                      ((hour >= 17 && hour < 19.5) ? "黄昏" : "夜晚");
  uint16_t bg  = blend(0x0000, C565(12, 22, 38), 0.55f);
  uint16_t fg  = blend(C565(140, 165, 190), C565(245, 248, 255), 0.35f + 0.65f * light);
  uint16_t bar = C565(40, 54, 72);

  g.fillRoundRect(6, 5, 128, 15, 4, bg);
  g.setCursor(11, 8);
  g.setTextColor(fg, bg);
  g.setTextSize(1);
  char buf[24];
  snprintf(buf, sizeof(buf), "%02d:%02d %s %s", hh, mm, phase, WNAME[weather & 5]);
  g.print(buf);

  int maxFish = max(fishFox, fishOwl);
  if (maxFish > 0) {
    char fb[20];
    snprintf(fb, sizeof(fb), "FISH %ds", maxFish);
    g.fillRoundRect(146, 5, 88, 15, 4, bg);
    g.setCursor(151, 8); g.setTextColor(C565(255, 220, 130), bg); g.print(fb);
  }

  // 底部两条饱食度条：狐狸 / 猫头鹰
  g.fillRoundRect(6, 224, 110, 11, 3, bg);
  g.setCursor(9, 226); g.setTextColor(fg, bg); g.print("FOX");
  g.fillRect(32, 228, 78, 4, bar);
  g.fillRect(32, 228, (int)(78 * constrain(foxFood / 100.0f, 0.0f, 1.0f)), 4,
             C565(240, 136, 62));

  g.fillRoundRect(124, 224, 110, 11, 3, bg);
  g.setCursor(127, 226); g.print("OWL");
  g.fillRect(150, 228, 78, 4, bar);
  g.fillRect(150, 228, (int)(78 * constrain(owlFood / 100.0f, 0.0f, 1.0f)), 4,
             C565(224, 184, 86));
}
