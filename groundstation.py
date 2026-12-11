#!/usr/bin/env python3
"""
Local LoRa environmental ground station.
Reads newline-delimited JSON from the ESP32-S3 USB serial port and serves
the dashboard at http://127.0.0.1:8000
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import json, threading, time, argparse

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    raise SystemExit("Missing pyserial. Run: python3 -m pip install -r requirements.txt")

ROOT = Path(__file__).resolve().parent
latest = {"connected": False}
lock = threading.Lock()

def serial_worker(port, baud):
    global latest
    while True:
        try:
            print(f"Opening serial port {port} at {baud} baud...")
            with serial.Serial(port, baud, timeout=1) as ser:
                ser.reset_input_buffer()
                print("Serial connected. Waiting for telemetry...")
                while True:
                    line = ser.readline().decode("utf-8", errors="replace").strip()
                    if not line:
                        continue
                    try:
                        packet = json.loads(line)
                    except json.JSONDecodeError:
                        print("Ignoring serial line:", line[:160])
                        continue
                    if "temperature" not in packet and "bridge" not in packet:
                        continue
                    if "temperature" not in packet:
                        continue
                    packet["_receivedAt"] = time.time()
                    packet["connected"] = True
                    with lock:
                        latest = packet
        except Exception as exc:
            with lock:
                latest = {"connected": False, "error": str(exc)}
            print("Serial connection error:", exc)
            time.sleep(2)

class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/data":
            with lock:
                data = dict(latest)
            age = time.time() - data.get("_receivedAt", 0)
            data["groundstationConnected"] = bool(data.get("connected") and age < 10)
            # Keep dashboard's original uptime field, but expose local packet age.
            data["uptime"] = int(data.get("uptime", 0))
            body = json.dumps(data, allow_nan=False).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        if self.path in ("/", "/dashboard.html"):
            body = (ROOT / "dashboard.html").read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        self.send_error(404)

    def log_message(self, fmt, *args):
        print("%s - %s" % (self.address_string(), fmt % args))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", help="serial port, e.g. /dev/cu.usbmodem101 or COM5")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--http-port", type=int, default=8000)
    args = ap.parse_args()
    port = args.port
    if not port:
        ports = list(list_ports.comports())
        print("Available serial ports:")
        for p in ports:
            print(" ", p.device, "-", p.description)
        if len(ports) == 1:
            port = ports[0].device
        else:
            port = input("Enter the S3 serial port: ").strip()
    threading.Thread(target=serial_worker, args=(port,args.baud), daemon=True).start()
    server = ThreadingHTTPServer(("127.0.0.1",args.http_port),Handler)
    print(f"Dashboard: http://127.0.0.1:{args.http_port}")
    print("Press Ctrl+C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\\nStopping ground station.")
        server.server_close()

if __name__ == "__main__":
    main()
