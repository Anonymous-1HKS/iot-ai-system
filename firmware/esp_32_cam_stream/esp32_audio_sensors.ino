#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_SHT31.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> // Nhớ cài thư viện ArduinoJson trong Manage Libraries

// --- THÔNG TIN MẠNG & SERVER ---
const char* ssid = "Meo Map 2";
const char* password = "Vinasiam2011";
// Thay bằng IP máy tính của bạn (Mở CMD gõ ipconfig để xem IPv4)
const char* serverName = "http://192.168.68.107:8000/api/sensors";

// --- CẤU HÌNH CHÂN ---
#define I2C_SDA 22
xoodefine I2C_SCL 21
#define DIGITAL_SENSOR_PIN 23

LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_SHT31 sht3x = Adafruit_SHT31();
Adafruit_MPU6050 mpu;

unsigned long lastSendTime = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  pinMode(DIGITAL_SENSOR_PIN, INPUT);

  lcd.init(); lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Connecting WiFi");

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  lcd.clear(); lcd.print("WiFi Connected!");
  delay(1000);

  sht3x.begin(0x44);
  mpu.begin();
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  lcd.clear();
}

void loop() {
  // Gửi dữ liệu mỗi 5 giây
  if(millis() - lastSendTime > 5000) {
    if(WiFi.status() == WL_CONNECTED) {
      // Đọc cảm biến
      float t = sht3x.readTemperature();
      float h = sht3x.readHumidity();
      sensors_event_t a, g, temp_mpu;
      mpu.getEvent(&a, &g, &temp_mpu);
      int rain_val = digitalRead(DIGITAL_SENSOR_PIN);
      String rain_status = (rain_val == HIGH) ? "Khô ráo" : "Đang mưa";

      // Tạo JSON
      StaticJsonDocument<200> doc;
      doc["temperature"] = isnan(t) ? 0 : t;
      doc["humidity"] = isnan(h) ? 0 : h;
      doc["accel_x"] = a.acceleration.x;
      doc["rain_status"] = rain_status;
      String requestBody;
      serializeJson(doc, requestBody);

      // Gửi HTTP POST
      HTTPClient http;
      http.begin(serverName);
      http.addHeader("Content-Type", "application/json");
      int httpResponseCode = http.POST(requestBody);

      Serial.print("HTTP Code: "); Serial.println(httpResponseCode);
      http.end();

      // Hiện LCD
      lcd.setCursor(0, 0); lcd.print("T:"); lcd.print(t, 1); lcd.print("C H:"); lcd.print(h, 0); lcd.print("%");
      lcd.setCursor(0, 1); lcd.print("Rain:"); lcd.print(rain_val == HIGH ? "No " : "Yes");
    }
    lastSendTime = millis();
  }
}