
#pragma once
#include <Arduino.h>
extern unsigned long serial_byte_counter;
extern unsigned long serial_last_pack;
void parse_into_arr(byte *buffer) {

  while (Serial.available() > 0) {
    byte data = Serial.read();
    if (serial_byte_counter < 256) {
      buffer[serial_byte_counter] = data;
      serial_byte_counter++;
      serial_last_pack = millis();
    }
  }
}
