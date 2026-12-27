# UNO modbus

Lightweight Modbus RTU slave implementation for Arduino. Supports coils and holding registers.

## Supported Function Codes

| Function Code | Description |
|---------------|-------------|
| `0x01` | Read Coils |
| `0x02` | Read Discrete Inputs |
| `0x03` | Read Holding Registers |
| `0x04` | Read Input Registers |
| `0x05` | Write Single Coil |
| `0x06` | Write Single Register |
| `0x0F` | Write Multiple Coils |
| `0x10` | Write Multiple Registers |
## Hardware

- Board: Arduino Uno
- Default baud rate: `9600`
- Slave ID: `1`

## Memory Map

Holding registers `0–19` map 1:1 to Arduino pins: writing `250` to holding
register `2` calls `analogWrite(2, 250)`.

| Address | Type | Count | Notes |
|---------|------|-------|-------|
| `0–19` | Coils | 20 | |
| `0–19` | Holding registers | 20 | 8-bit value → `analogWrite(pin, value)`; register address = pin |
| `20` | Holding register | 1 | `tone()` pin (8-bit value) |
| `21` | Holding register | 1 | `tone()` control: `0` = off, `1` = on |
| `22` | Holding register | 1 | `tone()` frequency, Hz (16-bit) |
| `23` | Holding register | 1 | `tone()` duration, ms (16-bit) |


## Build and Upload

use ur arduino IDE or compile using Makefile

Alternatively, use Arduino CLI:

```bash
make
arduino-cli upload -b arduino:avr:uno -p /dev/{UR PORT} .
```

## Testing

The test script uses Python and `pyserial`.

```bash
pip install pyserial
```

Run the script:

```bash
python3 ./tests/write.py
select the mode:
1-write your bytes
2-auto-test
```
