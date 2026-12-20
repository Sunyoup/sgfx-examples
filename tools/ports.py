#!/usr/bin/env python3
"""The serial ports of the boards connected over USB (Linux, WSL included).

  tools/ports.py list                      every USB serial port: kind, board, serial number
  tools/ports.py find NAME                 the port of NAME, alone on stdout
  tools/ports.py add NAME --port PORT      remember the board on PORT as NAME
  tools/ports.py add NAME --serial SERIAL  the same by its USB serial number
  tools/ports.py remove NAME               forget NAME
  tools/ports.py boards                    the boards remembered

NAME is a board of the table or one of the kinds below. `find` fails (exit
status 1) unless exactly one port matches, so that

  idf.py -p "$(tools/ports.py find m5cores3)" flash

never writes to a board that was not meant. Nothing here opens a port: what
it knows comes from sysfs (/sys/class/tty).

Kinds, from the USB vendor and product IDs alone:
  esp    303a:1001  the USB Serial/JTAG of an ESP32-S3 / C3 / C6 / P4 (which
                    one only the table can tell)
  pico   2e8a:000a  an RP2040 running pico-sdk's USB stdio
  pico2  2e8a:0009  an RP2350 running pico-sdk's USB stdio
  ch340  1a86:7523  a CH340 USB serial adapter (no serial number: not in the
                    table), as on the Cheap Yellow Display

The table is tools/ports.local.json (not in git: the serial numbers are those
of your own boards; ports.example.json shows the format). Under WSL only the
devices attached with usbipd are seen.
"""

import argparse
import json
import os
import sys

KINDS = {
    ("303a", "1001"): ("esp", "Espressif USB Serial/JTAG"),
    ("2e8a", "000a"): ("pico", "RP2040, pico-sdk USB stdio"),
    ("2e8a", "0009"): ("pico2", "RP2350, pico-sdk USB stdio"),
    ("1a86", "7523"): ("ch340", "CH340 USB serial"),
}
KIND_NAMES = {kind for kind, _ in KINDS.values()}
TABLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ports.local.json")


def read(path):
    try:
        with open(path) as f:
            return f.read().strip()
    except OSError:
        return ""


def ports():
    """Every tty with a USB device behind it, as dicts"""
    found = []
    base = "/sys/class/tty"
    for tty in sorted(os.listdir(base) if os.path.isdir(base) else []):
        dev = os.path.join(base, tty, "device")
        if not os.path.exists(dev):
            continue
        # Up from the interface to the USB device, the directory with idVendor
        d = os.path.realpath(dev)
        while d != "/" and not os.path.exists(os.path.join(d, "idVendor")):
            d = os.path.dirname(d)
        if d == "/":
            continue
        vid, pid = read(os.path.join(d, "idVendor")), read(os.path.join(d, "idProduct"))
        kind, what = KINDS.get((vid, pid), ("", read(os.path.join(d, "product"))))
        found.append({
            "port": "/dev/" + tty,
            "vid": vid,
            "pid": pid,
            "serial": read(os.path.join(d, "serial")),
            "kind": kind,
            "what": what,
        })
    return found


def load():
    try:
        with open(TABLE) as f:
            return json.load(f).get("boards", [])
    except FileNotFoundError:
        return []


def save(boards):
    with open(TABLE, "w") as f:
        json.dump({"boards": boards}, f, indent=2)
        f.write("\n")


def boardsOf(port, boards):
    return [b["name"] for b in boards if port["serial"] and b["serial"].lower() == port["serial"].lower()]


def fail(msg):
    print("ports: " + msg, file=sys.stderr)
    sys.exit(1)


def cmdList(args):
    boards = load()
    rows = [("PORT", "VID:PID", "KIND", "BOARD", "SERIAL", "")]
    for p in ports():
        rows.append((p["port"], p["vid"] + ":" + p["pid"], p["kind"] or "-", ",".join(boardsOf(p, boards)) or "-",
                     p["serial"] or "-", p["what"]))
    if len(rows) == 1:
        print("no USB serial ports (under WSL: attach the devices with usbipd)", file=sys.stderr)
        return
    widths = [max(len(r[i]) for r in rows) for i in range(len(rows[0]))]
    for r in rows:
        print("  ".join(c.ljust(w) for c, w in zip(r, widths)).rstrip())


def cmdFind(args):
    name = args.name.lower()
    boards = load()
    known = [b for b in boards if b["name"].lower() == name]
    if known:
        serials = {b["serial"].lower() for b in known}
        hits = [p for p in ports() if p["serial"].lower() in serials]
    elif name in KIND_NAMES:
        hits = [p for p in ports() if p["kind"] == name]
    else:
        fail("unknown name %r: a board of the table (%s) or a kind (%s)" %
             (args.name, ", ".join(b["name"] for b in boards) or "none", ", ".join(sorted(KIND_NAMES))))
    if len(hits) != 1:
        if not hits:
            fail("%s: not connected" % args.name)
        fail("%s: %d ports match, name one board: %s" % (args.name, len(hits), ", ".join(p["port"] for p in hits)))
    print(hits[0]["port"])


def cmdAdd(args):
    if args.name.lower() in KIND_NAMES:
        fail("%r is a kind; choose another name" % args.name)
    serial = args.serial
    if args.port:
        port = next((p for p in ports() if p["port"] == args.port or os.path.realpath(args.port) == p["port"]), None)
        if not port:
            fail("%s: no such USB serial port" % args.port)
        if not port["serial"]:
            fail("%s has no serial number (%s): it cannot be told apart" % (args.port, port["what"] or "?"))
        serial = port["serial"]
    boards = [b for b in load() if b["name"].lower() != args.name.lower()]
    entry = {"name": args.name, "serial": serial}
    if args.description:
        entry["description"] = args.description
    boards.append(entry)
    save(boards)
    print("%s = %s" % (args.name, serial))


def cmdRemove(args):
    boards = load()
    left = [b for b in boards if b["name"].lower() != args.name.lower()]
    if len(left) == len(boards):
        fail("%s is not in the table" % args.name)
    save(left)


def cmdBoards(args):
    for b in load():
        print("%-20s %-20s %s" % (b["name"], b["serial"], b.get("description", "")))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="command", required=True)
    sub.add_parser("list", help="every USB serial port").set_defaults(run=cmdList)
    p = sub.add_parser("find", help="the port of a board or a kind (exactly one, or an error)")
    p.add_argument("name")
    p.set_defaults(run=cmdFind)
    p = sub.add_parser("add", help="remember a board by its USB serial number")
    p.add_argument("name")
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument("--port", help="take the serial number of the board on this port")
    g.add_argument("--serial", help="the serial number (an ESP32's is its MAC address)")
    p.add_argument("--description", "-d", default="")
    p.set_defaults(run=cmdAdd)
    p = sub.add_parser("remove", help="forget a board")
    p.add_argument("name")
    p.set_defaults(run=cmdRemove)
    sub.add_parser("boards", help="the boards remembered").set_defaults(run=cmdBoards)
    args = ap.parse_args()
    args.run(args)


if __name__ == "__main__":
    main()
