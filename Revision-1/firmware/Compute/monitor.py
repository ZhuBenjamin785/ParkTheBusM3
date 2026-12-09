#!/usr/bin/env python3
"""Read-only USB diagnostics plus independent CM5 auxiliary-UART capture.
Requires pyserial. It sends only cached diagnostic requests to the Teensy.
"""
import argparse
import time
import serial

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--teensy',required=True,help='stable /dev/serial/by-id/... path')
    p.add_argument('--aux',help='UART device after enabling uart0-pi5; verify on the installed OS')
    p.add_argument('--baud',type=int,default=115200)
    a=p.parse_args()
    with serial.Serial(a.teensy,115200,timeout=0) as main_port:
        aux=serial.Serial(a.aux,a.baud,timeout=0) if a.aux else None
        try:
            due=0.0
            while True:
                now=time.monotonic()
                if now>=due:
                    main_port.write(b'check\ncompass\nflow\n')
                    due=now+2
                data=main_port.read(4096)
                if data:print(data.decode('utf-8',errors='replace'),end='',flush=True)
                if aux:
                    data=aux.read(512)
                    if data:print('AUX',data.hex(),flush=True)
                time.sleep(.02)
        finally:
            if aux:aux.close()

if __name__=='__main__':main()
