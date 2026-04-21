#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <Ticker.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>

// -------------------- 配置 --------------------
const char *WIFI_SSID = "testttt";
const char *WIFI_PASSWORD = "12345678";

const long TIMEZONE_OFFSET = 8 * 3600;  // 东八区（UTC+8）
const char *NTP_SERVER = "ntp.aliyun.com";
const unsigned long SYNC_INTERVAL = 3600000;  // 1小时主动同步一次

unsigned int read_Port = 41001;  // 接收外部 UDP 消息的端口
unsigned int send_Port = 41002;  // 广播端口

// 帧定界符
#define FRAME_HEAD 0xAA
#define FRAME_PRE_TAIL 0x0D  // '\r'
#define FRAME_POS_TAIL 0x0A  // '\n'

// 命令类型
typedef enum {
  CMD_TIME = 0x01,
  CMD_MSG = 0x02,
  CMD_WEATHER = 0x03,
  CMD_CMD = 0x04,
  CMD_NULL = 0x05
} CmdType;

#define CMD_PREFIX_LEN 1
#define RX_BUF_SIZE 512

// -------------------- 全局对象 --------------------
WiFiUDP timeUdp;
NTPClient timeClient(timeUdp, NTP_SERVER, TIMEZONE_OFFSET, SYNC_INTERVAL);
WiFiUDP messageUdp;

// 本地维护的时间戳（UTC 秒数），由定时器每秒递增
volatile uint32_t local_utc_timestamp = 0;
volatile bool timestamp_valid = false;  // 是否已同步过有效时间
Ticker ticker;

// 帧解析状态机
typedef enum { WAIT_HEADER,
               IN_PAYLOAD,
               WAIT_CR
} FrameState;
FrameState frameState = WAIT_HEADER;
uint8_t PayloadData[RX_BUF_SIZE];
uint16_t PayloadLen = 0;

// 天气相关
bool needGetWeather = false;  // 主循环中请求天气的标志
unsigned long lastWeatherTime = 0;
const unsigned long WEATHER_INTERVAL = 1800000;  // 30 分钟 = 1800000 毫秒

// 心知天气 API 配置
const char *WEATHER_HOST = "api.seniverse.com";
const int WEATHER_PORT = 80;
const char *WEATHER_KEY = "SygFAgMgXp6d9SnQj";  // 替换为你的私钥
const char *WEATHER_LOCATION = "nanjing";       // 南京
const char *WEATHER_UNIT = "c";

// -------------------- 函数声明 --------------------
void connectToWiFi(void);
void syncWithNTP(void);
void onTimerTick(void);
String Read_Udp(void);
void Udp_Handler(String data);
void Handle_Time(uint8_t *Content, uint16_t Len);
void Handle_Udp_Message(uint8_t *Content, uint16_t Len);
void Handle_Command(uint8_t *Content, uint16_t Len);
void Handle_Weather(uint8_t *Content, uint16_t Len);  // 实际不会收到，但占位
void Parse_Frame(uint8_t Byte);
void requestWeather(void);  // 主动请求天气
void sendWeatherToSTM32(String weather, int temp);

// -------------------- WiFi 连接 --------------------
void connectToWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

// -------------------- 定时器回调：每秒加1 --------------------
void ICACHE_RAM_ATTR onTimerTick() {
  if (timestamp_valid) {
    local_utc_timestamp++;
  }
}

// -------------------- NTP 同步（防止时间倒退）--------------------
void syncWithNTP() {
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
    if (WiFi.status() != WL_CONNECTED) return;
  }

  bool success = false;
  for (int i = 0; i < 3; i++) {
    if (timeClient.update()) {
      success = true;
      break;
    }
    delay(500);
  }

  if (success) {
    uint32_t new_utc = timeClient.getEpochTime();
    if (!timestamp_valid || new_utc > local_utc_timestamp) {
      noInterrupts();
      local_utc_timestamp = new_utc;
      timestamp_valid = true;
      interrupts();
      Serial.printf("NTP sync OK, UTC timestamp = %u\n", local_utc_timestamp);
    } else {
      Serial.printf("NTP time (%u) not newer than local (%u), ignored\n",
                    new_utc, local_utc_timestamp);
    }
  } else {
    Serial.println("NTP sync failed, keeping local timestamp");
  }
}

// -------------------- UDP 接收 --------------------
String Read_Udp() {
  String data = "";
  int packetSize = messageUdp.parsePacket();
  if (packetSize) {
    char readData[512];
    memset(readData, 0, sizeof(readData));
    messageUdp.read(readData, sizeof(readData) - 1);
    messageUdp.flush();
    data = String(readData);
  }
  return data;
}

// -------------------- UDP 消息处理 --------------------
void Udp_Handler(String data) {
  if (data == "") return;
  Serial.println("Received UDP: " + data);
  char udpMessage[500];
  snprintf(udpMessage, sizeof(udpMessage), "%c%c%s%c%c",
           FRAME_HEAD, CMD_MSG, data.c_str(), FRAME_PRE_TAIL, FRAME_POS_TAIL);
  Serial.print(udpMessage);
}

// -------------------- 命令处理：时间同步 --------------------
void Handle_Time(uint8_t *Content, uint16_t Len) {
  if (!timestamp_valid) {
    syncWithNTP();
    if (!timestamp_valid) {
      Serial.println("No valid timestamp available");
      return;
    }
  }
  uint8_t response[8];
  uint8_t idx = 0;
  response[idx++] = FRAME_HEAD;
  response[idx++] = CMD_TIME;
  uint32_t ts = local_utc_timestamp - TIMEZONE_OFFSET;  // 已经是 UTC
  response[idx++] = (ts >> 0) & 0xFF;
  response[idx++] = (ts >> 8) & 0xFF;
  response[idx++] = (ts >> 16) & 0xFF;
  response[idx++] = (ts >> 24) & 0xFF;
  response[idx++] = FRAME_PRE_TAIL;
  response[idx++] = FRAME_POS_TAIL;
  Serial.write(response, idx);
}

// -------------------- 命令处理：UDP 消息转发（广播）--------------------
void Handle_Udp_Message(uint8_t *Content, uint16_t Len) {
  IPAddress broadcastAddr(255, 255, 255, 255);
  messageUdp.beginPacket(broadcastAddr, send_Port);
  messageUdp.write(Content, Len);
  if (!messageUdp.endPacket()) {
    Serial.println("UDP send failed");
  } else {
    Serial.println("UDP send success");
  }
}

// -------------------- 命令处理：预留 --------------------
void Handle_Command(uint8_t *Content, uint16_t Len) {
  // 可扩展其他命令
}

// -------------------- 天气请求 --------------------
void requestWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
    if (WiFi.status() != WL_CONNECTED) return;
  }

  WiFiClient client;
  if (!client.connect(WEATHER_HOST, WEATHER_PORT)) {
    Serial.println("Weather server connection failed");
    return;
  }

  // 构造请求 URL
  String reqRes = String("/v3/weather/now.json?key=") + WEATHER_KEY + "&location=" + WEATHER_LOCATION + "&language=en&unit=" + WEATHER_UNIT;
  String httpRequest = String("GET ") + reqRes + " HTTP/1.1\r\n" + "Host: " + WEATHER_HOST + "\r\n" + "Connection: close\r\n\r\n";
  client.print(httpRequest);
  Serial.println("Sending weather request...");

  // 跳过 HTTP 响应头
  bool foundHeaderEnd = false;
  while (client.connected() && !foundHeaderEnd) {
    String line = client.readStringUntil('\n');
    if (line == "\r") {
      foundHeaderEnd = true;
    }
  }
  if (!foundHeaderEnd) {
    Serial.println("Weather response header error");
    client.stop();
    return;
  }

  // 解析 JSON
  DynamicJsonDocument doc(2048);  // 2048 字节足够容纳心知天气的响应
  DeserializationError error = deserializeJson(doc, client);
  if (error) {
    Serial.print("Weather JSON parse failed: ");
    Serial.println(error.c_str());
    client.stop();
    return;
  }

  String weather = doc["results"][0]["now"]["text"].as<String>();
  int temperature = doc["results"][0]["now"]["temperature"].as<int>();
  Serial.printf("Weather: %s, Temp: %d°C\n", weather.c_str(), temperature);

  // 发送给 STM32
  sendWeatherToSTM32(weather, temperature);
  client.stop();
}

// -------------------- 发送天气数据给 STM32 --------------------
void sendWeatherToSTM32(String weather, int temp) {
  char payload[32];
  snprintf(payload, sizeof(payload), "%3d C %s", temp, weather.c_str());
  uint8_t frame[256];
  uint16_t idx = 0;
  frame[idx++] = FRAME_HEAD;
  frame[idx++] = CMD_WEATHER;
  uint16_t plen = strlen(payload);
  memcpy(frame + idx, payload, plen);
  idx += plen;
  frame[idx++] = FRAME_PRE_TAIL;
  frame[idx++] = FRAME_POS_TAIL;
  Serial.write(frame, idx);
  Serial.println("Weather data sent to STM32");
}

// -------------------- 占位函数 --------------------
void Handle_Weather(uint8_t *Content, uint16_t Len) {
  // STM32 可能会发送天气请求（预留），但本设计中 ESP8266 主动推送
}

// -------------------- 命令表 --------------------
typedef struct {
  CmdType Cmd;
  void (*handler)(uint8_t *payload, uint16_t Len);
} CmdEntry;

CmdEntry table[] = {
  { CMD_TIME, Handle_Time },
  { CMD_MSG, Handle_Udp_Message },
  { CMD_CMD, Handle_Command },
  { CMD_WEATHER, Handle_Weather },
  { CMD_NULL, NULL }
};

// -------------------- 串口帧解析 --------------------
void Parse_Frame(uint8_t Byte) {
  switch (frameState) {
    case WAIT_HEADER:
      if (Byte == FRAME_HEAD) {
        frameState = IN_PAYLOAD;
        PayloadLen = 0;
      }
      break;
    case IN_PAYLOAD:
      if (Byte == FRAME_PRE_TAIL) {
        frameState = WAIT_CR;
        break;
      }
      if (PayloadLen < RX_BUF_SIZE) {
        PayloadData[PayloadLen++] = Byte;
      } else {
        frameState = WAIT_HEADER;
      }
      break;
    case WAIT_CR:
      if (Byte == FRAME_POS_TAIL) {
        if (PayloadLen >= CMD_PREFIX_LEN) {
          uint8_t cmd = PayloadData[0];
          for (uint8_t i = 0; table[i].handler != NULL; i++) {
            if (cmd == table[i].Cmd) {
              table[i].handler(PayloadData + CMD_PREFIX_LEN,
                               PayloadLen - CMD_PREFIX_LEN);
              break;
            }
          }
        }
      }
      PayloadLen = 0;
      frameState = WAIT_HEADER;
      break;
  }
}

// -------------------- 初始化 --------------------
void setup() {
  Serial.begin(115200);
  Serial.println("\nESP8266 starting...");

  connectToWiFi();
  timeClient.begin();
  syncWithNTP();
  ticker.attach(1, onTimerTick);
  messageUdp.begin(read_Port);
  Serial.printf("UDP listening on port %d\n", read_Port);

  // 首次获取天气（延迟5秒，等待网络稳定）
  delay(5000);
  requestWeather();
  lastWeatherTime = millis();
}

// -------------------- 主循环 --------------------
void loop() {
  // 1. 定期主动同步 NTP（每小时）
  static unsigned long lastPeriodicSync = 0;
  if (millis() - lastPeriodicSync > SYNC_INTERVAL) {
    syncWithNTP();
    lastPeriodicSync = millis();
  }

  // 2. 定时获取天气（30分钟）
  if (millis() - lastWeatherTime > WEATHER_INTERVAL) {
    requestWeather();
    lastWeatherTime = millis();
  }

  // 3. 处理串口接收的帧
  while (Serial.available()) {
    char c = Serial.read();
    Parse_Frame((uint8_t)c);
  }

  // 4. 处理 UDP 消息
  String udpData = Read_Udp();
  if (udpData.length() > 0) {
    Udp_Handler(udpData);
  }
}