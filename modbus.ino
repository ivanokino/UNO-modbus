#include "config.h"
#include "src/headers.h"
void setup() { Serial.begin(BAUDRATE);
pinMode(LED_BUILTIN, OUTPUT);
digitalWrite(LED_BUILTIN, LOW);
}

u8 shim_regs[20] = {0};

byte buffer[256] = {0};

unsigned long serial_byte_counter = 0;
unsigned long serial_last_pack = 0;
void loop() {

  parse_into_arr(buffer);

  if (millis() - serial_last_pack >= 4) {
    if (serial_byte_counter >= 2 &&
        make_checksum(buffer, serial_byte_counter - 2) ==
            *(u16 *)(buffer + serial_byte_counter - 2)) {

      struct packet *packet = (struct packet *)buffer;
      if (packet->slave_id == SLAVEID) {
        parse_packet(packet, serial_byte_counter);
      }
    }
    serial_byte_counter = 0;
  }
}
