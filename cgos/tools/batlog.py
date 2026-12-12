#!/usr/bin/env python3
"""batlog: CG100+'s battery log (BATLOG1) to a CSV file and a summary.

    batlog                       pull it over the cable (CG100+ running, plugged in),
                                 save ~/dev/cg100/batlog/batlog-YYYYMMDD-HHMM.csv (and .bin,
                                 the bytes as sent), print the summary
    batlog FILE                  read a log already pulled (.bin), or CG100P.VAR copied
                                 from the calculator (the log is saved inside it)
    batlog FILE -o out.csv       ... and write the CSV there
    batlog --summary FILE        the summary only

The log (cgos/src/batlog.c): an entry every 5 minutes while CG100+ is on, one
when it starts, one just before each off and one just after each ON. "reading"
is the OS's raw battery value (0..1023), the number its battery icon compares
with the thresholds below; "USB": not read, the cable link was open.

    battery type        3 bars    2 bars    1 bar     low       dead
    Alkaline / not set  > 475     > 429     > 383     > 347     else
    Ni-MH               > 465     > 447     > 429     > 402     else
"""
import datetime
import os
import struct
import sys
import time

HERE = os.path.dirname(os.path.realpath(__file__))
OUT_DIR = os.path.join(os.path.expanduser("~"), "dev", "cg100", "batlog")
KINDS = {0: "timed", 1: "start", 2: "on", 3: "off"}
PMODES = {0: "Battery Saver", 1: "Normal", 2: "Fast"}
TYPES = {0: "not set", 1: "Alkaline", 2: "Ni-MH"}
T_BATLOG = 11
USB, NOREAD = 0xFFFF, 0xFFFE
EPOCH = datetime.datetime(2000, 1, 1)


def thresholds(btype):
    return (465, 447, 429, 402) if btype == 2 else (475, 429, 383, 347)


def decode(blob):
    """the packed log ("CGBL" ...) -> list of dicts, oldest first"""
    if len(blob) < 8 or blob[:4] != b"CGBL" or blob[4] != 1 or blob[5] != 16:
        raise ValueError("not a CG100+ battery log")
    n = struct.unpack_from("<H", blob, 6)[0]
    if len(blob) != 8 + 16 * n:
        raise ValueError("battery log: %d bytes for %d entries" % (len(blob), n))
    out = []
    for i in range(n):
        t, adc, awake, asleep, x, kind, light, flags, level = struct.unpack_from("<IHHHHBBBB", blob, 8 + 16 * i)
        out.append(dict(t=t, adc=adc, awake=awake, asleep=asleep, x=x, kind=kind, light=light,
                        flags=flags, level=level))
    return out


def from_var(data):
    """the log record inside CG100P.VAR (vars.c: "CGVR", version, header size, size, sum; records)"""
    if data[:4] != b"CGVR":
        return None
    hsize, size = struct.unpack_from("<HI", data, 6)
    p = data[hsize:hsize + size]
    at = 0
    while at + 6 <= len(p):
        tag, idx = p[at], p[at + 1]
        ln = struct.unpack_from("<I", p, at + 2)[0]
        if tag == T_BATLOG and idx == 0:
            return bytes(p[at + 6:at + 6 + ln])
        at += 6 + ln
    return b""


def read_file(path):
    data = open(path, "rb").read()
    if data[:4] == b"CGVR":
        blob = from_var(data)
        if not blob:
            sys.exit("%s has no battery log (CG100+ before batlog1, or no reading known on this OS)" % path)
        return decode(blob), blob
    return decode(data), data


def summary(es):
    """as batlog.c's batlog_summary(), entry for entry"""
    s = dict(n=0, readings=0, usb=0, first_t=0, last_t=0, lo=0, hi=0, on_s=0.0, on_drop=0.0, off_s=0.0,
             off_drop=0.0, awake_s=0.0, asleep_s=0.0, dim_s=0.0, lit_s=0.0, light_sum=0.0)
    prev, acc = -1, 0.0
    for i, e in enumerate(es):
        b = es[i - 1] if i else None
        ok = e["adc"] <= 1023
        if not s["n"]:
            s["first_t"] = e["t"]
        s["last_t"] = e["t"]
        s["n"] += 1
        if e["adc"] == USB:
            s["usb"] += 1
        if ok:
            if not s["readings"] or e["adc"] < s["lo"]:
                s["lo"] = e["adc"]
            if not s["readings"] or e["adc"] > s["hi"]:
                s["hi"] = e["adc"]
            s["readings"] += 1
        if e["kind"] in (1, 2):
            if e["kind"] == 2 and b and b["kind"] == 3 and ok and b["adc"] <= 1023 and e["t"] >= b["t"]:
                s["off_s"] += e["t"] - b["t"]
                s["off_drop"] += b["adc"] - e["adc"]
            prev = e["adc"] if ok else -1
            acc = 0.0
            continue
        t = e["awake"] + e["asleep"]
        dim = min(e["x"], t)
        s["awake_s"] += e["awake"]
        s["asleep_s"] += e["asleep"]
        s["dim_s"] += dim
        if e["light"] <= 34:
            s["lit_s"] += t - dim
            s["light_sum"] += (t - dim) * e["light"]
        acc += t
        if not ok:
            continue
        if prev >= 0:
            s["on_s"] += acc
            s["on_drop"] += prev - e["adc"]
        prev = e["adc"]
        acc = 0.0
    return s


def dec1(v):
    t = int(abs(v) * 10 + 0.5)
    return "%d.%d" % (t // 10, t % 10)


def rate(what, drop, secs):
    """the screen's line (batlog.c rate())"""
    if secs < 3600:
        return "Each hour %s: not enough data yet" % what
    r = drop * 3600 / secs
    t = int(r * 10 + (0.5 if r >= 0 else -0.5))
    if not t:
        return "Each hour %s: reading the same" % what
    return "Each hour %s: reading %s %s" % (what, "down" if t > 0 else "up", dec1(r))


def pct(a, b):
    p = 100 * a / b if b > 0 else 0
    return dec1(p) + "%" if p < 9.95 else "%d%%" % int(p + 0.5)


def screen_lines(s):
    """the four lines System > Battery Settings > Battery Log shows"""
    on = s["awake_s"] + s["asleep_s"]
    lines = [rate("on", s["on_drop"], s["on_s"]), rate("off", s["off_drop"], s["off_s"])]
    lines.append("CPU awake %s of the time on" % pct(s["awake_s"], on) if on > 0 else "CPU awake: no data yet")
    lines.append("Backlight %s, dimmed %s of the time" % (pct(s["light_sum"] / 34, s["lit_s"]), pct(s["dim_s"], on))
                 if s["lit_s"] > 0 else "Backlight: no data yet")
    return lines


def clock(t):
    return (EPOCH + datetime.timedelta(seconds=t)).strftime("%Y-%m-%d %H:%M:%S")


def bars(level):
    return {3: "3", 2: "2", 1: "1", 17: "low", 18: "dead"}.get(level, "")


def write_csv(es, path):
    with open(path, "w") as f:
        f.write("n,kind,clock,reading,note,icon,awake_s,asleep_s,dimmed_s,off_min,backlight,dimmed_now,"
                "extras,power_mode,battery_type\n")
        for i, e in enumerate(es):
            note = "USB" if e["adc"] == USB else "not read" if e["adc"] > 1023 else ""
            on_entry = e["kind"] in (1, 2)
            f.write("%d,%s,%s,%s,%s,%s,%d,%d,%s,%s,%s,%d,%d,%s,%s\n" % (
                i + 1, KINDS.get(e["kind"], "?"), clock(e["t"]), e["adc"] if e["adc"] <= 1023 else "", note,
                bars(e["level"]), e["awake"], e["asleep"], "" if on_entry else e["x"], e["x"] if on_entry else "",
                e["light"] if e["light"] <= 34 else "", e["flags"] & 1, (e["flags"] >> 1) & 1,
                PMODES.get((e["flags"] >> 2) & 3, "?"), TYPES.get((e["flags"] >> 4) & 3, "?")))


def report(es):
    s = summary(es)
    out = []
    if not es:
        return "The log is empty."
    btype = (es[-1]["flags"] >> 4) & 3
    th = thresholds(btype)
    out.append("%d entries, %d readings (%d while on USB), %s to %s" % (
        s["n"], s["readings"], s["usb"], clock(s["first_t"]), clock(s["last_t"])))
    if s["readings"]:
        last = [e for e in es if e["adc"] <= 1023][-1]
        out.append("readings from %d to %d; the last %d (battery type %s: 3 bars above %d, 2 above %d, 1 above %d, low above %d)"
                   % (s["lo"], s["hi"], last["adc"], TYPES[btype], th[0], th[1], th[2], th[3]))
    out.append("on between readings: %.2f h, off between an off and ON: %.2f h" % (s["on_s"] / 3600, s["off_s"] / 3600))
    out.extend(screen_lines(s))
    return "\n".join(out)


def pull():
    sys.path.insert(0, HERE)
    import importlib.machinery
    import importlib.util
    loader = importlib.machinery.SourceFileLoader("cg100_remote", os.path.join(HERE, "cg100-remote"))
    spec = importlib.util.spec_from_loader("cg100_remote", loader)
    rem = importlib.util.module_from_spec(spec)
    loader.exec_module(rem)
    dev0, _ = rem.find_device()
    if os.geteuid() != 0 and dev0 is not None and not os.access(
            "/dev/bus/usb/%03d/%03d" % (dev0.bus, dev0.address), os.W_OK):
        os.execvp("sudo", ["sudo", "-n", "env", "CG_CWD=" + os.getcwd(), sys.executable,
                           os.path.abspath(sys.argv[0])] + sys.argv[1:])
    link = rem.Link()
    link.send("batlog")
    deadline = time.time() + 20
    while time.time() < deadline:
        app, mtype, data = link.read_message(20000)
        if app == "cg" and mtype == "batlog":
            return data
        if app == "fxlink" and mtype == "text" and data.startswith(b"batlog"):
            sys.exit("CG100+ has no battery log to send (%s): a build before batlog1, or another add-in"
                     % data.decode(errors="replace"))
    sys.exit("no battery log came back")


def main(argv):
    args = [a for a in argv[1:]]
    if args and args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    only = "--summary" in args
    args = [a for a in args if a != "--summary"]
    out = None
    if "-o" in args:
        i = args.index("-o")
        out = args[i + 1]
        del args[i:i + 2]
    if args:
        es, blob = read_file(args[0])
    else:
        blob = pull()
        es = decode(blob)
        os.makedirs(OUT_DIR, exist_ok=True)
        stem = os.path.join(OUT_DIR, time.strftime("batlog-%Y%m%d-%H%M"))
        open(stem + ".bin", "wb").write(blob)
        out = out or stem + ".csv"
    if out and not only:
        write_csv(es, out)
        uid = os.environ.get("SUDO_UID")
        if uid:
            for p in (out, out[:-4] + ".bin"):
                if os.path.exists(p):
                    os.chown(p, int(uid), int(os.environ.get("SUDO_GID", uid)))
        print("saved " + out)
    print(report(es))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
