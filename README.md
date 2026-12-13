# UNO modbus

Lightweight Modbus RTU slave implementation for Arduino. Supports coils and holding registers.

## Supported Function Codes

| Function Code | Description |
|---------------|-------------|
| `0x01` | Read Coils |
| `0x03` | Read Holding Registers |
| `0x05` | Write Single Coil |
| `0x06` | Write Single Register |
| `0x0F` | Write Multiple Coils |
| `0x10` | Write Multiple Registers |

## Hardware

- Board: Arduino Uno
- Interface: Serial
- Default baud rate: `9600`
- Slave ID: `1`

## Memory Map
1 to 1 mapping: 
Writing a value of `250` to holding register `2` calls:


```cpp
 analogWrite(2, 250)
```

| Address Range | Type |  
|---------------|------|
| `0–19` | Coils | 20 |
| `0–19` | Holding Registers |

## Register Format

Holding registers are stored internally as 8-bit values in `shim_regs[20]`.

When sent over Modbus, each value is placed in the high byte of the 16-bit register. The low byte is always `0x00`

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
```

Enter a Modbus RTU request as hexadecimal bytes separated by spaces. For example:

```text
01 05 00 0D FF 00 1D F9
```


