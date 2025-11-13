#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MLX90640.h>

Adafruit_MLX90640 mlx;
float frame[32 * 24];

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);
  
  Wire.begin(21, 22, 400000);  // ESP32 I2C
  
  if (!mlx.begin(MLX90640_I2CADDR_DEFAULT, &Wire)) {
    Serial.println("MLX90640 not found!");
    while (1);
  }
  
  mlx.setResolution(MLX90640_ADC_18BIT);
  mlx.setRefreshRate(MLX90640_4_HZ);
  
  Serial.println("传感器就绪！");
}

void loop() {
  if (mlx.getFrame(frame) == 0) {  // 返回0表示成功
    Serial.print("FRAME_START");
    for (int i = 0; i < 768; i++) {
      Serial.print(frame[i], 1);
      if (i < 767) Serial.print(",");
    }
    Serial.println("FRAME_END");
  }
  delay(250);
}