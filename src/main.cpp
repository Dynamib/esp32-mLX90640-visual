#include <Arduino.h>
#include <Wire.h>

// 包含 SparkFun 库头文件
#include "MLX90640_I2C_Driver.h"
#include "MLX90640_API.h"

#define MLX90640_ADDRESS 0x33
static paramsMLX90640 mlx90640Params;
float frame[32 * 24];  // 768个温度值缓冲区
float emissivity = 0.95;
float ambientTemp = 25.0;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);
  
  Serial.println("ESP32 + MLX90640 初始化...");
  
  // ESP32 I2C 配置（400kHz 稳定）
  Wire.begin(21, 22, 400000);
  
  // 读取 EEPROM 参数
  uint16_t eeMLX90640[832];
  int status = MLX90640_I2CRead(MLX90640_ADDRESS, 0x2400, 832, eeMLX90640);
  if (status != 0) {
    Serial.println("EEPROM 读取失败！");
    while (1);
  }
  
  // 提取参数
  MLX90640_ExtractParameters(eeMLX90640, &mlx90640Params);
  
  // 配置传感器为棋盘模式 + 4Hz
  MLX90640_SetChessMode(MLX90640_ADDRESS);
  
  uint16_t controlReg1;
  MLX90640_I2CRead(MLX90640_ADDRESS, 0x800D, 1, &controlReg1);
  controlReg1 &= ~0x0380;  // 清除刷新率位
  controlReg1 |= 0x0100;   // 设置为 4Hz
  MLX90640_I2CWrite(MLX90640_ADDRESS, 0x800D, controlReg1);
  
  delay(100);
  Serial.println("传感器就绪！等待Processing连接...");
}

void loop() {
  static uint8_t page = 0;
  uint16_t mlx90640Frame[834];  // 子页数据缓冲区（832+2 CRC）
  
  // 读取当前子页
  MLX90640_I2CWrite(MLX90640_ADDRESS, 0x8000, page);
  MLX90640_I2CRead(MLX90640_ADDRESS, 0x0400, 834, mlx90640Frame);
  
  // 计算温度（必须提供5个参数）
  MLX90640_CalculateTo(mlx90640Frame, &mlx90640Params, emissivity, ambientTemp, frame);
  
  // 当读取到第1页时，发送完整帧数据
  if (page == 1) {
    Serial.print("FRAME_START");
    for (int i = 0; i < 768; i++) {
      Serial.print(frame[i], 1);  // 保留1位小数
      if (i < 767) Serial.print(",");
    }
    Serial.println("FRAME_END");
  }
  
  page ^= 1;  // 切换子页（0→1→0→1...）
  delay(125);  // 保证4Hz（125ms×2页=250ms）
}