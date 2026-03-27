#include <Arduino.h>
#include <SPI.h>
#include "epd2in13_V3.h" 
#include "epdpaint.h"
#include "fonts.h" 

Epd epd;
unsigned char image[4000];   // 你的全局大画布 (全屏)
Paint paint(image, 0, 0);    // 绑定画布

unsigned char rxBuffer[4000]; // 用于接收传过来的“局部图片”的数据
// --- 颜色定义 ---
#define COLORED     0  // 黑色
#define UNCOLORED   1  // 白色

void setup() {
  Serial.begin(115200);

  epd.Init(FULL); 
  epd.Clear(); 
  
  paint.SetWidth(epd.width);
  paint.SetHeight(epd.height);
  paint.SetRotate(ROTATE_0); // 注意：ROTATE_0 是竖屏，如果你想横屏显示可以改 ROTATE_90
  
  // 2. 准备欢迎页画布
  paint.Clear(UNCOLORED); // 刷白底
  
  // 3. 绘制欢迎文字 (坐标 X, Y, 字符串, 字体, 颜色)
  // 你可以根据你的屏幕大小 (2.13寸通常是 122x250) 调整坐标让它居中一点
  paint.DrawStringAt(10, 80, "E-Ink Display", &Font12, COLORED);
  paint.DrawStringAt(10, 110, "System Ready!", &Font12, COLORED);
  paint.DrawStringAt(10, 150, "Waiting for serial...", &Font8, COLORED);

  // 4. 将欢迎页推送到墨水屏上
  epd.Display(image);
  epd.Sleep(); // 刷新完立刻休眠，保护墨水屏寿命

  // 5. 屏幕搞定后，再处理串口逻辑
  // 去掉 while (!Serial) 的死等，或者改成只等一小会儿，防止插充电宝时卡死
  int timeout = 50; 
  while (!Serial && timeout > 0) { 
    delay(100); 
    timeout--; 
  }

  Serial.println("Ready. Waiting for DRAW command...");
}

void loop() {
  if (Serial.available()) {
    // 监听指令头，例如 "DRAW:0,40,122,155:"
    String header = Serial.readStringUntil(':');
    
    if (header == "DRAW") {
      // 解析四个参数
      int x = Serial.parseInt(); Serial.read(); // 读 ','
      int y = Serial.parseInt(); Serial.read(); // 读 ','
      int w = Serial.parseInt(); Serial.read(); // 读 ','
      int h = Serial.parseInt(); Serial.read(); // 读 ':'
      
      // 计算期望接收的字节数: (w 宽度的字节数，向上取整) * h
      int byteWidth = (w % 8 == 0) ? (w / 8) : (w / 8 + 1);
      int expectedBytes = byteWidth * h;
      
      if(expectedBytes > 4000) {
        Serial.println("ERROR: Image too large for buffer!");
        return;
      }

      // memset(rxBuffer, 0, sizeof(rxBuffer));
      paint.Clear(UNCOLORED);
      // 回复 Python，表示准备好接收二进制数据了
      Serial.print("READY:");
      Serial.println(expectedBytes); 

      // 阻塞读取二进制图片数据
      Serial.setTimeout(5000);
      int receivedBytes = Serial.readBytes(rxBuffer, expectedBytes);

      if (receivedBytes == expectedBytes) {
        Serial.println("Data received. Drawing...");
        
        // 【核心】就像你原本的代码一样，将局部图片画到指定坐标！
        paint.DrawImage(x, y, w, h, rxBuffer, COLORED);
        
        // 刷新整个屏幕
        epd.Init(FULL);
        epd.Clear();
        epd.Display(image);
        epd.Sleep();
        
        Serial.println("Done!");
      } else {
        Serial.print("ERROR: Expected ");
        Serial.print(expectedBytes);
        Serial.print(" bytes, but got ");
        Serial.println(receivedBytes);
      }
    }
  }
}