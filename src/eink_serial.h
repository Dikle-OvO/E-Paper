#ifndef EINK_SERIAL_H
#define EINK_SERIAL_H

#include <Arduino.h>
#include "epd4in2b_V2.h"
#include "epdpaint.h"

// 串口传图协议封装 (双色屏)
// 协议指令:
//   DRAWB:x,y,w,h:  → 向黑色通道画图 (不清屏, 不刷新)
//   DRAWR:x,y,w,h:  → 向红色通道画图 (不清屏, 不刷新)
//   CLEAR:          → 清空黑+红缓冲
//   SHOW:           → 刷新屏幕显示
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

    static void handleDrawChannel(int channel);
};

#endif
