"""Provision a BESA board over USB serial: NAME, then interactive WIFI SETUP with a static IP.

usage: python provision.py <port> <name> <static-ip> [ssid] [password]
  e.g. python provision.py COM3 besa-lamp12 192.168.30.212
       python3 provision.py /dev/ttyACM0 besa-lamp12 192.168.30.212 s300 12345678

The static IP is checked by the firmware against the DHCP gateway/subnet, so run this
on the network the board will actually use.
"""
import re, sys, time, serial

port, name, ip = sys.argv[1], sys.argv[2], sys.argv[3]
ssid = sys.argv[4] if len(sys.argv) > 4 else "s300"
password = sys.argv[5] if len(sys.argv) > 5 else "12345678"

s = serial.Serial()
s.port, s.baudrate, s.timeout, s.write_timeout = port, 115200, 0.2, 2
s.dtr = s.rts = False
s.open()
buf = ""


def send(line):
    s.write((line + "\r\n").encode())


def wait_for(patterns, timeout):
    """Read until one of the regex patterns matches the new output; return (index, match)."""
    global buf
    end = time.time() + timeout
    while time.time() < end:
        chunk = s.read(4096).decode("utf-8", "replace")
        if chunk:
            print(chunk, end="", flush=True)
            buf += chunk
        for i, p in enumerate(patterns):
            m = re.search(p, buf)
            if m:
                buf = buf[m.end():]
                return i, m
    raise SystemExit(f"\n!! timeout waiting for {patterns}")


send("NAME " + name)
wait_for([r"NAME .*\n", r"ERROR.*\n"], 5)

send("WIFI SETUP")
_, m = wait_for([r"Select AP number: "], 30)
listing = m.string[: m.start()]
choice = None
for num, found in re.findall(r"(\d+)\) (.+?) RSSI=", listing):
    if found.strip() == ssid:
        choice = num
        break
if choice is None:
    # The firmware has no cancel at this prompt: reset the board (unplug/replug) and retry.
    raise SystemExit(f"\n!! {ssid} not in scan list -- reset the board and run again")
send(choice)
wait_for([r"Password \(press Enter for open AP\): "], 10)
send(password)
i, _ = wait_for([r"Use a static IP\? \[y/N\]: ", r"DHCP failed"], 40)
if i == 1:
    raise SystemExit("\n!! Wi-Fi/DHCP failed")
send("y")
wait_for([r"Static IP: "], 10)
send(ip)
i, _ = wait_for([r"WIFI SETUP OK", r"ERROR WIFI SETUP failed", r"사용할 수 없는 IP", r"Invalid IPv4"], 40)
if i != 0:
    raise SystemExit("\n!! static IP rejected or setup failed")
time.sleep(3)
send("WIFI STATUS")
wait_for([r"WIFI STATUS .*\n"], 10)
send("STATUS")
wait_for([r"STATUS name=.*\n"], 10)
s.close()
