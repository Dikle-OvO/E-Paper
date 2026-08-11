#include "eink_serial.h"

// 静态成员初始化
Epd*   EinkSerial::_epd        = nullptr;
Paint* EinkSerial::_paintBlack = nullptr;
Paint* EinkSerial::_paintRed   = nullptr;
int    EinkSerial::_bufSize    = 15000;
unsigned char* EinkSerial::_rxBuffer = nullptr;

void EinkSerial::begin(Epd* epd, Paint* paintBlack, Paint* paintRed, int bufSize) {
    _epd        = epd;
    _paintBlack = paintBlack;
    _paintRed   = paintRed;
    _bufSize    = bufSize;

    if (_rxBuffer) delete[] _rxBuffer;
    _rxBuffer = new unsigned char[_bufSize];

    // 初始清屏
    _paintBlack->Clear(1);
    _paintRed->Clear(0);

    Serial.println("Ready");
    Serial.flush();
}

void EinkSerial::loop() {
    if (!Serial.available()) return;

    String header = Serial.readStringUntil(':');
    header.trim();

    if (header == "DRAWB") {
        handleDrawChannel(0);  // 黑色通道
    } else if (header == "DRAWR") {
        handleDrawChannel(1);  // 红色通道
    } else if (header == "CLEAR") {
        _paintBlack->Clear(1);
        _paintRed->Clear(0);
        Serial.println("Done!");
        Serial.flush();
    } else if (header == "SHOW") {
        _epd->Init();
        _epd->DisplayFrame(_paintBlack->GetImage(), _paintRed->GetImage());
        Serial.println("Done!");
        Serial.flush();
    } else if (header.length() > 0) {
        Serial.print("ERR:Unknown:");
        Serial.println(header);
        Serial.flush();
    }
}

void EinkSerial::handleDrawChannel(int channel) {
    // 解析四个参数: x,y,w,h (格式: 0,0,400,300:)
    Serial.setTimeout(2000);
    int x = Serial.parseInt(); Serial.read();
    int y = Serial.parseInt(); Serial.read();
    int w = Serial.parseInt(); Serial.read();
    int h = Serial.parseInt(); Serial.read();

    int byteWidth     = (w + 7) / 8;
    int expectedBytes = byteWidth * h;

    if (expectedBytes > _bufSize) {
        Serial.print("ERROR:Too large:");
        Serial.println(expectedBytes);
        Serial.flush();
        while (Serial.available()) Serial.read();
        return;
    }

    // 回复 PC 准备接收
    Serial.print("READY:");
    Serial.println(expectedBytes);
    Serial.flush();

    // 阻塞读取二进制数据
    Serial.setTimeout(20000);
    int receivedBytes = Serial.readBytes(_rxBuffer, expectedBytes);
    Serial.setTimeout(1000);

    if (receivedBytes != expectedBytes) {
        Serial.print("ERROR:Got ");
        Serial.print(receivedBytes);
        Serial.print("/");
        Serial.println(expectedBytes);
        Serial.flush();
        return;
    }

    // 画到对应通道
    // IF_INVERT_COLOR=1:
    //   黑色通道 colored=0 → bit置位=黑色
    //   红色通道 colored=1 → bit置位=红色
    if (channel == 1) {
        _paintRed->DrawImage(x, y, w, h, _rxBuffer, 1);
    } else {
        _paintBlack->DrawImage(x, y, w, h, _rxBuffer, 0);
    }

    Serial.println("Done!");
    Serial.flush();
}
