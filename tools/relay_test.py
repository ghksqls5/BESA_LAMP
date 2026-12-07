"""Turn relay 1 on for N seconds over USB serial, then always turn it off (even on errors).

usage: python relay_test.py <port> [seconds]     e.g. python relay_test.py COM3 3
"""
import sys, time, serial

port = sys.argv[1] if len(sys.argv) > 1 else "COM3"
hold = float(sys.argv[2]) if len(sys.argv) > 2 else 3.0

s = serial.Serial()
s.port, s.baudrate, s.timeout, s.write_timeout = port, 115200, 0.5, 2
s.dtr = s.rts = False
s.open()


def send(cmd):
    s.reset_input_buffer()
    s.write((cmd + "\r\n").encode())
    end = time.time() + 1.5
    while time.time() < end:
        line = s.readline().decode("utf-8", "replace").strip()
        if line.startswith("RELAY"):
            return line
    return "(no reply)"


t = time.time()
try:
    print(send("RELAY 1 ON"))
    time.sleep(max(0.0, hold - (time.time() - t)))
finally:
    for _ in range(3):
        try:
            print(f"after {time.time() - t:.1f}s:", send("RELAY 1 OFF"))
            break
        except serial.SerialException as exc:
            print("retry OFF:", exc)
            time.sleep(0.5)
    s.close()
