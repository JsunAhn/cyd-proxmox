#pragma once
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <SD.h>
#include <time.h>

struct AppConfig {
  String ssid, password, baseUrl, node, token, ca;
  bool insecure = false;
  uint32_t refreshMs = 5000;
};
AppConfig config;
String configError;
bool configReady = false;
SPIClass sdSPI(VSPI);  // CYD SD: VSPI; TFT_eSPI must use HSPI.

bool configFail(const char* message) {
  configError = message;
  Serial.println(message);  // Fixed messages only: never print configuration.
  return false;
}

bool loadConfig() {
  sdSPI.begin(18, 19, 23, 5);
  if (!SD.begin(5, sdSPI, 4000000) || SD.cardType() == CARD_NONE)
    return configFail("SD missing / mount failed");
  File file = SD.open("/config.json", FILE_READ);
  if (!file || file.isDirectory()) return configFail("Missing /config.json");
  if (file.size() == 0 || file.size() > 8192) { file.close(); return configFail("Config size invalid"); }
  DynamicJsonDocument doc(12288);
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  if (error) return configFail("Invalid config JSON");
  if (!doc["wifi"]["ssid"].is<const char*>() ||
      !doc["wifi"]["password"].is<const char*>() ||
      !doc["proxmox"]["base_url"].is<const char*>() ||
      !doc["proxmox"]["node"].is<const char*>() ||
      !doc["proxmox"]["token_id"].is<const char*>() ||
      !doc["proxmox"]["token_secret"].is<const char*>())
    return configFail("Missing / invalid config fields");
  config.ssid = doc["wifi"]["ssid"].as<String>();
  config.password = doc["wifi"]["password"].as<String>();
  config.baseUrl = doc["proxmox"]["base_url"].as<String>();
  config.node = doc["proxmox"]["node"].as<String>();
  String id = doc["proxmox"]["token_id"].as<String>();
  String secret = doc["proxmox"]["token_secret"].as<String>();
  if (!config.ssid.length() || config.ssid.length() > 32 ||
      !config.baseUrl.startsWith("https://") || config.baseUrl.length() <= 8 ||
      !config.node.length() || id.indexOf('@') < 1 || id.indexOf('!') < 1 || !secret.length())
    return configFail("Invalid Wi-Fi / Proxmox fields");
  for (size_t i=0; i<config.node.length(); ++i) {
    char c=config.node[i];
    if (!isalnum((unsigned char)c) && c!='-' && c!='_' && c!='.')
      return configFail("Invalid Proxmox node name");
  }
  if (id.indexOf('\r') >= 0 || id.indexOf('\n') >= 0 ||
      secret.indexOf('\r') >= 0 || secret.indexOf('\n') >= 0)
    return configFail("Invalid token characters");
  while (config.baseUrl.endsWith("/")) config.baseUrl.remove(config.baseUrl.length()-1);
  config.token = "PVEAPIToken=" + id + "=" + secret;
  if (!doc["tls"]["insecure"].isNull() && !doc["tls"]["insecure"].is<bool>())
    return configFail("tls.insecure must be boolean");
  config.insecure = doc["tls"]["insecure"] | false;
  if (!doc["refresh_seconds"].isNull()) {
    if (!doc["refresh_seconds"].is<unsigned int>()) return configFail("Invalid refresh_seconds");
    unsigned int seconds = doc["refresh_seconds"];
    if (seconds < 2 || seconds > 3600) return configFail("refresh_seconds: 2..3600");
    config.refreshMs = seconds * 1000UL;
  }
  if (!config.insecure) {
    File ca = SD.open("/proxmox-ca.pem", FILE_READ);
    if (!ca || ca.isDirectory() || ca.size()==0 || ca.size()>8192)
      return configFail("Missing / invalid proxmox-ca.pem");
    config.ca = ca.readString();
    ca.close();
    if (config.ca.indexOf("-----BEGIN CERTIFICATE-----") < 0)
      return configFail("Invalid CA PEM");
    configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
  } else Serial.println("WARNING: TLS verification disabled by SD config");
  return true;
}

String nodeUrl(const char* suffix) {
  return config.baseUrl + "/api2/json/nodes/" + config.node + suffix;
}

bool configureTls(WiFiClientSecure& client) {
  if (config.insecure) client.setInsecure();
  else {
    // SNTP starts after Wi-Fi connects. Skip requests until certificate time is valid.
    if (time(nullptr) < 1700000000) { Serial.println("Waiting for NTP time"); return false; }
    client.setCACert(config.ca.c_str());
  }
  return true;
}
