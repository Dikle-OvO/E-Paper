#ifndef EINK_SERIAL_H
#define EINK_SERIAL_H

#include <Arduino.h>
#include "epd4in2b_V2.h"
#include "epdpaint.h"

// 串口传图协议封装 (单色模式)
// 协议指令:
//   DRAW:x,y,w,h:  → 清屏 → 接收二进制 → 画到黑色通道 → 刷新 → Done!
class EinkSerial {
public:
    static void begin(Epd* epd, Paint* paintBlack, Paint* paintRed,
                      int bufSize = 15000);
    static void loop();

private:
    static Epd*   _epd;
    static Paint* _paintBlack;
    static Paint* _paintRed;
    static int    _bufSize;
    static unsigned char* _rxBuffer;

    static void handleDraw();
};

#endif
