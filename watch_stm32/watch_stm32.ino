#include <SPI.h>
#include "oledfont.h"  // 字库文件
#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Ticker.h>
#include "config.h"
#include "display.h"
#include "time_manager.h"
#include "alarm.h"
#include "udp_comm.h"
#include "ui.h"
#include "message.h"
// ==================== 全局对象 ====================
WiFiUDP timeUdp;                                                            // 同步时间的Udp对象
NTPClient timeClient(timeUdp, NTP_SERVER, TIMEZONE_OFFSET, SYNC_INTERVAL);  // NTP客户端（Udp对象，NTP目标服务器域名，时区偏移量，同步间隔）
Ticker onSecondTimer;                                                       // 定时器1
Ticker beepTicker;                                                          // 定时器2，控制BB机接收到消息时响铃通知
volatile uint8_t buzzerFlip = 0;                                            // 控制蜂鸣器翻转，在定时器1中每秒翻转一次
unsigned long lastSyncTime = 0;                                             // 上次同步时间
volatile bool beepActive = false;                                           // BB机响铃是否激活
volatile uint8_t beepStep = 0;                                              // 0: idle, 1: on, 2: off, 3: on, 4: off
// ==================== WiFi 凭证定义 ====================
const char* WIFI_SSID = "testttt";             // 所连wifi服务集标识符（名称）
const char* WIFI_PASSWORD = "12345678";        // 所连wifi密码
const long TIMEZONE_OFFSET = 8 * 3600;         // 时区偏移量
const char* NTP_SERVER = "ntp.aliyun.com";     // NTP目标服务器域名
const unsigned long SYNC_INTERVAL = 86400000;  // 同步间隔，24小时
unsigned int read_Port = 41001;                // BB机Udp接收消息端口
unsigned int send_Port = 41002;                // BB机Udp发送消息端口

// ==================== 函数声明 ====================
void connectToWiFi();      // 尝试连接WIFI
void onSecondTick();       // 定时器1回调函数
void beepTimerCallback();  // 定时器2回调函数
void BBNotice();           // 调用时触发两次响铃
// ==================== 中断服务函数 ====================
// 实现中断按键，标志按下选择键
void ICACHE_RAM_ATTR onSelectKeyPressed() {
  selectRequest = true;  // 标志按下选择键
}
// 实现中断按键，标志按下确定键
void ICACHE_RAM_ATTR onConfirmKeyPressed() {
  confirmRequest = true;  // 标志按下确定键
}

// ==================== 定时器回调 ====================
// 每秒定时器回调：更新时间、刷新标志、翻转蜂鸣器、检查闹钟
void onSecondTick() {
  updateDateTime();          // 每秒更新一次本地日期时间
  timeChanged = true;        // 标志时间已更新，需要刷新时间显示
  buzzerFlip = ~buzzerFlip;  // 每秒翻转蜂鸣器
  // 检查闹钟是否已启用，且当前时间（时、分）与闹钟设定时间是否匹配
  if (alarmSet && (alarmHour == hour) && (alarmMinute == minute)) {
    alarmRinging = true;  // 标志闹钟响起
  } else {
    alarmRinging = false;  // 标志闹钟关闭
  }
}
// 定时器回调函数：实现 BB 机收到消息时的“滴-滴”两声短促提示（每100ms触发一次，共4个阶段）
void beepTimerCallback() {
  if (!beepActive) return;
  // 蜂鸣器响铃分4个阶段：1开、2关、3开、4关，产生“滴-滴”两声短促提示音
  switch (beepStep) {
    case 1: digitalWrite(buzzer, LOW); break;   // 第1阶段：开蜂鸣器（低电平有效）
    case 2: digitalWrite(buzzer, HIGH); break;  // 第2阶段：关蜂鸣器
    case 3: digitalWrite(buzzer, LOW); break;   // 第3阶段：再次开
    case 4: digitalWrite(buzzer, HIGH); break;  // 第4阶段：再次关
  }
  beepStep++;  // 切换响铃阶段（1->2->3->4)
  // 切换出响铃的四个阶段后结束响铃任务并停止定时器
  if (beepStep > 4) {
    beepActive = false;   // 清除提示音激活标志
    beepTicker.detach();  // 停止定时器
  }
}
// 初始化响铃状态，调用定时器触发“滴-滴”两声短促提示
void BBNotice() {
  if (!beepActive) {
    beepStep = 1;                                  // 将响铃状态切换为第1阶段：打开蜂鸣器
    beepActive = true;                             // 设置提示音激活标志
    beepTicker.attach_ms(100, beepTimerCallback);  // 每 100ms 触发一次
  }
}
// ==================== WiFi连接 ====================
// 尝试连接WIFI直到连接成功，并在串口更新当前连接状态
void connectToWiFi() {
  OLED_ShowString(0, 0, "Connecting WiFi.", 16);  // OLED屏幕输出
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);           // 根据配置的wifi服务集标识符和wifi密码尝试连接网络
  // 连接成功前阻塞
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

// ==================== setup ====================
void setup() {
  Serial.begin(115200, SERIAL_8N1);                  // 设置串口波特率为115200Baud
  Serial.println("                ");    // 清除串口初始化乱码内容
  pinMode(buzzer, OUTPUT);               // 配置蜂鸣器为推挽输出
  pinMode(selectButton, INPUT_PULLUP);   // 配置选择按钮为上拉输入
  pinMode(confirmButton, INPUT_PULLUP);  // 配置确认按钮为上拉输入
  digitalWrite(buzzer, 1);               // 初始化蜂鸣器为关闭状态，避免上电后意外鸣叫
  messageUdp.begin(read_Port);           // 初始化Udp并绑定监听端口，开始接受BB机消息
  message_reset();                       // 初始化清除BB机历史消息列表

  // 初始化OLED引脚及SPI
  pinMode(scl, OUTPUT);                 // 配置 OLED SCL（时钟）为推挽输出
  pinMode(sda, OUTPUT);                 // 配置 OLED SDA（数据）为推挽输出
  pinMode(res, OUTPUT);                 // 配置 OLED RES（复位）为推挽输出
  pinMode(dc, OUTPUT);                  // 配置 OLED DC（数据/命令）为推挽输出
  pinMode(cs, OUTPUT);                  // 配置 OLED CS（片选）为推挽输出
  SPI.begin();                          // 启动SPI总线，初始化相关寄存器（默认主模式）
  SPI.setBitOrder(MSBFIRST);            // 设置数据传输时“高位先出”（Most Significant Bit First），OLED通常要求此格式
  SPI.setDataMode(SPI_MODE0);           // 设置SPI为模式0：时钟空闲低电平，上升沿采样数据（CPOL=0, CPHA=0），与 SSD1306 等控制器兼容
  SPI.setClockDivider(SPI_CLOCK_DIV4);  // 设置SPI时钟分频器：将系统时钟（80MHz)除以4->得到在OLED的支持范围内的20MHz的SCL频率
  OLED_Init();                          // 初始化OLED屏幕

  connectToWiFi();  // 阻塞，连接WIFI

  // 初始化NTP并同步时间
  timeClient.begin();  // 初始化NTP客户端（初始化Udp对象）
  OLED_ShowString(0, 2, "Syncing Time...", 16);
  // 循环发送NTP请求，直到成功获取时间（阻塞等待）
  while (!timeClient.update()) {
    timeClient.forceUpdate();  // 强制立刻重新发送请求（忽略默认更新间隔）
    delay(50);
  }
  syncFromNTP();  // 向NTP客户端发送时间请求，更新本地时间变量

  OLED_Clear();  // 初始清屏
  // 配置选择按键为下降沿触发的中断，并绑定中断服务函数 onSelectKeyPressed
  attachInterrupt(digitalPinToInterrupt(selectButton), onSelectKeyPressed, FALLING);
  // 配置确定按键为下降沿触发的中断，并绑定中断服务函数 onConfirmKeyPressed
  attachInterrupt(digitalPinToInterrupt(confirmButton), onConfirmKeyPressed, FALLING);
}

// ==================== loop ====================
void loop() {
  // 非BB机信息页面时，执行无断网重连的网络维护。该过程接收UDP消息，采用非阻塞方式以保证主循环运行。
  if (page != PAGE_BB_MESSAGE) {
    maintainConnectionWithoutDisconnect();
  }
  // 闹钟激活时，按每秒一次的控制信号驱动蜂鸣器
  if (alarmRinging) {
    digitalWrite(buzzer, buzzerFlip);
  }

  // 定期NTP同步
  unsigned long now = millis();  // 获取当前时间（毫秒）
  // 仅在初始页面时，每24小时同步一次网络时间
  if (page == PAGE_TIME && now - lastSyncTime >= SYNC_INTERVAL) {
    if (timeClient.update()) {
      syncFromNTP();  // 向NTP客户端发送时间请求，更新本地时间变量
      Serial.println("NTP sync OK");
    } else {
      Serial.println("NTP sync failed, using local time");
    }
    lastSyncTime = now;  // 更新上次同步的时间，为下次同步做准备
  }

  handleUI();  // 处理UI界面
}