#!/usr/bin/env python3
"""One-time smoke receipt. No Codex launch or game writes."""
import os, json, base64, subprocess, sys, uuid
from pathlib import Path

if len(sys.argv) != 2:
    raise SystemExit("Usage: dot-smoke-return.py SESSION_UUID")
try:
    sid = str(uuid.UUID(sys.argv[1]))
except ValueError:
    raise SystemExit("Invalid session UUID")
marker = "DOT-SMOKE-20261231-7D24B9"
root = Path(os.environ.get("CODEX_HOME") or Path.home()/".codex") / "sessions"
files = list(root.rglob(f"*{sid}*.jsonl"))
if len(files) != 1:
    raise SystemExit("Exact session log not found; no upload.")
seen = complete = False
with files[0].open(encoding="utf-8") as log:
    for line in log:
        try:
            obj = json.loads(line)
        except ValueError:
            continue
        p = obj.get("payload") or {}
        if not isinstance(p, dict):
            continue
        if obj.get("type") == "event_msg" and p.get("type") in ("task_started", "task_start"):
            seen = False
        if obj.get("type") == "response_item" and p.get("role") == "assistant":
            if any(isinstance(x, dict) and isinstance(x.get("text"), str) and x["text"].strip() == marker for x in p.get("content", []) or []):
                seen = True
        if obj.get("type") == "event_msg" and p.get("type") == "task_complete":
            if seen or p.get("last_agent_message") == marker:
                complete = True
                break
            seen = False
if not complete:
    raise SystemExit("Completed marker not found; no upload.")
receipt = json.dumps({"marker": marker, "state": "completed"}) + "\n"
body = {"message": "Return one-time local Codex smoke result", "branch": "dot-queue-smoke-20261231", "content": base64.b64encode(receipt.encode()).decode()}
try:
    subprocess.run(["gh", "api", "--method", "PUT", "repos/AndriyVeremchuck/opend2k/contents/DOT-SMOKE-RESULT.json", "--input", "-", "--jq", ".commit.sha"], input=json.dumps(body), text=True, check=True, timeout=30)
except (OSError, subprocess.SubprocessError):
    raise SystemExit("Return not confirmed; do not retry until GitHub is checked.")
