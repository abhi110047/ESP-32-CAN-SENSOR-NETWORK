#include <Arduino.h>
#include <Wire.h>
#include "driver/twai.h"

#define CAN_TX GPIO_NUM_22
#define CAN_RX GPIO_NUM_21

#define POT_PIN 34
#define TRIG_PIN 5
#define ECHO_PIN 18

#define MPU_SDA 19
#define MPU_SCL 23
#define MPU_ADDR 0x68

float smoothSpeed = 0;
float smoothDistance = 0;
float smoothAccel = 0;

void sendValue(uint32_t id, int16_t value) {
  twai_message_t message = {};
  message.identifier = id;
  message.data_length_code = 2;

  message.data[0] = (value >> 8) & 0xFF;
  message.data[1] = value & 0xFF;

  twai_transmit(&message, pdMS_TO_TICKS(100));
}

int readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return 255;
  }

  int distance = duration * 0.0343 / 2;

  if (distance > 255) {
    distance = 255;
  }

  return distance;
}

int16_t readAccelerationX() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 2, true);

  if (Wire.available() < 2) {
    return 0;
  }

  int16_t rawAx = (Wire.read() << 8) | Wire.read();

  return (rawAx * 1000L) / 16384;
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(POT_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Wire.begin(MPU_SDA, MPU_SCL);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission();

  twai_general_config_t g_config =
      TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX, CAN_RX, TWAI_MODE_NORMAL);

  twai_timing_config_t t_config =
      TWAI_TIMING_CONFIG_125KBITS();

  twai_filter_config_t f_config =
      TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
    Serial.println("TWAI INSTALL FAILED");
    while (1);
  }

  if (twai_start() != ESP_OK) {
    Serial.println("TWAI START FAILED");
    while (1);
  }

  Serial.println("CAN SENSOR NODE READY");
}

void loop() {
  int rawPot = analogRead(POT_PIN);

  int speed = map(rawPot, 0, 4095, 0, 120);
  int distance = readDistanceCM();
  int acceleration = readAccelerationX();

  // Simple smoothing
  smoothSpeed = 0.8 * smoothSpeed + 0.2 * speed;
  smoothDistance = 0.8 * smoothDistance + 0.2 * distance;
  smoothAccel = 0.8 * smoothAccel + 0.2 * acceleration;

  int16_t finalSpeed = round(smoothSpeed);
  int16_t finalDistance = round(smoothDistance);
  int16_t finalAccel = round(smoothAccel);

  sendValue(0x100, finalSpeed);
  sendValue(0x101, finalDistance);
  sendValue(0x102, finalAccel);

  Serial.print("Speed: ");
  Serial.print(finalSpeed);
  Serial.print(" mph | Distance: ");
  Serial.print(finalDistance);
  Serial.print(" cm | Accel X: ");
  Serial.print(finalAccel);
  Serial.println(" mg");

  delay(250);
}