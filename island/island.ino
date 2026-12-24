/*
  七月的岛赛博版 CyberIsland —— 狐狸与猫头鹰的伪全息像素小岛
  硬件：ESP32-S3-N16R8 + 1.54寸 ST7789 240x240 + 30mm 分光棱镜
  接线：与 Pocket Reef / CyberSheep 完全一致的 8 针（见 config.h）
  特性：四周是海的小岛 + 椰子树挂绳 / 分别丢肉排、草莓、鸡腿喂狐狸与猫头鹰 /
        狐狸吃完站起来跳海草舞 / 猫头鹰吃完眨眼再绕岛飞一圈 /
        分别请喝咖啡 / 分别或一起进入钓鱼状态 30 秒 /
        天气手动直选(晴/多云/小雨/雷雨/海雾/大风) / 白天黑夜随现实时间 /
        手机网页互动 / NVS 存档 / 帧缓冲整屏推送不闪烁
*/
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <esp_heap_caps.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "config.h"
#include "canvas.h"
#include "graphics.h"
#include "web.h"

Adafruit_ST7789 tft(&SPI, TFT_CS, TFT_DC, TFT_RST);
FrameCanvas g(TFT_W, TFT_H);
WebServer server(80);
Preferences prefs;
State st;
Particle particles[MAX_PARTICLES];

struct Meat {
  float x, y, targetY;
  int   target;        // 0=狐狸 1=猫头鹰
  int   food;          // FOOD_MEAT / FOOD_STRAWBERRY / FOOD_DRUMSTICK
  uint32_t born;
  bool  landed;
};
Meat meats[MAX_MEAT];

struct CoffeeCup {
  float x, y, targetY;
  int   target;        // 0=狐狸 1=猫头鹰
  uint32_t born;
  bool  landed;
};
CoffeeCup coffees[MAX_COFFEE];

// 运行时动画状态（不进存档）
float    foxX = FOX_HOME_X, foxTargetX = FOX_HOME_X;
int      foxDir = 1;
uint32_t foxDanceStart = 0;
uint32_t foxCoffeeStart = 0;
float    owlX = OWL_PERCH_X, owlY = OWL_PERCH_Y;
int      owlDir = -1;
uint32_t owlCelebrateStart = 0;
uint32_t owlIdleBlinkStart = 0;
uint32_t owlCoffeeStart = 0;
uint32_t fishUntil[2] = {0, 0};     // 0=狐狸 1=猫头鹰，0 表示未在钓鱼

bool     timeSynced = false;
int64_t  syncedEpoch = 0;
uint32_t syncMillis = 0;
int64_t  bootEpoch = 1730000000LL;
uint32_t lastSaveMs = 0;

// 函数原型
int64_t nowEpoch();
void defaultStateIfNeeded();
void saveState();
void doAction(const String& act);
void spawnMeat(int who, int food);
void spawnCoffee(int who);
void startFishing(int who);
int  fishRemain(int who);

// ============================================================
// 时间与存档
// ============================================================
int64_t nowEpoch() {
  if (timeSynced) return syncedEpoch + (millis() - syncMillis) / 1000;
  return bootEpoch + millis() / 1000;
}

float hourOfDay() {
  int64_t local = nowEpoch() + (int64_t)TZ_OFFSET_HOURS * 3600;
  float h = (float)(local % 86400) / 3600.0f;
  if (h < 0) h += 24.0f;
  return h;
}

void saveState() {
  prefs.begin("island", false);
  prefs.putBytes("st", &st, sizeof(st));
  prefs.end();
}

void defaultState(int64_t now) {
  memset(&st, 0, sizeof(st));
  st.magic     = STATE_MAGIC;
  st.lastEpoch = now;
  st.weather   = W_SUN;
  st.feedCount = 0;
  st.fox.hunger = 72;   st.fox.happiness = 76;
  st.owl.hunger = 70;   st.owl.happiness = 78;
}

void loadState() {
  prefs.begin("island", true);
  size_t n = prefs.getBytes("st", &st, sizeof(st));
  prefs.end();
  if (n != sizeof(st) || st.magic != STATE_MAGIC) {
    defaultState(1730000000LL);
    saveState();
  }
  if (st.weather < 0 || st.weather >= WEATHER_COUNT) st.weather = W_SUN;
}

void defaultStateIfNeeded() {
  if (st.magic != STATE_MAGIC) {
    defaultState(1730000000LL);
    saveState();
  }
}

// 离线期间饥饿/心情缓慢衰减（动物不会死）
void advanceTime(int64_t now) {
  if (now <= st.lastEpoch) { st.lastEpoch = now; return; }
  int64_t dt = now - st.lastEpoch;
  if (dt > 86400LL * 3) dt = 86400LL * 3;   // 离线衰减最多补算 3 天
  st.fox.hunger    = max(0.0f, st.fox.hunger    - dt * HUNGER_DECAY);
  st.fox.happiness = max(0.0f, st.fox.happiness - dt * HAPPY_DECAY);
  st.owl.hunger    = max(0.0f, st.owl.hunger    - dt * HUNGER_DECAY);
  st.owl.happiness = max(0.0f, st.owl.happiness - dt * HAPPY_DECAY);
  st.lastEpoch = now;
  if (millis() - lastSaveMs > 60000) {
    saveState();
    lastSaveMs = millis();
  }
}

// ============================================================
// 丢食物：肉排 / 草莓 / 鸡腿，分别指定狐狸 / 猫头鹰
// ============================================================
void spawnMeat(int who, int food) {
  if (food < FOOD_MEAT || food > FOOD_DRUMSTICK) food = FOOD_MEAT;
  for (int i = 0; i < MAX_MEAT; i++) {
    if (meats[i].born != 0) continue;
    Meat& m = meats[i];
    if (who == 0) {
      m.x = random(FOX_MINX + 8, FOX_MAXX - 8);
      m.targetY = 180;
    } else {
      m.x = OWL_PERCH_X + ropeSway(st.weather, millis()) + random(-10, 11);
      m.targetY = OWL_PERCH_Y + 2;
    }
    m.y = 24;
    m.born = millis();
    m.landed = false;
    m.target = who;
    m.food = food;
    st.feedCount++;
    return;
  }
}

inline uint16_t foodSpark(int food) {
  if (food == FOOD_STRAWBERRY) return C565(255, 120, 145);
  if (food == FOOD_DRUMSTICK)  return C565(245, 186, 96);
  return C565(255, 220, 120);
}

void updateMeats() {
  uint32_t ms = millis();
  for (int i = 0; i < MAX_MEAT; i++) {
    Meat& m = meats[i];
    if (m.born == 0) continue;
    uint32_t el = ms - m.born;
    if (el < MEAT_FALL_MS) {
      float t = el / (float)MEAT_FALL_MS;
      float ease = 1.0f - (1.0f - t) * (1.0f - t);   // 重力加速下落
      m.y = 24 + (m.targetY - 24) * ease;
    } else {
      m.y = m.targetY;
      m.landed = true;
      uint16_t spark = foodSpark(m.food);
      if (m.target == 0 && fishUntil[0] > ms) {
        // 钓鱼时也能吃，但不打断钓鱼
        m.born = 0;
        st.fox.hunger = min(100.0f, st.fox.hunger + 24);
        st.fox.happiness = min(100.0f, st.fox.happiness + 5);
        spawnParticles(particles, (int)m.x, (int)m.targetY - 6, spark, 3);
      } else if (m.target == 1) {
        // 猫头鹰在挂绳横木上，食物落地即啄食 → 眨眼 → 飞一圈
        m.born = 0;
        st.owl.hunger = min(100.0f, st.owl.hunger + 32);
        st.owl.happiness = min(100.0f, st.owl.happiness + 8);
        if (fishUntil[1] <= ms) owlCelebrateStart = ms;
        spawnParticles(particles, (int)m.x, (int)m.targetY - 6, spark, 4);
      }
    }
  }
}

// ============================================================
// 请喝咖啡
// ============================================================
void spawnCoffee(int who) {
  for (int i = 0; i < MAX_COFFEE; i++) {
    if (coffees[i].born != 0) continue;
    CoffeeCup& c = coffees[i];
    if (who == 0) {
      c.x = foxX + 22;
      c.targetY = FOX_HOME_Y + 2;
    } else {
      c.x = OWL_PERCH_X + ropeSway(st.weather, millis()) + 15;
      c.targetY = OWL_PERCH_Y + 8;
    }
    c.y = 20;
    c.born = millis();
    c.landed = false;
    c.target = who;
    return;
  }
}

void updateCoffees() {
  uint32_t ms = millis();
  for (int i = 0; i < MAX_COFFEE; i++) {
    CoffeeCup& c = coffees[i];
    if (c.born == 0) continue;
    uint32_t el = ms - c.born;
    if (el < MEAT_FALL_MS) {
      float t = el / (float)MEAT_FALL_MS;
      float ease = 1.0f - (1.0f - t) * (1.0f - t);
      c.y = 20 + (c.targetY - 20) * ease;
    } else {
      c.y = c.targetY;
      if (!c.landed) {
        c.landed = true;
        if (c.target == 0) {
          st.fox.happiness = min(100.0f, st.fox.happiness + 14);
          foxCoffeeStart = ms;
        } else {
          st.owl.happiness = min(100.0f, st.owl.happiness + 14);
          owlCoffeeStart = ms;
        }
        spawnParticles(particles, (int)c.x, (int)c.y - 10, C565(245, 226, 186), 3);
      }
      if (el >= MEAT_FALL_MS + COFFEE_MS) c.born = 0;
    }
  }
}

// ============================================================
// 钓鱼状态（30 秒）：who=0 狐狸 / 1 猫头鹰 / 2 两个都钓
// ============================================================
void startFishing(int who) {
  uint32_t ms = millis();
  if (who == 0 || who == 2) {
    fishUntil[0] = ms + FISH_MS;
    foxDanceStart = 0;
    for (int i = 0; i < MAX_COFFEE; i++)
      if (coffees[i].born != 0 && coffees[i].target == 0) coffees[i].born = 0;
    st.fox.happiness = min(100.0f, st.fox.happiness + 6);
  }
  if (who == 1 || who == 2) {
    fishUntil[1] = ms + FISH_MS;
    owlCelebrateStart = 0;
    for (int i = 0; i < MAX_COFFEE; i++)
      if (coffees[i].born != 0 && coffees[i].target == 1) coffees[i].born = 0;
    st.owl.happiness = min(100.0f, st.owl.happiness + 6);
  }
}

int fishRemain(int who) {
  uint32_t ms = millis();
  if (fishUntil[who] <= ms) return 0;
  return (int)((fishUntil[who] - ms + 999) / 1000);
}

// ============================================================
// 狐狸溜达 / 奔向肉 / 站起来跳海草舞；猫头鹰眨眼绕岛飞一圈
// ============================================================
void updateAnimals() {
  uint32_t ms = millis();
  bool foxFish = (fishUntil[0] > ms);
  bool owlFish = (fishUntil[1] > ms);
  bool foxSip  = (foxCoffeeStart != 0 && ms - foxCoffeeStart < COFFEE_MS);
  bool owlSip  = (owlCoffeeStart != 0 && ms - owlCoffeeStart < COFFEE_MS);
  if (!foxSip) foxCoffeeStart = 0;
  if (!owlSip) owlCoffeeStart = 0;

  // ---- 狐狸 ----
  if (foxFish) {
    foxX = FOX_FISH_X;
    foxDir = -1;
    foxDanceStart = 0;
  } else if (foxSip) {
    foxDir = 1;
  } else {
    float danceT = -1.0f;
    if (foxDanceStart != 0) {
      danceT = (ms - foxDanceStart) / 1000.0f;
      if (danceT >= FOX_DANCE_MS / 1000.0f) {
        foxDanceStart = 0;
        danceT = -1.0f;
        foxTargetX = random(FOX_MINX, FOX_MAXX);
      }
    }
    if (foxDanceStart == 0) {
      int targetMeat = -1;
      float bestD = 1e9f;
      for (int i = 0; i < MAX_MEAT; i++) {
        Meat& m = meats[i];
        if (m.born != 0 && m.landed && m.target == 0) {
          float d = fabs(m.x - foxX);
          if (d < bestD) { bestD = d; targetMeat = i; }
        }
      }
      if (targetMeat >= 0) {
        foxTargetX = meats[targetMeat].x;
        if (bestD < 14) {
          uint16_t spark = foodSpark(meats[targetMeat].food);
          meats[targetMeat].born = 0;
          st.fox.hunger = min(100.0f, st.fox.hunger + 32);
          st.fox.happiness = min(100.0f, st.fox.happiness + 8);
          foxDanceStart = ms;                       // 吃完站起来跳海草舞
          spawnParticles(particles, (int)foxX, (int)FOX_HOME_Y - 30, spark, 5);
        }
      } else if (abs(foxX - foxTargetX) < 4) {
        foxTargetX = random(FOX_MINX, FOX_MAXX);
      }
      foxDir = (foxTargetX > foxX) ? 1 : -1;
      float speed = targetMeat >= 0 ? 0.95f : 0.24f;
      foxX += foxDir * speed;
      foxX = constrain(foxX, FOX_MINX, FOX_MAXX);
    }
  }

  // ---- 猫头鹰 ----
  float sw = ropeSway(st.weather, ms);
  if (owlFish || owlSip) {
    owlX = OWL_PERCH_X + sw; owlY = OWL_PERCH_Y;
    owlDir = owlFish ? 1 : 0;
  } else if (owlCelebrateStart != 0) {
    uint32_t el = ms - owlCelebrateStart;
    if (el < OWL_BLINK_MS) {
      // 先眨眼两次
      owlX = OWL_PERCH_X + sw; owlY = OWL_PERCH_Y;
    } else if (el < OWL_BLINK_MS + OWL_FLY_MS) {
      // 绕岛飞一圈：椭圆轨迹，起点与终点均回到挂绳横木
      float phase = (el - OWL_BLINK_MS) / (float)OWL_FLY_MS;
      float ang = phase * 2.0f * PI;
      owlX = 120 + 46.0f * cos(ang);
      owlY = 128 - 10.0f * sin(phase * PI) - 22.0f * sin(ang);
      owlDir = (-sin(ang) >= 0) ? 1 : -1;
    } else {
      owlCelebrateStart = 0;
      owlX = OWL_PERCH_X + sw; owlY = OWL_PERCH_Y;
      owlDir = -1;
    }
  } else {
    owlX = OWL_PERCH_X + sw; owlY = OWL_PERCH_Y;
    owlDir = -1;
  }
}

inline bool owlIsBlinking(uint32_t ms) {
  if (owlCoffeeStart != 0 && ms - owlCoffeeStart < COFFEE_MS) {
    return ((ms - owlCoffeeStart) % 2400) < 320;   // 喝咖啡时惬意慢眨眼
  }
  if (owlCelebrateStart != 0) {
    uint32_t el = ms - owlCelebrateStart;
    if (el < OWL_BLINK_MS) {
      uint32_t b = el % 300;
      return b < 140;                       // 吃完连眨两下
    }
    return false;
  }
  static uint32_t nextIdleBlink = 3000;
  if (ms >= nextIdleBlink) {
    owlIdleBlinkStart = ms;
    nextIdleBlink = ms + random(3500, 7000);
  }
  return (owlIdleBlinkStart != 0 && ms - owlIdleBlinkStart < 220);
}

inline float owlFlap(uint32_t ms) {
  if (owlCelebrateStart == 0) return 0.0f;
  uint32_t el = ms - owlCelebrateStart;
  if (el < OWL_BLINK_MS) return 0.0f;
  return sin((el - OWL_BLINK_MS) / 1000.0f * 2.0f * PI * 6.0f);
}

// ============================================================
// 互动动作
// ============================================================
void doAction(const String& act) {
  if (act == "weather") return;   // 由 handleAction 单独处理
  if (act == "feed_fox" || act == "feed_both") spawnMeat(0, FOOD_MEAT);
  if (act == "feed_owl" || act == "feed_both") spawnMeat(1, FOOD_MEAT);
  if (act == "coffee_fox" || act == "coffee_both") spawnCoffee(0);
  if (act == "coffee_owl" || act == "coffee_both") spawnCoffee(1);
  if (act == "fish_fox")   startFishing(0);
  if (act == "fish_owl")   startFishing(1);
  if (act == "fish_both")  startFishing(2);
  saveState();
}

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleAction() {
  String act = server.arg("act");
  if (act == "weather" && server.hasArg("w")) {
    int w = server.arg("w").toInt();
    if (w >= 0 && w < WEATHER_COUNT) {
      st.weather = w;
      saveState();
      server.send(200, "text/plain", actionToast("weather"));
    } else {
      server.send(200, "text/plain", "无效天气");
    }
    return;
  }
  String key = act;
  if (act == "feed" && server.hasArg("who")) {
    String who  = server.arg("who");
    String food = server.hasArg("food") ? server.arg("food") : "meat";
    int f = (food == "strawberry") ? FOOD_STRAWBERRY :
            ((food == "drumstick") ? FOOD_DRUMSTICK : FOOD_MEAT);
    if (who == "fox") {
      spawnMeat(0, f);
      key = "feed_fox_" + food;
    } else if (who == "owl") {
      spawnMeat(1, f);
      key = "feed_owl_" + food;
    } else if (who == "both") {
      spawnMeat(0, f); spawnMeat(1, f);
      key = "feed_both_" + food;
    }
    saveState();
    server.send(200, "text/plain", actionToast(key));
    return;
  }
  doAction(act);
  server.send(200, "text/plain", actionToast(key));
}

void handleTime() {
  int64_t e = atoll(server.arg("e").c_str());
  if (e > 1600000000LL) {
    advanceTime(e);
    syncedEpoch = e;
    syncMillis = millis();
    timeSynced = true;
    saveState();
  }
  server.send(200, "text/plain", "ok");
}

void handleStatus() {
  char buf[48];
  snprintf(buf, sizeof(buf), "%.3f,%d,%d,%d,%d,%d",
           hourOfDay(), st.weather, (int)st.fox.hunger, (int)st.owl.hunger,
           fishRemain(0), fishRemain(1));
  server.send(200, "text/plain", buf);
}

// ============================================================
// setup / loop
// ============================================================
void setup() {
  Serial.begin(115200);
#if TFT_BL >= 0
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
#endif
  pinMode(PIN_BOOT, INPUT_PULLUP);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(TFT_W, TFT_H, SPI_MODE0);
  tft.setSPISpeed(TFT_SPI_SPEED);
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(ST77XX_BLACK);

  if (!g.alloc()) {
    Serial.println("FRAMEBUFFER ALLOC FAILED");
    while (1) delay(1000);
  }

  loadState();
  defaultStateIfNeeded();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  server.on("/", handleRoot);
  server.on("/a", handleAction);
  server.on("/t", handleTime);
  server.on("/s", handleStatus);
  server.begin();

  Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();

  static uint32_t lastTick = 0;
  if (millis() - lastTick >= 1000) {
    lastTick = millis();
    advanceTime(nowEpoch());
  }

  // BOOT 键：短按两个都喂；长按(>=1.2s)切换天气
  static bool     bootLast = true;
  static uint32_t bootDownMs = 0;
  static bool     bootHandled = false;
  bool bootNow = digitalRead(PIN_BOOT);
  if (bootLast && !bootNow) {
    bootDownMs = millis();
    bootHandled = false;
  } else if (!bootLast && !bootNow && !bootHandled &&
             (millis() - bootDownMs) >= 1200) {
    st.weather = (st.weather + 1) % WEATHER_COUNT;
    saveState();
    bootHandled = true;
  } else if (!bootLast && bootNow) {
    if (!bootHandled) doAction("feed_both");
    bootHandled = false;
  }
  bootLast = bootNow;

  updateMeats();
  updateCoffees();
  updateAnimals();

  uint32_t ms = millis();
  float hour = hourOfDay();
  float light = dayLight(hour);
  float vis = 0.32f + 0.68f * light;

  // ---------- 渲染到帧缓冲 ----------
  drawWorld(hour, st.weather, ms);
  for (int i = 0; i < MAX_MEAT; i++) {
    if (meats[i].born != 0) {
      drawFood((int)meats[i].x, (int)meats[i].y, meats[i].landed,
               meats[i].food, vis, ms);
    }
  }
  for (int i = 0; i < MAX_COFFEE; i++) {
    if (coffees[i].born != 0) {
      drawCoffee((int)coffees[i].x, (int)coffees[i].y, light, ms);
    }
  }
  if (fishUntil[0] > ms) drawFishingRod((int)foxX, FOX_HOME_Y, 0, light, ms);
  if (fishUntil[1] > ms) drawFishingRod((int)owlX, (int)owlY, 1, light, ms);
  bool flying = (owlCelebrateStart != 0 && (ms - owlCelebrateStart) >= OWL_BLINK_MS);
  drawOwl((int)owlX, (int)owlY, owlDir, owlIsBlinking(ms), owlFlap(ms), flying, light, ms);
  float foxDanceT = (foxDanceStart != 0) ? (ms - foxDanceStart) / 1000.0f : -1.0f;
  drawFox((int)foxX, FOX_HOME_Y, foxDir, foxDanceT, light, ms, fishUntil[0] > ms);
  drawWeatherFront(st.weather, light, ms);
  updateAndDrawParticles(particles);
  drawHUD(hour, st.weather, (int)st.fox.hunger, (int)st.owl.hunger, light,
          fishRemain(0), fishRemain(1));

  // 一次性连续 SPI 推送整帧 + 固定 25 FPS 节拍
  tft.drawRGBBitmap(0, 0, g.buf, TFT_W, TFT_H);
  uint32_t used = millis() - ms;
  if (used < FRAME_MS) delay(FRAME_MS - used);
}
