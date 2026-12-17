#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <algorithm>
#include "Config.h"


#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

TFT_eSPI tft = TFT_eSPI();

void showMessage(const char* message) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(8, 16);
  tft.println(message);
  tft.println("Check SD config and press RESET.");
}


bool connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(config.ssid.c_str(), config.password.c_str());
  uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) delay(100);
  return WiFi.status() == WL_CONNECTED;
}

//공용변수
float g_cpu = 0;
uint64_t g_mem_used = 0;
uint64_t g_mem_total = 0;
unsigned long g_uptime = 0;

String g_loadavg1 = "";
String g_loadavg5 = "";
String g_loadavg15 = "";


void fnGetProxmoxStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    if (!configureTls(client)) return;

    HTTPClient https;
    https.begin(client, nodeUrl("/status"));
    https.setTimeout(5000);
    https.addHeader("Authorization", config.token);

    int httpCode = https.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = https.getString();
      // Response bodies may contain private guest names; do not log them.

      // JSON 파싱
      DynamicJsonDocument doc(32768); // 크기 넉넉히 잡기
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {
        g_cpu = doc["data"]["cpu"].as<float>();
        g_mem_used = doc["data"]["memory"]["used"].as<uint64_t>();
        g_mem_total = doc["data"]["memory"]["total"].as<uint64_t>();
        g_uptime = doc["data"]["uptime"].as<unsigned long>();

        g_loadavg1 = doc["data"]["loadavg"][0].as<String>();
        g_loadavg5 = doc["data"]["loadavg"][1].as<String>();
        g_loadavg15 = doc["data"]["loadavg"][2].as<String>();

        Serial.printf("CPU 사용률: %.2f%%\n", g_cpu * 100);
        Serial.printf("메모리 사용량: %llu / %llu bytes\n", g_mem_used, g_mem_total);
        Serial.printf("업타임: %lus\n", g_uptime);
      } else {
        Serial.print("JSON 파싱 실패: ");
        Serial.println(error.c_str());
      }


    } else {
      Serial.printf("HTTP 오류: %s\n", https.errorToString(httpCode).c_str());
    }

    https.end();
  }
}

struct VMInfo {
  uint64_t vmid;
  String name;
  String status;
  float cpu;
  uint64_t mem;
  uint64_t maxmem;
  unsigned long uptime;
};

//qemu
VMInfo g_qemu_list[20];
int g_qemu_count = 0;

void fnGetProxmoxQEMUStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    if (!configureTls(client)) return;

    HTTPClient https;
    https.begin(client, nodeUrl("/qemu"));
    https.setTimeout(5000);
    https.addHeader("Authorization", config.token);

    int httpCode = https.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = https.getString();
      // Response bodies may contain private guest names; do not log them.

      // JSON 파싱
      DynamicJsonDocument doc(32768); // 크기 넉넉히 잡기
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {

        JsonArray data = doc["data"];
        g_qemu_count = min((size_t)20, data.size());

        for (int i = 0; i < g_qemu_count; i++) {
          JsonObject vm = data[i];
          g_qemu_list[i].vmid = vm["vmid"].as<uint64_t>();
          g_qemu_list[i].name = vm["name"].as<String>();
          g_qemu_list[i].status = vm["status"].as<String>();
          g_qemu_list[i].cpu = vm["cpu"].as<float>();
          g_qemu_list[i].mem = vm["mem"].as<uint64_t>();
          g_qemu_list[i].maxmem = vm["maxmem"].as<uint64_t>();
          g_qemu_list[i].uptime = vm["uptime"].as<unsigned long>();
        } 
      } else {
        Serial.print("JSON 파싱 실패: ");
        Serial.println(error.c_str());
      }


    } else {
      Serial.printf("HTTP 오류: %s\n", https.errorToString(httpCode).c_str());
    }

    https.end();
  }
}


//LXC
VMInfo g_lxc_list[20];
int g_lxc_count = 0;

void fnGetProxmoxLXCStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    if (!configureTls(client)) return;

    HTTPClient https;
    https.begin(client, nodeUrl("/lxc"));
    https.setTimeout(5000);
    https.addHeader("Authorization", config.token);

    int httpCode = https.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = https.getString();
      // Response bodies may contain private guest names; do not log them.

      // JSON 파싱
      DynamicJsonDocument doc(32768); // 크기 넉넉히 잡기
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {

        JsonArray data = doc["data"];
        g_lxc_count = min((size_t)20, data.size());

        for (int i = 0; i < g_lxc_count; i++) {
          JsonObject vm = data[i];
          g_lxc_list[i].vmid = vm["vmid"].as<uint64_t>();
          g_lxc_list[i].name = vm["name"].as<String>();
          g_lxc_list[i].status = vm["status"].as<String>();
          g_lxc_list[i].cpu = vm["cpu"].as<float>();
          g_lxc_list[i].mem = vm["mem"].as<uint64_t>();
          g_lxc_list[i].maxmem = vm["maxmem"].as<uint64_t>();
          g_lxc_list[i].uptime = vm["uptime"].as<unsigned long>();
        } 
      } else {
        Serial.print("JSON 파싱 실패: ");
        Serial.println(error.c_str());
      }


    } else {
      Serial.printf("HTTP 오류: %s\n", https.errorToString(httpCode).c_str());
    }

    https.end();
  }
}

struct NetInfo {
  float netin;
  float netout;
};

//net in/out
NetInfo net_list[60];


void fnGetProxmoxRRDStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    if (!configureTls(client)) return;

    HTTPClient https;
    https.begin(client, nodeUrl("/rrddata?timeframe=hour&cf=AVERAGE"));
    https.setTimeout(5000);
    https.addHeader("Authorization", config.token);

    int httpCode = https.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = https.getString();
      // Response bodies may contain private guest names; do not log them.

      // JSON 파싱
      DynamicJsonDocument doc(32768); // 크기 넉넉히 잡기
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {

        JsonArray data = doc["data"];
        memset(net_list, 0, sizeof(net_list));
        int g_count = min((size_t)60, data.size());

        for (int i = 0; i < g_count; i++) {
          JsonObject vm = data[i];
          net_list[i].netin = vm["netin"].as<float>();
          net_list[i].netout = vm["netout"].as<float>();
        } 
      } else {
        Serial.print("JSON 파싱 실패: ");
        Serial.println(error.c_str());
      }


    } else {
      Serial.printf("HTTP 오류: %s\n", https.errorToString(httpCode).c_str());
    }

    https.end();
  }
}



//3자리 마다 콤마 찍기 
void formatNumberWithComma(uint64_t num, char* buf, size_t bufSize) {
    char temp[32];
    int len = 0;
    int count = 0;

    // 뒤에서부터 처리
    do {
        if (count == 3) {
            temp[len++] = ',';
            count = 0;
        }
        temp[len++] = '0' + (num % 10);
        num /= 10;
        count++;
    } while (num > 0 && len < (int)sizeof(temp) - 1);

    // 뒤집기
    int i = 0;
    while (len > 0 && i < (int)bufSize - 1) {
        buf[i++] = temp[--len];
    }
    buf[i] = '\0';
}


void fnDrawScreen() {

  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);  // 배경색 포함 덮어쓰기

 

  if (true) {
    tft.setCursor(6, 37);
    tft.print("CPU: ");
    tft.print(g_cpu * 100, 2);
    tft.print("%  (");

    //tft.setCursor(160, 37);
    //tft.setTextSize(1);
    tft.print("Load: ");
    tft.print(g_loadavg1);
    tft.print(" ");
    tft.print(g_loadavg5);
    tft.print(" ");
    tft.print(g_loadavg15);
    tft.print(")");


  }

  //tft.setTextSize(1);

  if (true) {

    char usedBuf[32];
    char totalBuf[32];

    formatNumberWithComma(g_mem_used / (1024 * 1024), usedBuf, sizeof(usedBuf));
    formatNumberWithComma(g_mem_total / (1024 * 1024), totalBuf, sizeof(totalBuf));

    tft.setCursor(6, 50);
    //tft.printf("MEM: %llu / %llu MB    ", g_mem_used / (1024 * 1024), g_mem_total / (1024 * 1024 ));
    
    tft.printf("RAM: %sMB/%sMB    ", usedBuf, totalBuf);

  }

  if (true) {
    tft.setCursor(6, 65);
    unsigned long days = g_uptime / 86400;
    unsigned long hours = (g_uptime % 86400) / 3600;
    unsigned long minutes = (g_uptime % 3600) / 60;
    unsigned long seconds = g_uptime % 60;
    tft.printf("UPTIME: %lud %02luh %02lum %02lus   ", days, hours, minutes, seconds);
  }


}


//문자열 자르기 함수
String clipName(String name, int maxLen) {
  if (name.length() > maxLen) {
    name.remove(maxLen - 2);
    name += "..";
  }
  return name;
}

//qemu list
void drawQemuList(){
  int y = 142;  // 시작 위치
  
  tft.setTextSize(1);


  int total_vm_slots = g_qemu_count;
  tft.fillRect(1, 138, 157, tft.height() - 139, TFT_BLACK);

  std::sort(g_qemu_list, g_qemu_list + g_qemu_count, [](const VMInfo &a, const VMInfo &b) { 
    return a.vmid < b.vmid; 
  });
  
  for (int i = 0; i < total_vm_slots; i++) {
    if(g_qemu_list[i].name.length() == 0){
      continue;
    }

    tft.setCursor(4, y);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.print("[");
    tft.print(g_qemu_list[i].name.c_str());
    //String name = clipName(g_lxc_list[i].name, 13); //이름
    //tft.print(name);
    tft.print("] ");
    if(g_qemu_list[i].status == "running"){
      tft.print(g_qemu_list[i].cpu * 100);
    }else{
      tft.print("0.00");
    }
    tft.print("% ");
    tft.print("     ");
    //tft.print("/");
    //tft.print(g_qemu_list[i].mem / 1024.0 / 1024.0);

    if(g_qemu_list[i].status == "running"){
      tft.fillCircle(144, y+3, 3, TFT_GREEN);
    }else{
      tft.fillCircle(144, y+3, 3, TFT_RED);
    }
     


    /*
    tft.print(g_cpu * 100, 2);
    tft.print("%  ");
    
    tft.printf("[%s] %s | CPU: %.1f%% | MEM: %.1fMB     ",
    g_qemu_list[i].name.c_str(),
    g_qemu_list[i].status == "running" ? "ON " : "OFF",
    g_qemu_list[i].cpu * 100,
    g_qemu_list[i].mem / 1024.0 / 1024.0
    );
    */

    y += 12;
  }
}



//qemu list
void drawLXCList(){
  int y = 142;  // 시작 위치
  
  tft.setTextSize(1);


  int total_vm_slots = g_lxc_count;
  tft.fillRect(161, 138, 157, tft.height() - 139, TFT_BLACK);

  std::sort(g_lxc_list, g_lxc_list + g_lxc_count, [](const VMInfo &a, const VMInfo &b) { 
    return a.vmid < b.vmid; 
  });
  
  for (int i = 0; i < total_vm_slots; i++) {
    if(g_lxc_list[i].name.length() == 0){
      continue;
    }

    tft.setCursor(164, y);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.print("[");
    //tft.print(g_lxc_list[i].name.c_str());
    String name = clipName(g_lxc_list[i].name, 11); //이름
    tft.print(name);
    tft.print("] ");
    if(g_lxc_list[i].status == "running"){
      tft.print(g_lxc_list[i].cpu * 100);
    }else{
      tft.print("0.00");
    }
    tft.print("% ");
    tft.print("     ");
    //tft.print("/");
    //tft.print(g_qemu_list[i].mem / 1024.0 / 1024.0);

    if(g_lxc_list[i].status == "running"){
      tft.fillCircle(305, y+3, 3, TFT_GREEN);
    }else{
      tft.fillCircle(305, y+3, 3, TFT_RED);
    }
     

    y += 12;
  }
}

//draw net in/out
void drawNetInOut(){

  int start_x = 6;
  int start_y = 110; //아래 라인임
  int continue_x = 0;

  int chartHeight = 20;   // 세로 높이
  int maxValue = 50000;   // 스케일 최대값
  int pointCount = 60;    // 포인트 수

  //영역을 한번 리셋해야함
  tft.fillRect(6,89,150,22, TFT_BLACK);



  int total_net_list = ARRAY_SIZE(net_list);
  for (int i = 0; i < total_net_list; i++) {
    int value = net_list[i].netin;  // 혹은 netout
    // y좌표 반전: 값이 클수록 위로
    int y = start_y - (value * chartHeight / maxValue);
    int x = start_x + i;
    continue_x = x;
    if(y < 90){
      y = 90;
    }

    // 세로선으로 스파크라인
    tft.drawLine(x, start_y, x, y, TFT_YELLOW);
  }

  //그래프 테두리
  tft.drawLine(start_x-1, 89, continue_x, 89, TFT_WHITE); // 위
  tft.drawLine(start_x-1, 89, start_x-1,start_y+1, TFT_WHITE); // 좌
  tft.drawLine(continue_x, 89, continue_x, start_y+1, TFT_WHITE); // 우
  tft.drawLine(start_x-1, start_y+1, continue_x, start_y+1, TFT_WHITE); //하


  start_x = continue_x + 15;

  tft.setCursor(6, 79);
  tft.print("NET IN");

  for (int i = 0; i < total_net_list; i++) {
    int value = net_list[i].netout;  // 혹은 netout
    // y좌표 반전: 값이 클수록 위로
    int y = start_y - (value * chartHeight / maxValue);
    int x = start_x + i;
    continue_x = x;
    if(y < 90){
      y = 90;
    }

    // 세로선으로 스파크라인
    tft.drawLine(x, start_y, x, y, TFT_YELLOW);
  }

  //그래프 테두리
  tft.drawLine(start_x-1, 89, continue_x, 89, TFT_WHITE); // 위
  tft.drawLine(start_x-1, 89, start_x-1,start_y+1, TFT_WHITE); // 좌
  tft.drawLine(continue_x, 89, continue_x, start_y+1, TFT_WHITE); // 우
  tft.drawLine(start_x-1, start_y+1, continue_x, start_y+1, TFT_WHITE); //하



  tft.setCursor(80, 79);
  tft.print("NET OUT");

}


void drawLayoutLine(){

  tft.fillRect(0, 0, tft.width(), tft.height(), TFT_BLACK); //전체 배경
  tft.fillRect(0, 0, tft.width(), 32, TFT_BLUE); //상단 배경


  tft.drawLine(0,32,tft.width(),32,TFT_WHITE); //상단줄

  tft.setTextSize(2);
  tft.setTextColor(TFT_WHITE, TFT_BLUE);  // 배경색 포함 덮어쓰기
  tft.setCursor(6, 10);
  tft.printf("CYD Proxmox Monitor");


  int mid_y = 116;  // 중단 시작 위치(나중에 여기만 조정하면됨) //76

  tft.fillRect(0, mid_y, tft.width(), 21, TFT_BLUE); //중단 배경
  tft.drawLine(0,mid_y,tft.width(),mid_y,TFT_WHITE); //중간줄 상단
  
  tft.setTextSize(1);
  tft.setCursor(70, mid_y+8);
  tft.printf("QEMU");
  
  tft.setCursor(230, mid_y+8);
  tft.printf("LXC");

  tft.drawLine(0,mid_y+21,tft.width(),mid_y+21,TFT_WHITE); //중간줄2 하단

  tft.drawLine(tft.width()/2,mid_y,tft.width()/2,tft.height(),TFT_WHITE); //세로줄


  tft.drawRect(0, 0, tft.width(), tft.height(), TFT_WHITE); //틀 전체 외곽

  
}

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  showMessage("Loading SD config...");
  if (!loadConfig()) { showMessage(configError.c_str()); return; }
  configReady = true;
  showMessage("Connecting Wi-Fi...");
  if (!connectWifi()) { showMessage("Wi-Fi failed. Retrying..."); return; }
  drawLayoutLine();
}

void loop() {
  if (!configReady) { delay(100); return; }
  if (WiFi.status() != WL_CONNECTED) {
    showMessage("Wi-Fi disconnected. Retrying...");
    if (connectWifi()) drawLayoutLine();
    else delay(1000);
    return;
  }
  static unsigned long lastRequest = 0;
  static unsigned long last60sRequest = 0;

  if (millis() - lastRequest > config.refreshMs) {
    fnGetProxmoxStatus();

    fnGetProxmoxQEMUStatus();
    fnGetProxmoxLXCStatus();
    
    lastRequest = millis();

    fnDrawScreen();
    drawQemuList();
    drawLXCList();
  }

   // 60초 주기 추가 호출
  if (last60sRequest == 0 || millis() - last60sRequest > 60000) {
    fnGetProxmoxRRDStatus();  // 60초마다 추가 호출
    last60sRequest = millis();

    drawNetInOut();
  }
  
  delay(10);
}
