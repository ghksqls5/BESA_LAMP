"""Send serial commands to a board and print the replies.

usage: python peek.py <port> [command ...]     e.g. python peek.py COM3 STATUS "WIFI STATUS"
"""
import sys, time, serial

port, commands = sys.argv[1], sys.argv[2:]

s = serial.Serial()
s.port, s.baudrate, s.timeout, s.write_timeout = port, 115200, 0.2, 2
s.dtr = s.rts = False  # do not reset the board on open
s.open()


def read_for(seconds):
    end, out = time.time() + seconds, ""
    while time.time() < end:
        out += s.read(4096).decode("utf-8", "replace")
    return out


print("--- idle ---")
print(read_for(3))
for cmd in commands:
    s.write((cmd + "\r\n").encode())
    print(f"--- {cmd} ---")
    print(read_for(2))
s.close()
