"""Capture HH4 JSON telemetry as JSONL and CSV; never send machine commands.

Install pyserial, then run: python tools/capture_telemetry.py COM5 --output session
Close other serial monitors first. Opening a USB-UART port can reset some boards.
"""
import argparse
import csv
import json
from pathlib import Path
import serial


def main():
    """Record schema-matching telemetry until Ctrl+C; print other console lines."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--output", default="hh4_session")
    args = parser.parse_args()
    base = Path(args.output)
    with serial.Serial(port=None, baudrate=115200, timeout=1) as connection:
        connection.dtr = False
        connection.rts = False
        connection.port = args.port
        connection.open()
        with base.with_suffix(".jsonl").open("x", encoding="utf-8") as raw, base.with_suffix(".csv").open("x", newline="", encoding="utf-8") as table:
            writer = None
            while True:
                line = connection.read_until(b"\n", size=4096).decode("utf-8", errors="replace").strip()
                if not line:
                    continue
                try:
                    record = json.loads(line)
                except json.JSONDecodeError:
                    print(line)
                    continue
                if not isinstance(record, dict) or record.get("schema") != "hh4.v1":
                    continue
                raw.write(json.dumps(record) + "\n")
                raw.flush()
                flat = dict(record)
                for index, value in enumerate(flat.pop("stack_free_bytes", [])):
                    flat[f"task_{index}_stack_free_bytes"] = value
                if writer is None:
                    writer = csv.DictWriter(table, fieldnames=list(flat))
                    writer.writeheader()
                writer.writerow(flat)
                table.flush()
                print(f"t={record['uptime_us']/1e6:.1f}s mode={record['mode']} fault={record['fault']} heap={record['heap_free_bytes']}")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
