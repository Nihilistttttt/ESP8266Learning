int button = 0;   // GPIO0 (FLASH)
int led = 2;      // GPIO2 板载 LED
int brightness = 0;
int fadeDirection = 1;  // 1=渐亮, -1=渐灭
bool buttonPressed = false;

void setup() {
  pinMode(button, INPUT_PULLUP);
  pinMode(led, OUTPUT);
  analogWrite(led, 0);
}

void loop() {
  // 检测按钮按下（下降沿触发）
  if (digitalRead(button) == LOW) {
    buttonPressed = true;
    digitalWrite(led, 0);  // 最亮
  } else {
    if (buttonPressed) {
      buttonPressed = false;
      // 释放后恢复渐变，从当前亮度开始（可选）
    }
  }

  if (!buttonPressed) {
    // 呼吸灯效果（非阻塞）
    brightness += fadeDirection;
    analogWrite(led, brightness);
    
    if (brightness >= 1023) fadeDirection = -1;
    if (brightness <= 0) fadeDirection = 1;
    
    delay(5);  // 控制渐变速度，仍会阻塞，但可改用 millis()
  }
}