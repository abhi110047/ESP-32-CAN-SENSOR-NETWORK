#include <Arduino.h>
#include "driver/twai.h"

#define CAN_TX GPIO_NUM_22
#define CAN_RX GPIO_NUM_21

int16_t speed = 0;
int16_t distance = 0;
int16_t acceleration = 0;

unsigned long lastPrint = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);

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

  Serial.println("CAN DASHBOARD READY");
}

void loop() {
  twai_message_t message;

  if (twai_receive(&message, pdMS_TO_TICKS(20)) == ESP_OK) {

    if (message.data_length_code >= 2) {
      int16_t value =
          ((int16_t)message.data[0] << 8) |
          message.data[1];

      if (message.identifier == 0x100) {
        speed = value;
      }

      else if (message.identifier == 0x101) {
        distance = value;
      }

      else if (message.identifier == 0x102) {
        acceleration = value;
      }
    }
  }

  if (millis() - lastPrint >= 250) {
    lastPrint = millis();

    Serial.print("SPEED: ");
    Serial.print(speed);
    Serial.print(" mph   |   DISTANCE: ");
    Serial.print(distance);
    Serial.print(" cm   |   ACCEL X: ");
    Serial.print(acceleration);
    Serial.println(" mg");
  }
}