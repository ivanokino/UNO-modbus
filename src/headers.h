#pragma once
#include <Arduino.h>
void parse_into_arr(byte *buffer);
void parse_packet(struct packet *packet, long len);
u16 make_checksum(u8 *packet, long len);

struct packet {
  byte slave_id;
  byte func_code;
  byte data; // start of the data
};
