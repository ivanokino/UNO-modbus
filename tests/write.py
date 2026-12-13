#!/usr/bin/env python3
from time import sleep
import time

import serial

PORT = "/dev/ttyUSB0"
BOUDRATE = 9600

with serial.Serial(PORT, BOUDRATE, timeout=1) as ser:
    while 1:
        time.sleep(2)
        data = bytes.fromhex(input("\nwrite the request, format: 01 08 ff ab\n\n"))
        ser.write(data)
        time.sleep(1)
        response = ser.read_all()
        print("response: ", response)
