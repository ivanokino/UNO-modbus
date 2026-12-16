#include "config.h"
#include "src/headers.h"
void setup() {
  Serial.begin(BAUDRATE);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
}
unsigned long interval = (BAUDRATE > 19200) ? 1750UL : (38500000UL / BAUDRATE);

u8 shim_regs[20] = {0};

byte buffer[256] = {0};
bool no_resp = false;
unsigned long serial_byte_counter = 0;
unsigned long serial_last_pack = 0;
void loop() {

  parse_into_arr(buffer);

  if (micros() - serial_last_pack >= interval) {
    if (serial_byte_counter >= 2 &&
        make_checksum(buffer, serial_byte_counter - 2) ==
            *(u16 *)(buffer + serial_byte_counter - 2)) {

      struct packet *packet = (struct packet *)buffer;
      if (packet->slave_id == SLAVEID || packet->slave_id == 0) {
        if (packet->slave_id == 0)
          no_resp = true;
        parse_packet(packet, serial_byte_counter);
      }
    }
    serial_byte_counter = 0;
  }
}
