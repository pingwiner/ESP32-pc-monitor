import os
import threading
import time
import socket
import psutil
from pathlib import Path
from fastapi import FastAPI
from fastapi import Request
from fastapi.responses import Response
import io
from powermetrics_collector import power_metrics
import hashlib
from datetime import datetime

app = FastAPI()

@app.on_event("startup")
def startup():
    power_metrics.start()


previous_net = psutil.net_io_counters()
previous_time = time.monotonic()

# Initialize CPU counters
psutil.cpu_percent(interval=None)


def get_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("192.0.2.1", 80))
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()


@app.get("/api/stats")
def stats():
    memory = psutil.virtual_memory()
    disk = psutil.disk_usage("/")
    global previous_net, previous_time
    net = psutil.net_io_counters()
    now = time.monotonic()
    elapsed = max(now - previous_time, 0.001)
    power = power_metrics.get_data()

    current_datetime = datetime.now()
    current_date = current_datetime.strftime("%a · %d %b").upper()
    current_time = current_datetime.strftime("%H:%M")

    rx_mbps = (net.bytes_recv - previous_net.bytes_recv) / elapsed / 1_000_000
    tx_mbps = (net.bytes_sent - previous_net.bytes_sent) / elapsed / 1_000_000

    previous_net = net
    previous_time = now

    return {
        "hostname": socket.gethostname(),
        "ip": get_ip(),
        "uptime": int(time.time() - psutil.boot_time()),

        "cpu": {
            "usage": psutil.cpu_percent(interval=None),
            "cores": psutil.cpu_count(logical=True)
        },

        "memory": {
            "total": memory.total,
            "used": memory.used,
            "percent": memory.percent
        },

        "disk": {
            "total": disk.total,
            "used": disk.used,
            "percent": disk.percent
        },

        "network": {
            "bytes_sent": net.bytes_sent,
            "bytes_recv": net.bytes_recv,
            "rx_mbps": round(rx_mbps, 2),
            "tx_mbps": round(tx_mbps, 2)
        }, 
        "processor": {
            "p_frequency_mhz": power["p_frequency_mhz"],
            "e_frequency_mhz": power["e_frequency_mhz"],
            "cpu_power_mw": power["cpu_power_mw"],
            "gpu_power_mw": power["gpu_power_mw"]
        },
        "thermal": {
            "pressure": power["thermal_pressure"]
        },
		"date": current_date,
		"time": current_time,
        "claude": claude_summary(),
    }


# ---------------------------------------------------------------- Claude Code
#
# Claude Code hooks POST their JSON input here (see claude-hooks.json).
# We keep a small state per session and the device shows the most
# important one: attention > busy > done > idle.

CLAUDE_SESSION_TIMEOUT = 30 * 60   # forget sessions silent for 30 min
CLAUDE_BUSY_STALE = 10 * 60        # busy with no events (e.g. Ctrl+C) -> idle
CLAUDE_DONE_SECONDS = 2 * 60       # "done" fades to "idle" after 2 min
CLAUDE_PRIORITY = {"attention": 3, "busy": 2, "done": 1, "idle": 0}

claude_lock = threading.Lock()
claude_sessions = {}


def ascii_text(value, limit=60):
    # The device font is ASCII only
    text = " ".join(str(value or "").split())
    text = text.encode("ascii", "replace").decode("ascii")
    return text if len(text) <= limit else text[: limit - 3] + "..."


def tool_detail(tool_input):
    if not isinstance(tool_input, dict):
        return ""
    for key in ("command", "file_path", "notebook_path", "pattern",
                "url", "query", "description", "prompt"):
        value = tool_input.get(key)
        if value:
            if key in ("file_path", "notebook_path"):
                value = os.path.basename(str(value))
            return ascii_text(value)
    return ""


@app.post("/api/claude/event")
async def claude_event(request: Request):
    try:
        event = await request.json()
    except Exception:
        return {"ok": False}

    name = event.get("hook_event_name", "")
    session_id = event.get("session_id") or "default"
    now = time.time()

    with claude_lock:
        if name == "SessionEnd":
            claude_sessions.pop(session_id, None)
            return {"ok": True}

        s = claude_sessions.setdefault(session_id, {
            "state": "idle", "tool": "", "detail": "",
            "project": "", "changed": now, "updated": now,
        })
        project = os.path.basename((event.get("cwd") or "").rstrip("/"))
        if project:
            s["project"] = ascii_text(project, 24)

        state = s["state"]

        if name == "SessionStart":
            state, s["tool"], s["detail"] = "idle", "", ""
        elif name == "UserPromptSubmit":
            state, s["tool"] = "busy", "Thinking"
            s["detail"] = ascii_text(event.get("prompt"))
        elif name == "PreToolUse":
            state, s["tool"] = "busy", ascii_text(event.get("tool_name"), 20)
            s["detail"] = tool_detail(event.get("tool_input"))
        elif name == "PostToolUse":
            state, s["tool"], s["detail"] = "busy", "Thinking", ""
        elif name == "PermissionRequest":
            state, s["tool"] = "attention", ascii_text(event.get("tool_name"), 20)
            s["detail"] = tool_detail(event.get("tool_input"))
        elif name == "Notification":
            kind = event.get("notification_type", "")
            message = event.get("message", "")
            if kind == "permission_prompt" or "permission" in message.lower():
                state = "attention"
                # PreToolUse already stored the tool and its command;
                # only fall back to the generic message without them
                if not s["tool"] or s["tool"] == "Thinking":
                    s["tool"], s["detail"] = "", ascii_text(message)
            elif state != "done":
                state, s["tool"], s["detail"] = "idle", "", ""
        elif name == "Stop":
            state, s["tool"], s["detail"] = "done", "", ""

        if state != s["state"]:
            s["changed"] = now
        s["state"] = state
        s["updated"] = now

    return {"ok": True}


def claude_summary():
    now = time.time()

    with claude_lock:
        for sid in [k for k, s in claude_sessions.items()
                    if now - s["updated"] > CLAUDE_SESSION_TIMEOUT]:
            del claude_sessions[sid]

        for s in claude_sessions.values():
            if s["state"] == "busy" and now - s["updated"] > CLAUDE_BUSY_STALE:
                s["state"], s["changed"] = "idle", now
            elif s["state"] == "done" and now - s["changed"] > CLAUDE_DONE_SECONDS:
                s["state"], s["changed"] = "idle", now

        sessions = list(claude_sessions.values())

        if not sessions:
            return {"state": "offline", "sessions": 0, "working": 0,
                    "project": "", "tool": "", "detail": "", "since": 0}

        top = max(sessions,
                  key=lambda s: (CLAUDE_PRIORITY[s["state"]], s["updated"]))

        return {
            "state": top["state"],
            "sessions": len(sessions),
            "working": sum(1 for s in sessions if s["state"] == "busy"),
            "project": top["project"],
            "tool": top["tool"],
            "detail": top["detail"],
            "since": int(now - top["changed"]),
        }

