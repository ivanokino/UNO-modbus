#include "headers.h"
#include <Arduino.h>

#define FUNC_CONTROL_REG 21
#define u8_REG_ARG1 20
#define u16_REG_ARG1 22
#define u16_REG_ARG2 23

#define PIN_MAX 19
#define REG_MAX 23
#define PIN_MIN 2

#define RET_IF_BROADCAST                                                       \
  do {                                                                         \
    if (no_resp) {                                                             \
      no_resp = false;                                                         \
      return;                                                                  \
    }                                                                          \
  } while (0)

extern byte shim_regs[20];
extern u16 tone_regs[2];
extern bool no_resp;

u16 ntohsp(const byte *addr) { return (*addr << 8) | *(addr + 1); }

static void value_error(u8 *data, struct packet *packet);
static void data_addr_error(u8 *data, struct packet *packet);
static void do_arduino_func(u16 register_addr, u16 register_value,
                            struct packet *packet);
u16 crc = 0;

void parse_packet(struct packet *packet, long len) {
  byte *data = &packet->data;

  switch (packet->func_code) {
  case 1: { // READ MULTIPLE COILS
    /*)
     * Request:
     *   data[0..1] - starting address (2 bytes)
     *   data[2..3] - quantity of coils (2 bytes)
     *
     * Response:
     *   data[0]    - byte count (quantity / 8)
     *   data[1..]  - coil status (1 bit per coil)
     */

    u16 toread_start = ntohsp(data);
    u16 toread_count = ntohsp(data + 2);

    if (toread_count == 0 || toread_count > 2000) {
      RET_IF_BROADCAST;
      value_error(data, packet);
      return;
    }

    if (toread_start + toread_count > PIN_MAX || toread_start < PIN_MIN) {
      RET_IF_BROADCAST;
      data_addr_error(data, packet);
      return;
    }

    byte curr_byte = 0;
    byte write_counter = 0;
    byte bit_counter = 0;

    for (u16 i = toread_start; i < toread_start + toread_count; i++) {
      if (digitalRead(i)) {
        curr_byte |= (1 << bit_counter);
      }
      bit_counter++;

      if (bit_counter == 8) {
        data[write_counter + 1] = curr_byte;
        bit_counter = 0;
        curr_byte = 0;
        write_counter++;
      }
    }

    if (bit_counter > 0) {
      data[write_counter + 1] = curr_byte;
      write_counter++;
    }

    RET_IF_BROADCAST;
    // Response
    data[0] = write_counter;          // byte count
    u8 total_len = write_counter + 5; // header(4) + bytecount(1) + CRC(2) - 2
    crc = make_checksum((u8 *)packet, total_len - 2); //
    memcpy(&data[write_counter + 1], &crc, 2);        // +1 for bytecount
    Serial.write((u8 *)packet, total_len);
    break;
  }

  case 2: { // READ DISCRETE INPUT
    /*)
     * Request:
     *   data[0..1] - starting address (2 bytes)
     *   data[2..3] - quantity of inputs (2 bytes)
     *
     * Response:
     *   data[0]    - byte count (quantity / 8)
     *   data[1..]  - coil status (1 bit per coil)
     */
    u16 toread_start = ntohsp(data);
    u16 toread_count = ntohsp(data + 2);

    if (toread_count == 0 || toread_count > 2000) {
      RET_IF_BROADCAST;
      value_error(data, packet);
      return;
    }

    if (toread_start + toread_count > PIN_MAX || toread_start < PIN_MIN) {
      RET_IF_BROADCAST;
      data_addr_error(data, packet);
      return;
    }

    byte curr_byte = 0;
    byte write_counter = 0;
    byte bit_counter = 0;

    for (u16 i = toread_start; i < toread_start + toread_count; i++) {
      pinMode(i, INPUT_PULLUP);
      if (!digitalRead(i)) { // ! cuz of INPUT_PULLUP mode
        curr_byte |= (1 << bit_counter);
      }
      bit_counter++;

      if (bit_counter == 8) {
        data[write_counter + 1] = curr_byte;
        bit_counter = 0;
        curr_byte = 0;
        write_counter++;
      }
    }

    if (bit_counter > 0) {
      data[write_counter + 1] = curr_byte;
      write_counter++;
    }

    RET_IF_BROADCAST;
    // Response
    data[0] = write_counter;          // byte count
    u8 total_len = write_counter + 5; // header(4) + bytecount(1) + CRC(2) - 2
    crc = make_checksum((u8 *)packet, total_len - 2); //
    memcpy(&data[write_counter + 1], &crc, 2);        // +1 for bytecount
    Serial.write((u8 *)packet, total_len);
    break;
  }

  break;
  case 5: { // WRITE SINGLE COIL
    /*
     * Request:
     *   data[0..1] - coil address (2 bytes)
     *   data[2..3] - value: 0xFF00 = ON, 0x0000 = OFF, big-endian
     *
     * Response: request echo
     */

    u16 addr = ntohsp(&packet->data);
    u16 value = ntohsp(&packet->data + 2);

    if (addr > PIN_MAX) {
      RET_IF_BROADCAST;
      data_addr_error(data, packet);
      return;
    }

    if (value == 0xFF00) {
      pinMode(addr, OUTPUT);
      digitalWrite(addr, HIGH);
    } else {
      pinMode(addr, OUTPUT);
      digitalWrite(addr, LOW);
    }

    RET_IF_BROADCAST;
    Serial.write((u8 *)packet, len);
    break;
  }

  case 15: { // WRITE MULTIPLE COILS
    /*
     * Request:
     *   data[0..1] - first coil address (2 bytes)
     *   data[2..3] - number of coils to write (2 bytes)
     *   data[4]    - byte count (1 byte)
     *   data[5..]  - coil values (packed bits)
     *
     * Response:
     *   data[0..1] - first coil address (2 bytes)
     *   data[2..3] - number of coils written (2 bytes)
     */

    u16 towrite_start = ntohsp(data);
    u16 towrite_count = ntohsp(data + 2);
    u8 data_byte_count = data[4];

    if (towrite_start + towrite_count > REG_MAX || towrite_start < 2) {
      RET_IF_BROADCAST;
      data_addr_error(data, packet);
      return;
    }

    u8 bytes_read = 0;
    u8 curr_bit = 0;

    for (u16 i = towrite_start; i < towrite_start + towrite_count; i++) {
      u8 curr_byte = data[5 + bytes_read];

      if (curr_byte & (1 << curr_bit)) {
        pinMode(i, OUTPUT);
        digitalWrite(i, 1);
      } else {
        pinMode(i, OUTPUT);
        digitalWrite(i, 0);
      }

      curr_bit++;
      if (curr_bit == 8) {
        bytes_read++;
        curr_bit = 0;
      }
    }

    RET_IF_BROADCAST;
    u16 resp_crc = make_checksum((u8 *)packet, 6); // first 6 bytes + CRC
    memcpy((u8 *)packet + 6, &resp_crc, 2);
    Serial.write((u8 *)packet, 8);
    break;
  }

  case 6: { // WRITE SINGLE REGISTER
    /*
     * Request:
     *   data[0..1] - register address (2 bytes)
     *   data[2..3] - value to write (2 bytes)
     *
     * Response: request echo
     */

    u16 register_addr = ntohsp(data);
    u16 register_value = ntohsp(data + 2);

    if (register_addr > PIN_MAX) {
      if (register_addr < 24) {
        do_arduino_func(register_addr, register_value, packet);
        return;
      }

      RET_IF_BROADCAST;
      data_addr_error((u8 *)data, packet);
      return;
    }

    if (register_value > 255) {
      RET_IF_BROADCAST;
      value_error((u8 *)data, packet);
      return;
    }

    pinMode(register_addr, OUTPUT);
    shim_regs[register_addr] = register_value;
    analogWrite(register_addr, register_value);

    RET_IF_BROADCAST;
    // Normal response (request echo)
    Serial.write((u8 *)packet, 8);
    break;
  }

  case 16: { // WRITE MULTIPLE REGISTERS
    /*
     * Request:
     *   data[0..1] - starting address (2 bytes)
     *   data[2..3] - quantity of registers (2 bytes)
     *   data[4]    - byte count (1 byte)
     *   data[5..]  - register values (2 bytes each)
     *
     * Response:
     *   data[0..1] - starting address (2 bytes)
     *   data[2..3] - quantity of registers written (2 bytes)
     */

    u16 start_addr = ntohsp(data);
    u16 reg_quantity = ntohsp(data + 2);
    u8 byte_count = data[4];
    u8 data_counter = 0;

    if (start_addr + reg_quantity > PIN_MAX || start_addr < 2) {
      RET_IF_BROADCAST;
      data_addr_error((u8 *)data, packet);
      return;
    }

    for (int i = start_addr; i < start_addr + reg_quantity;
         i++) { // checking data values before writing
      u16 current_val = ntohsp(data + 5 + data_counter * 2);
      if (current_val > 255 && i < u8_REG_ARG1) {
        RET_IF_BROADCAST;
        value_error((u8 *)data, (struct packet *)packet);
        return;
      }
      data_counter++;
    }
    data_counter = 0;

    for (int i = start_addr; i < start_addr + reg_quantity; i++) {
      u16 current_val = ntohsp(data + 5 + data_counter * 2);

      if (i > PIN_MAX &&
          i < REG_MAX) { // if master tries to write tone() u16 parameters
        switch (i) {
        case u8_REG_ARG1:
        case FUNC_CONTROL_REG:
          shim_regs[i] = current_val;
          break;
        case u16_REG_ARG1:
        case u16_REG_ARG2:
          tone_regs[i - 22] = current_val;
          break;
        }
      } else {
        pinMode(i, OUTPUT);
        shim_regs[i] = current_val;
        analogWrite(i, current_val);
      }
      data_counter++;
    }

    RET_IF_BROADCAST;
    // Normal response
    crc = make_checksum((u8 *)packet,
                        6);    // slave(1) + func(1) + addr(2) + qty(2)
    memcpy(data + 4, &crc, 2); // after start_addr(2) + quantity(2)
    Serial.write((u8 *)packet, 8);
    break;
  }
  case 4: // READ INPUT REGISTERS
  {
    /*
     * Request:
     *   data[0..1] - starting address (2 bytes)
     *   data[2..3] - quantity of registers (2 bytes)
     *
     * Response:
     *   data[0]    - byte count (1 byte)
     *   data[1..]  - register values (2 bytes each, big-endian)
     */

    u16 start_addr = ntohsp(data);
    u16 reg_quantity = ntohsp(data + 2);

    if (start_addr + reg_quantity > REG_MAX || start_addr < 2) {

      RET_IF_BROADCAST;
      data_addr_error((u8 *)data, packet);
      return;
    }

    u8 data_counter = 0;

    for (int i = start_addr; i < start_addr + reg_quantity; i++) {
      pinMode(i, INPUT);
      u16 be_reg_val = analogRead(i);
      be_reg_val = ntohsp((const byte *)&be_reg_val);
      memcpy(data + 1 + data_counter * 2, &be_reg_val, 2);
      data_counter++;
    }

    RET_IF_BROADCAST;

    // RESPONSE
    data[0] = data_counter * 2; // byte count

    crc = make_checksum((u8 *)packet, 3 + reg_quantity * 2);
    memcpy(data + reg_quantity * 2 + 1, &crc, 2);
    Serial.write((u8 *)packet, 3 + 2 + reg_quantity * 2);
    break;
  }

  case 3: { // READ HOLDING REGISTERS
    /*
     * Request:
     *   data[0..1] - starting address (2 bytes)
     *   data[2..3] - quantity of registers (2 bytes)
     *
     * Response:
     *   data[0]    - byte count (1 byte)
     *   data[1..]  - register values (2 bytes each, big-endian)
     */

    u16 start_addr = ntohsp(data);
    u16 reg_quantity = ntohsp(data + 2);

    if (start_addr + reg_quantity > REG_MAX || start_addr < 2) {

      RET_IF_BROADCAST;
      data_addr_error((u8 *)data, packet);
      return;
    }

    u8 data_counter = 0;

    for (int i = start_addr; i < start_addr + reg_quantity; i++) {
      if (i == u16_REG_ARG1 ||
          i == u16_REG_ARG2) { // if master tries to read tone() u16 parameters
        u16 be_reg_val = ntohsp((
            const byte *)(tone_regs + i - 22)); // if first reg: tone_regs +0,
                                                // else tone regs + 1 (+2 bytes)

        memcpy(data + 1 + data_counter * 2, &be_reg_val, 2);
        data_counter++;
      } else {
        u16 be_reg_val = (u16)shim_regs[i] << 8; // u8 -> u16 BE
        memcpy(data + 1 + data_counter * 2, &be_reg_val, 2);
        data_counter++;
      }
    }

    RET_IF_BROADCAST;

    // RESPONSE
    data[0] = data_counter * 2; // byte count

    crc = make_checksum((u8 *)packet, 3 + reg_quantity * 2);
    memcpy(data + reg_quantity * 2 + 1, &crc, 2);
    Serial.write((u8 *)packet, 3 + 2 + reg_quantity * 2);
    break;
  }

  default: { // ILLEGAL FUNCTION
    RET_IF_BROADCAST;
    packet->func_code |= 0x80;
    data[0] = 0x01; // exception code: illegal function
    crc = make_checksum((u8 *)packet, 3);
    memcpy(data + 1, &crc, 2);
    Serial.write((u8 *)packet, 5);
    break;
  }
  }
}

u16 make_checksum(u8 *packet, long len) {
  u16 crc = 0xFFFF;

  for (long i = 0; i < len; i++) {
    crc ^= packet[i];
    for (int bit = 0; bit < 8; bit++) {
      if (crc & 0x0001) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

// ERROR HANDLERS

static void value_error(u8 *data, struct packet *packet) {
  packet->func_code |= 0x80; // set exception bit
  data[0] = 0x03;            // exception code: illegal value
  crc = make_checksum((u8 *)packet, 3);
  memcpy(data + 1, &crc, 2);
  Serial.write((u8 *)packet, 5);
}

static void data_addr_error(u8 *data, struct packet *packet) {
  packet->func_code |= 0x80;
  data[0] = 0x02; // exception code: illegal data address
  crc = make_checksum((u8 *)packet, 3);
  memcpy(data + 1, &crc, 2);
  Serial.write((u8 *)packet, 5);
}
// only suppots tone() yet
static void do_arduino_func(u16 register_addr, u16 register_value,
                            struct packet *packet) {
  switch (register_addr) {
  case u8_REG_ARG1: // select pin for tone
    shim_regs[20] = register_value;
    if (packet->slave_id)
      Serial.write((u8 *)packet, 8);
    return;

  case FUNC_CONTROL_REG: // on or off tone
    pinMode(shim_regs[20], OUTPUT);
    if (register_value == 1)
      tone(shim_regs[20], tone_regs[0], tone_regs[1]);
    if (register_value == 0)
      noTone(shim_regs[20]);
    if (packet->slave_id)
      Serial.write((u8 *)packet, 8);
    return;

  case u16_REG_ARG1:
    tone_regs[0] = register_value; // frequency
    if (packet->slave_id)
      Serial.write((u8 *)packet, 8);
    return;

  case u16_REG_ARG2:
    tone_regs[1] = register_value; // duration
    if (packet->slave_id)
      Serial.write((u8 *)packet, 8);
    return;
  default:
    return;

    break;
  }
}
