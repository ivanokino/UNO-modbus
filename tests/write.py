#!/usr/bin/env python3
from time import sleep
import time

import serial

PORT = "/dev/ttyUSB0"
BOUDRATE = 9600


def test(_bytes: str, ser, excepted_resp: str, test_name: str):
    ser.write(bytes.fromhex(_bytes))
    time.sleep(0.2)
    response = ser.read_all().hex(" ").upper()
    if response != excepted_resp:
        print(f"--------------- NOT PASSED TEST {test_name} ❌ -----------------------")
        print(" NOT PASSED RESPONSE: ", response, "\n")
        return
    print("TEST: ", test_name, " PASSED ✅ ")  # no vibecode i swear
    print("response: ", response, "\n")


mode = int(input("select the mode:\n1-write your bytes\n2-auto-test\n"))

with serial.Serial(PORT, BOUDRATE, timeout=1) as ser:
    time.sleep(2)
    if mode == 1:
        while 1:
            data = bytes.fromhex(input("\nwrite the request, format: 01 08 ff ab\n\n"))
            ser.write(data)
            time.sleep(1)
            response = ser.read_all()
            print("response: ", response)
    else:
        test("01 05 00 0D FF 00 1D F9", ser, "01 05 00 0D FF 00 1D F9", "write to pin")

        # coils
        test(
            "01 05 00 0D FF 00 1D F9",
            ser,
            "01 05 00 0D FF 00 1D F9",
            "write coil 13 TRUE",
        )
        test(
            "01 01 00 0D 00 01 6C 09",
            ser,
            "01 01 01 01 90 48",
            "read coil 13 ",
        )
        test(
            "01 05 00 0D 00 00 5C 09",
            ser,
            "01 05 00 0D 00 00 5C 09",
            "write coil 13 FALSE",
        )
        test(
            "01 01 00 0D 00 01 6C 09",
            ser,
            "01 01 01 00 51 88",
            "read coil 13 (expect 0)",
        )

        test(
            "01 0F 00 02 00 08 01 AA 07 2A",
            ser,
            "01 0F 00 02 00 08 F5 CD",
            "write 8 coils (pins 2..9) = 0xAA",
        )
        test(
            "01 01 00 02 00 08 9C 0C",
            ser,
            "01 01 01 AA D1 F7",
            "read 8 coils (pins 2..9)",
        )

        # registers
        test(
            "01 06 00 03 00 80 78 6A",
            ser,
            "01 06 00 03 00 80 78 6A",
            "write single reg 3 (pin 3 PWM = 128)",
        )
        test(
            "01 03 00 03 00 01 74 0A", ser, "01 03 02 00 80 B9 E4", "read single reg 3"
        )

        test(
            "01 10 00 05 00 02 04 00 64 00 C8 73 D9",
            ser,
            "01 10 00 05 00 02 51 C9",
            "write 2 regs (pins 5, 6 = 100, 200)",
        )
        test(
            "01 03 00 05 00 02 D4 0A",
            ser,
            "01 03 04 00 64 00 C8 BA 7A",
            "read 2 regs (pins 5, 6)",
        )

        test(
            "01 07 00 00 00 01 75 CA",
            ser,
            "01 87 01 82 30",
            "invalid function code 0x07",
        )
        test("01 03 27 0F 00 01 BE BD", ser, "01 83 02 C0 F1", "invalid address 9999 ")
        test("02 03 00 00 00 01 84 39", ser, "", "wrong slave ID 2 (no response)")

        # Broadcast tests

        # FC05 - Broadcast Write Single Coil

        test(
            "00 05 00 0D FF 00 1C 28",
            ser,
            "",
            "broadcast write pin 13 ON",
        )
        test(
            "01 01 00 0D 00 01 6C 09",
            ser,
            "01 01 01 01 90 48",
            "verify pin 13 = 1",
        )

        test(
            "00 05 00 0D 00 00 5D D8",
            ser,
            "",
            "broadcast write pin 13 OFF",
        )
        test(
            "01 01 00 0D 00 01 6C 09",
            ser,
            "01 01 01 00 51 88",
            "verify pin 13 = 0",
        )

        # FC06 - Broadcast Write Single Register

        test(
            "00 06 00 03 00 80 79 BB",
            ser,
            "",
            "broadcast write PWM pin 3 = 128",
        )
        test(
            "01 03 00 03 00 01 74 0A",
            ser,
            "01 03 02 00 80 B9 E4",
            "verify pin 3 = 128",
        )

    # FC0F - Broadcast Write Multiple Coils

    test(
        "00 0F 00 02 00 08 01 55 86 A6",
        ser,
        "",
        "broadcast write pins 2..9 = 0x55",
    )
    test(
        "01 01 00 02 00 08 9C 0C",
        ser,
        "01 01 01 55 91 B7",
        "verify pins 2..9 = 0x55",
    )

    # FC10 - Broadcast Write Multiple Registers

    test(
        "00 10 00 05 00 02 04 00 32 00 96 16 CD",
        ser,
        "",
        "broadcast write PWM pins 5,6 = 50,150",
    )
    test(
        "01 03 00 05 00 02 D4 0A",
        ser,
        "01 03 04 00 32 00 96 DB 92",
        "verify PWM pins 5,6 = 50,150",
    )

    print("\nResetting all pins")

    def modbus_crc(data):
        crc = 0xFFFF

        for byte in data:
            crc ^= byte
            for _ in range(8):
                if crc & 1:
                    crc = (crc >> 1) ^ 0xA001
                else:
                    crc >>= 1

        return crc

    for addr in range(2, 20):
        packet = bytes([0x01, 0x05]) + addr.to_bytes(2, "big") + bytes.fromhex("00 00")

        crc = modbus_crc(packet)
        packet += crc.to_bytes(2, "little")

        ser.write(packet)
        time.sleep(0.08)
        ser.read_all()

    print("Cleanup complete")
