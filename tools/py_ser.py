import serial
import time
from PIL import Image, ImageOps

# --- 配置区 ---
SERIAL_PORT = 'COM4'   # 你的串口号
BAUD_RATE = 115200
# -------------

def send_image_to_eink(img_path, x, y, target_w, target_h):
    # 1. 打开并处理图片 (自动处理 BMP/PNG/JPG)
    try:
        img = Image.open(img_path)
        
        # 强制调整图片大小为你设定的宽高
        img = img.resize((target_w, target_h), Image.Resampling.LANCZOS)
        
        img = img.convert('L')
        img = ImageOps.invert(img)

        # 将图片转为黑白1位像素 (采用 Floyd-Steinberg 抖动算法，让照片效果更好)
        # img = img.convert('1', dither=Image.FLOYDSTEINBERG)
        img = img.convert('1', dither=Image.NONE)  # 不使用抖动，保持纯黑白效果
        
        # 提取纯二进制字节流（这里的打包方式跟你的 gImage_test 一模一样）
        img_data = img.tobytes()
        
        expected_bytes = ((target_w + 7) // 8) * target_h
        if len(img_data) != expected_bytes:
            print(f"Error: 字节计算异常。生成了 {len(img_data)} 字节，期望 {expected_bytes}")
            return
            
    except Exception as e:
        print(f"图片处理失败: {e}")
        return

    # 2. 通过串口发送数据
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=2)
        time.sleep(2) # 等待 Arduino 重启
        
        # 第一步：发送坐标和尺寸指令 -> DRAW:X,Y,W,H:
        cmd = f"DRAW:{x},{y},{target_w},{target_h}:"
        print(f"发送指令: {cmd}")
        ser.write(cmd.encode('utf-8'))
        
        # 第二步：等待 Arduino 说 READY
        while True:
            resp = ser.readline().decode('utf-8', errors='ignore').strip()
            if resp:
                print(f"[Arduino] {resp}")
                if resp.startswith("READY"):
                    break
                if resp.startswith("ERROR"):
                    ser.close()
                    return
                    
        # 第三步：发送真正的图片二进制数组
        print(f"正在发送图片数据 ({len(img_data)} bytes)...")
        ser.write(img_data)
        ser.flush()
        
        # 第四步：等待完成
        while True:
            resp = ser.readline().decode('utf-8', errors='ignore').strip()
            if resp:
                print(f"[Arduino] {resp}")
                if resp == "Done!" or resp.startswith("ERROR"):
                    break
                    
        ser.close()
        print("传输结束。")
        
    except Exception as e:
        print(f"串口通讯错误: {e}")

if __name__ == '__main__':
    # 调用函数：图片路径, X起始点, Y起始点, 宽度, 高度
    # 这就是你想要的 paint.DrawImage(0, 40, 122, 155, data, COLORED)
    send_image_to_eink('1.bmp', 0, 40, 122, 155)