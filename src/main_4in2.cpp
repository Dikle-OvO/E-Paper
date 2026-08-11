#include <Arduino.h>
#include "epd4in2b_V2.h"
#include "epdpaint.h"
#include "eink_serial.h"

// ================== 全局对象 ==================
unsigned char imageBlack[15000];
unsigned char imageRed[15000];

Epd epd;
Paint paintBlack(imageBlack, EPD_WIDTH, EPD_HEIGHT);
Paint paintRed(imageRed, EPD_WIDTH, EPD_HEIGHT);

// ================== 主程序 ==================

void setup() {
    Serial.begin(115200);

    if (epd.Init() != 0) {
        Serial.println("e-Paper init failed");
        return;
    }

    // 串口传图模式: 不开机刷屏 (避免 DisplayFrame 阻塞导致串口命令无法响应)
    paintBlack.Clear(1);
    paintRed.Clear(0);

    // 初始化串口传图模块
    EinkSerial::begin(&epd, &paintBlack, &paintRed);
}

void loop() {
    EinkSerial::loop();
}
