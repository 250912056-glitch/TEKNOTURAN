import json
import time
import requests
import serial

PORT = "COM5"
BAUD = 115200
API_URL = "http://127.0.0.1:8000/api/hark/telemetry"

def run_bridge():
    while True:
        try:
            with serial.Serial(PORT, BAUD, timeout=2) as ser:
                print(f"Seri port baglandi: {PORT}")
                while True:
                    raw = ser.readline().decode("utf-8", errors="ignore").strip()
                    if not raw.startswith("{"):
                        continue
                    try:
                        data = json.loads(raw)
                        data["received_at"] = time.time()
                        resp = requests.post(API_URL, json=data, timeout=3)
                        print(f"OK {resp.status_code} -> {data}")
                    except json.JSONDecodeError:
                        print("Bozuk JSON atlandi:", raw)
                    except requests.RequestException as e:
                        print("API gonderim hatasi:", e)
        except serial.SerialException as e:
            print(f"Port acilamadi ({e}), 3 sn sonra tekrar denenecek...")
            time.sleep(3)

if __name__ == "__main__":
    run_bridge()
