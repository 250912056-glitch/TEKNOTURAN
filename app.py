from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel

app = FastAPI()
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

class TelemetryIn(BaseModel):
    node: str
    seq: int
    piezo: int
    accel_g: float
    audio: float
    wifi_n: int = 0
    wifi_rssi: int = -127
    conf: float
    received_at: float | None = None

nodes_state: dict[str, dict] = {}

@app.post("/api/hark/telemetry")
def ingest_telemetry(item: TelemetryIn):
    prev = nodes_state.get(item.node)
    if prev and item.seq <= prev["seq"]:
        return {"status": "duplicate", "node": item.node, "seq": item.seq}

    record = item.model_dump()
    record["alert"] = item.conf >= 0.6
    nodes_state[item.node] = record
    return {"status": "ok", "node": item.node, "alert": record["alert"]}

@app.get("/api/hark/nodes")
def list_nodes():
    return list(nodes_state.values())
