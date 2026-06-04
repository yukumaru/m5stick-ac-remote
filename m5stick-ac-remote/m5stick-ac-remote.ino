#include <M5StickCPlus.h>
#include <WiFi.h>
#include <IRsend.h>
#include <ir_Panasonic.h>
#include <Preferences.h>

const char* ssid     = "ここにSSIDを入力";
const char* password = "ここにWiFiパスワードを入力";

WiFiServer server(80);
IRPanasonicAc ac(9);
Preferences prefs;

float   currentTemp = 26.0;
bool    acIsOn      = false;
uint8_t currentMode = kPanasonicAcCool;
int     fanIndex    = 0;
int     swingIndex  = 0;

// ========== 風力 ==========
const uint8_t fanValues[] = {
  kPanasonicAcFanAuto,
  kPanasonicAcFanMin,
  kPanasonicAcFanLow,
  kPanasonicAcFanMed,
  kPanasonicAcFanHigh,
  kPanasonicAcFanMax
};
const int fanCount = 6;

String getFanName(int idx) {
  switch (idx) {
    case 0: return "自動";
    case 1: return "最弱";
    case 2: return "弱";
    case 3: return "中";
    case 4: return "強";
    case 5: return "最強";
    default: return "自動";
  }
}

// ========== 風向 ==========
const uint8_t swingValues[] = {
  kPanasonicAcSwingVAuto,
  kPanasonicAcSwingVHighest,
  kPanasonicAcSwingVHigh,
  kPanasonicAcSwingVMiddle,
  kPanasonicAcSwingVLow,
  kPanasonicAcSwingVLowest
};
const int swingCount = 6;

String getSwingName(int idx) {
  switch (idx) {
    case 0: return "自動";
    case 1: return "上";
    case 2: return "中上";
    case 3: return "中";
    case 4: return "中下";
    case 5: return "下";
    default: return "自動";
  }
}

// ========== ユーティリティ ==========
String formatTemp(float temp) {
  int whole = (int)temp;
  int dec   = (int)((temp - whole) * 10 + 0.5);
  if (dec == 0) return String(whole);
  return String(whole) + ".5";
}

void saveTemp() {
  prefs.begin("ac", false);
  prefs.putFloat("temp", currentTemp);
  prefs.end();
}

// ========== IR送信 ==========
void sendAC() {
  ac.setModel(kPanasonicDke);
  if (acIsOn) { ac.on(); } else { ac.off(); }
  ac.setMode(currentMode);
  ac.setTemp(currentTemp);
  ac.setFan(fanValues[fanIndex]);
  ac.setSwingVertical(swingValues[swingIndex]);
  ac.send();
}

// ========== HTML ==========
String makeHTML(String msg) {
  String modeStr;
  if      (currentMode == kPanasonicAcCool) modeStr = "冷房";
  else if (currentMode == kPanasonicAcHeat) modeStr = "暖房";
  else                                      modeStr = "除湿";
  String statusStr = acIsOn ? (modeStr + " ON") : "OFF";

  return "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n\r\n"
    "<!DOCTYPE html><html><head>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<meta charset='utf-8'>"
    "<style>"
    "body{text-align:center;font-family:sans-serif;max-width:400px;margin:auto;padding:10px}"
    "a{text-decoration:none}"
    "button{border:none;border-radius:10px;cursor:pointer;font-size:22px;padding:12px}"
    ".wide{display:block;width:90%;margin:6px auto;font-size:24px;padding:14px}"
    ".cool{background:#4af;color:white}"
    ".heat{background:#f84;color:white}"
    ".dry{background:#4db6ac;color:white}"
    ".off{background:#888;color:white}"
    ".adj{background:#ddd;width:52px}"
    ".row{display:flex;align-items:center;justify-content:center;margin:8px;gap:10px;"
         "background:white;border-radius:12px;padding:10px;box-shadow:0 1px 4px rgba(0,0,0,0.1)}"
    ".lbl{font-size:16px;color:#666;width:36px;text-align:right}"
    ".val{font-size:22px;font-weight:bold;min-width:72px}"
    "</style></head><body>"
    "<h2>エアコンリモコン</h2>"
    "<div style='font-size:18px;margin:10px'>状態: <b>" + statusStr + "</b></div>"
    "<div class='row'>"
    "<span class='lbl'>温度</span>"
    "<a href='/temp_down'><button class='adj'>▼</button></a>"
    "<span class='val'>" + formatTemp(currentTemp) + "℃</span>"
    "<a href='/temp_up'><button class='adj'>▲</button></a>"
    "</div>"
    "<div class='row'>"
    "<span class='lbl'>風力</span>"
    "<a href='/fan_down'><button class='adj'>◀</button></a>"
    "<span class='val'>" + getFanName(fanIndex) + "</span>"
    "<a href='/fan_up'><button class='adj'>▶</button></a>"
    "</div>"
    "<div class='row'>"
    "<span class='lbl'>風向</span>"
    "<a href='/swing_down'><button class='adj'>◀</button></a>"
    "<span class='val'>" + getSwingName(swingIndex) + "</span>"
    "<a href='/swing_up'><button class='adj'>▶</button></a>"
    "</div>"
    "<a href='/cool'><button class='wide cool'>冷房 ON</button></a>"
    "<a href='/heat'><button class='wide heat'>暖房 ON</button></a>"
    "<a href='/dry'><button class='wide dry'>除湿 ON</button></a>"
    "<a href='/off'><button class='wide off'>■ OFF</button></a>"
    "<p style='color:green;min-height:20px'>" + msg + "</p>"
    "</body></html>";
}

// ========== セットアップ ==========
void setup() {
  M5.begin();
  delay(2000);
  Serial.begin(115200);
  delay(1000);

  ac.begin();

  // 固定IP設定
  IPAddress local_IP(192, 168, 11, 17);
  IPAddress gateway(192, 168, 11,  1);
  IPAddress subnet (255, 255, 255,  0);
  WiFi.config(local_IP, gateway, subnet);

  prefs.begin("ac", false);
  currentTemp = prefs.getFloat("temp", 26.0);
  prefs.end();
  Serial.println("前回の温度: " + formatTemp(currentTemp) + "℃");

  WiFi.mode(WIFI_STA);
  delay(1000);
  WiFi.begin(ssid, password);
  delay(1000);
  for (int i = 0; i < 40; i++) {
    delay(1000);
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("IP: ");
      Serial.println(WiFi.localIP());
      server.begin();
      Serial.println("完成！");
      return;
    }
  }
}

// ========== メインループ ==========
void loop() {
  WiFiClient client = server.available();
  if (!client) return;
  String req = "";
  unsigned long t = millis();
  while (client.connected() && millis() - t < 2000) {
    if (client.available()) {
      char c = client.read();
      req += c;
      if (req.endsWith("\r\n\r\n")) break;
    }
  }
  String msg = "";

  if (req.indexOf("GET /cool") >= 0) {
    acIsOn = true; currentMode = kPanasonicAcCool;
    sendAC();
    Serial.println("冷房ON " + formatTemp(currentTemp) + "℃");
    msg = "冷房ON " + formatTemp(currentTemp) + "℃";
  } else if (req.indexOf("GET /heat") >= 0) {
    acIsOn = true; currentMode = kPanasonicAcHeat;
    sendAC();
    Serial.println("暖房ON " + formatTemp(currentTemp) + "℃");
    msg = "暖房ON " + formatTemp(currentTemp) + "℃";
  } else if (req.indexOf("GET /dry") >= 0) {
    acIsOn = true; currentMode = kPanasonicAcDry;
    sendAC();
    Serial.println("除湿ON " + formatTemp(currentTemp) + "℃");
    msg = "除湿ON " + formatTemp(currentTemp) + "℃";
  } else if (req.indexOf("GET /temp_up") >= 0) {
    if (currentTemp < 30.0) currentTemp += 0.5;
    saveTemp(); if (acIsOn) sendAC();
    Serial.println("温度: " + formatTemp(currentTemp) + "℃");
    msg = "温度: " + formatTemp(currentTemp) + "℃";
  } else if (req.indexOf("GET /temp_down") >= 0) {
    if (currentTemp > 16.0) currentTemp -= 0.5;
    saveTemp(); if (acIsOn) sendAC();
    Serial.println("温度: " + formatTemp(currentTemp) + "℃");
    msg = "温度: " + formatTemp(currentTemp) + "℃";
  } else if (req.indexOf("GET /fan_up") >= 0) {
    fanIndex = (fanIndex + 1) % fanCount;
    if (acIsOn) sendAC();
    Serial.println("風力: " + getFanName(fanIndex));
    msg = "風力: " + getFanName(fanIndex);
  } else if (req.indexOf("GET /fan_down") >= 0) {
    fanIndex = (fanIndex - 1 + fanCount) % fanCount;
    if (acIsOn) sendAC();
    Serial.println("風力: " + getFanName(fanIndex));
    msg = "風力: " + getFanName(fanIndex);
  } else if (req.indexOf("GET /swing_up") >= 0) {
    swingIndex = (swingIndex + 1) % swingCount;
    if (acIsOn) sendAC();
    Serial.println("風向: " + getSwingName(swingIndex));
    msg = "風向: " + getSwingName(swingIndex);
  } else if (req.indexOf("GET /swing_down") >= 0) {
    swingIndex = (swingIndex - 1 + swingCount) % swingCount;
    if (acIsOn) sendAC();
    Serial.println("風向: " + getSwingName(swingIndex));
    msg = "風向: " + getSwingName(swingIndex);
  } else if (req.indexOf("GET /off") >= 0) {
    acIsOn = false;
    ac.setModel(kPanasonicDke); ac.off(); ac.send();
    Serial.println("AC OFF");
    msg = "エアコンをOFFにしました";
  }

  client.print(makeHTML(msg));
  client.stop();
}