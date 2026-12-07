#!/usr/bin/env python3
"""Interactive WSS client for the VESA lamp relay controller."""

from __future__ import annotations

import argparse
import ssl
import threading
from datetime import datetime
from pathlib import Path

import websocket


ROOT = Path(__file__).resolve().parent
DEFAULT_HOST = "192.168.0.199"
DEFAULT_PORT = 5000
DEFAULT_CA = ROOT / "cert" / "wss_server.crt"


def log(message: str) -> None:
    print(f"[{datetime.now().strftime('%H:%M:%S')}] {message}", flush=True)


def receive_messages(connection: websocket.WebSocket, stopped: threading.Event) -> None:
    try:
        while not stopped.is_set():
            message = connection.recv()
            if message == "":
                log("ESP32 disconnected")
                break
            if isinstance(message, bytes):
                message = message.decode("utf-8", errors="replace")
            print(f"\n< {message}", flush=True)
    except websocket.WebSocketConnectionClosedException:
        if not stopped.is_set():
            log("ESP32 disconnected")
    except Exception as error:
        if not stopped.is_set():
            log(f"Receive error: {error}")
    finally:
        stopped.set()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default=DEFAULT_HOST, help=f"ESP32 IP address (default: {DEFAULT_HOST})")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help=f"ESP32 WSS port (default: {DEFAULT_PORT})")
    parser.add_argument("--ca", type=Path, default=DEFAULT_CA, help=f"trusted server certificate (default: {DEFAULT_CA})")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if not 1 <= args.port <= 65535:
        log("ERROR: port must be 1..65535")
        return 2
    if not args.ca.is_file():
        log(f"Certificate not found: {args.ca}")
        log("Run: python .\\tools\\generate_wss_certificate.py --ip <board-ip>")
        return 2

    url = f"wss://{args.host}:{args.port}/ws"
    log(f"Connecting to ESP32 at {url}")
    try:
        connection = websocket.create_connection(
            url,
            timeout=8.0,
            sslopt={
                "cert_reqs": ssl.CERT_REQUIRED,
                "ca_certs": str(args.ca.resolve()),
            },
        )
    except Exception as error:
        log(f"Connection failed: {error}")
        return 1

    connection.settimeout(None)
    stopped = threading.Event()
    receiver = threading.Thread(target=receive_messages, args=(connection, stopped), name="vesa-wss-receiver", daemon=True)
    receiver.start()
    log("Connected. Enter a command such as RELAY 1 ON, RELAY ALL OFF, or STATUS. Enter EXIT to close.")

    try:
        while not stopped.is_set():
            command = input("> ").strip()
            if not command:
                continue
            if command.upper() in {"EXIT", "QUIT"}:
                break
            try:
                connection.send(command)
                log(f"> {command}")
            except websocket.WebSocketException as error:
                log(f"Send failed: {error}")
                break
    except (EOFError, KeyboardInterrupt):
        print()
    finally:
        stopped.set()
        connection.close()
        receiver.join(timeout=1.0)
        log("Client closed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
