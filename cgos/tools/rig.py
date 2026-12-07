#!/usr/bin/env python3
"""rig: the real fx-CG100 as a hands-off test rig, plugged into this machine (the TR).

    rig status                     connected? CG100+ running? which build? last upload?
    rig reload [BUILD] [--build]   copy a build to the calculator over the cable while CG100+
                                   runs and restart into it (no key presses by a person).
                                   BUILD: a .g3a, a checkout folder, a branch/worktree name
                                   (bat1 = ~/dev/cg100-addins-bat1), "previous", or a stored id;
                                   default: this checkout's cgos/CGOS.g3a. --build: ./build.sh cgos first.
                                   If the new build doesn't come back right, the previous one goes back.
    rig run [--safe] STEP...       keys and steps as cg100-remote (EXE, shot=x.png, wait=500,
                                   hold=RIGHT:800, osshot, putstat, ver, cfg=extras=0, restart).
                                   --safe: in the sandbox (nothing written), restart at the end
    rig replay SUITE [-k TEXT] [-n N] [--fresh] [--out DIR]
                                   run a test suite's key sequences (cgos/tests/SUITE.py) on the
                                   calculator, in the sandbox, and compare each screen with the
                                   simulator's frame; sheets and summary.txt in DIR
    rig flash [BUILD]              USB Flash route (a person picks USB Flash on the calculator):
                                   copies BUILD as CGOS.g3a. "rig flash previous" = rescue.
    rig todo [run | add JOB TEXT]  ~/dev/cg100/DEVICE-TODO.md: list, run the lines that name a
                                   rig command (removed when they pass), or add a line
    rig setup                      udev rule (USB without sudo) and polkit rule (udisks mount)

With no calculator connected nothing fails: what needs the device goes into DEVICE-TODO.md.
"""
import array, datetime, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, time

HOME_DIR = os.path.expanduser('~')
CG = os.path.join(HOME_DIR, 'dev', 'cg100')
STORE = os.path.join(CG, 'rig')
TODO = os.environ.get('RIG_TODO') or os.path.join(CG, 'DEVICE-TODO.md')
MAIN_REPO = os.path.join(HOME_DIR, 'dev', 'cg100-addins')
HERE = os.path.dirname(os.path.realpath(__file__))
sys.path.insert(0, HERE)

KEYS = {
    "ON": 0x91, "HOME": 0x92, "PREVTAB": 0x93, "UP": 0x94, "NEXTTAB": 0x95, "PGUP": 0x96,
    "SETTINGS": 0x81, "BACK": 0x82, "LEFT": 0x83, "OK": 0x84, "RIGHT": 0x85, "PGDOWN": 0x86,
    "SHIFT": 0x71, "ALPHA": 0x72, "VARIABLE": 0x73, "DOWN": 0x74, "CATALOG": 0x75, "TOOLS": 0x76,
    "XTT": 0x61, "FRAC": 0x62, "SQRT": 0x63, "POW": 0x64, "SQUARE": 0x65, "EXP": 0x66,
    "COMMA": 0x51, "SIN": 0x52, "COS": 0x53, "TAN": 0x54, "LPAR": 0x55, "RPAR": 0x56,
    "7": 0x41, "8": 0x42, "9": 0x43, "DEL": 0x44,
    "4": 0x31, "5": 0x32, "6": 0x33, "MUL": 0x34, "DIV": 0x35,
    "1": 0x21, "2": 0x22, "3": 0x23, "PLUS": 0x24, "MINUS": 0x25,
    "0": 0x11, "DOT": 0x12, "EXP10": 0x13, "FORMAT": 0x14, "EXE": 0x15,
    "AC": 0x07,
}
# src/apps.c order, and each app's HOME badge key (home.c badge_keys, sim.c badge)
APPS = ["calc", "equation", "dist", "stat", "gt", "numineq", "recur", "conic", "g3d", "dyna",
        "sheet", "db", "python", "basen", "fin", "geom", "probsim", "memory", "sys", "exam", "econ"]
BADGE = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "XTT", "FRAC", "SQRT", "POW", "SQUARE", "EXP",
         "COMMA", "SIN", "COS", "TAN", "LPAR", "RPAR"]
NEVER_APPS = {"memory", "sys", "exam"}     # Memory deletes, System resets, Exam Mode needs hands
TAP_MS, GAP_MS = 90, 120
EP_OUT, EP_IN = 0x02, 0x81
PUT_CAP_OLD = 900 << 10
OS_W, OS_H = 384, 216
G3A_MAGIC = bytes(0xff ^ b for b in b"USBPower")


class RigError(Exception):
    pass


def say(*a):
    print(*a, flush=True)


# ---------------------------------------------------------------- DEVICE-TODO.md

def todo_lines():
    try:
        return open(TODO).read().splitlines()
    except FileNotFoundError:
        return []


def todo_add(job, text):
    """One line per check (job: what to check); the same line is not added twice."""
    line = "%s: %s" % (job, text)
    lines = todo_lines()
    if line in lines:
        return False
    if not lines:
        lines = ["# Device checks (one line each: job, what to check). Written by jobs that had no calculator; rig1 runs them."]
    lines.append(line)
    open(TODO, "w").write("\n".join(lines) + "\n")
    return True


def todo_remove(line):
    lines = [l for l in todo_lines() if l != line]
    open(TODO, "w").write("\n".join(lines) + "\n")


def job_name():
    return os.environ.get("RIG_JOB") or "rig"


def defer(cmd, what, reason="not connected"):
    """No calculator: note the device run and finish without failing."""
    added = todo_add(job_name(), "`%s` (%s)" % (cmd, what))
    say("calculator %s: %s DEVICE-TODO.md (%s)" % (reason, "added to" if added else "already in", cmd))
    return 0


# ---------------------------------------------------------------- USB

def usb_devices():
    """(device, kind) for every Casio device: kind 'link' (an add-in built on cg100-addins/lib
    is running and owns the cable), 'flash' (USB flash drive mode) or 'other'."""
    import usb.core
    out = []
    for dev in usb.core.find(find_all=True, idVendor=0x07CF):
        kind, intf = "other", None
        try:
            for cfg in dev:
                for i in cfg:
                    if i.bInterfaceClass == 0xFF and i.bInterfaceSubClass == 0x77:
                        kind, intf = "link", i.bInterfaceNumber
                    elif i.bInterfaceClass == 0x08 and kind != "link":
                        kind = "flash"
        except Exception:
            pass
        out.append((dev, kind, intf))
    return out


def lsusb_present():
    try:
        return "07cf:" in subprocess.run(["lsusb"], capture_output=True, text=True, timeout=10).stdout
    except Exception:
        return False


def find_link():
    for dev, kind, intf in usb_devices():
        if kind == "link":
            return dev, intf
    return None, None


def dev_node(dev):
    return "/dev/bus/usb/%03d/%03d" % (dev.bus, dev.address)


class Timeout(Exception):
    pass


class Link:
    """The add-in's side of the cable (lib/remote.c)."""

    def __init__(self, wait_s=0):
        self.dev = None
        self.open(wait_s)

    def open(self, wait_s):
        import usb.core, usb.util
        end = time.time() + wait_s
        while True:
            dev, intf = find_link()
            if dev is not None:
                break
            if time.time() >= end:
                raise RigError("no add-in link (is CG100+ running?)")
            time.sleep(0.5)
        if not os.access(dev_node(dev), os.W_OK):
            raise RigError("no permission for %s: run 'rig setup' once" % dev_node(dev))
        try:
            if dev.is_kernel_driver_active(intf):
                dev.detach_kernel_driver(intf)
        except Exception:
            pass
        # the kernel configured it already; setting it again resets the link and loses data
        try:
            dev.get_active_configuration()
        except usb.core.USBError:
            dev.set_configuration()
            time.sleep(0.5)
        usb.util.claim_interface(dev, intf)
        self.dev, self.intf = dev, intf

    def close(self):
        import usb.util
        if self.dev is not None:
            try:
                usb.util.dispose_resources(self.dev)
            except Exception:
                pass

    def send(self, mtype, payload=b""):
        msg = struct.pack("<III16s16s", 0x100, len(payload), 0, b"cg", mtype.encode()) + payload
        self.dev.write(EP_OUT, msg, timeout=2000)

    def read_message(self, timeout_s):
        import usb.core
        buf = bytearray()
        end = time.time() + timeout_s
        need = 44
        while len(buf) < need:
            if time.time() > end:
                raise Timeout()
            try:
                buf += self.dev.read(EP_IN, 65536, timeout=300)
            except usb.core.USBTimeoutError:
                continue
            if len(buf) >= 44 and need == 44:
                version, size, _ = struct.unpack_from("<III", buf, 0)
                if version != 0x100:
                    raise RigError("unexpected data on the link")
                need = 44 + size
        app = bytes(buf[12:28]).rstrip(b"\0").decode(errors="replace")
        mtype = bytes(buf[28:44]).rstrip(b"\0").decode(errors="replace")
        return app, mtype, bytes(buf[44:need])

    def text(self, timeout_s):
        end = time.time() + timeout_s
        while True:
            app, mtype, data = self.read_message(max(0.1, end - time.time()))
            if app == "fxlink" and mtype == "text":
                return data.decode(errors="replace")

    def ask(self, mtype, payload=b"", timeout_s=5.0):
        """Send and wait for the text answer; None when none comes (an older build)."""
        self.send(mtype, payload)
        try:
            return self.text(timeout_s)
        except Timeout:
            return None

    def press(self, name, ms=TAP_MS):
        self.send("keys", bytes([KEYS[name]]))
        time.sleep(ms / 1000)
        self.send("keys", b"")
        time.sleep(GAP_MS / 1000)

    def release_all(self):
        try:
            self.send("keys", b"")
        except Exception:
            pass

    def shot(self, kind="shot", timeout_s=6.0):
        from PIL import Image
        self.send(kind)
        end = time.time() + timeout_s
        while True:
            app, mtype, data = self.read_message(max(0.1, end - time.time()))
            if app == "fxlink" and mtype == "image":
                break
        w, h, fmt = struct.unpack_from("<III", data, 0)
        if fmt != 0:
            raise RigError("unexpected pixel format %d" % fmt)
        px = array.array("H", data[12:12 + w * h * 2])
        if sys.byteorder == "little":
            px.byteswap()                     # the calculator sends big-endian RGB565
        return Image.frombuffer("RGB", (w, h), px.tobytes(), "raw", "BGR;16", 0, 1)

    def after_restart(self, timeout_s, gone_s=60):
        """The add-in left (pute or restart): wait for its link to go, then for a new one."""
        old = (self.dev.bus, self.dev.address) if self.dev is not None else None
        self.close()
        end_gone = time.time() + gone_s
        while time.time() < end_gone:
            dev, _ = find_link()
            if dev is None or (dev.bus, dev.address) != old:
                break
            time.sleep(0.5)
        end = time.time() + timeout_s
        while time.time() < end:
            try:
                self.open(0)
                return True
            except RigError:
                time.sleep(1.0)
        return False

    def putstat(self, tries=6):
        """CG100+ reopens its link once at start-up, so try again on a fresh link."""
        import usb.core
        for _ in range(tries):
            try:
                r = self.ask("putstat", b"", 5)
                if r is not None:
                    return r
            except (usb.core.USBError, RigError):
                pass
            time.sleep(2.0)
            try:
                self.close()
                self.open(5)
            except (usb.core.USBError, RigError):
                pass
        return None


# ---------------------------------------------------------------- upload (lib/putrecv.c)

def be32(v):
    return struct.pack(">I", v)


def split(packed, cap):
    """Cut lzpack blocks into parts of at most cap packed bytes, the last as big as the cap
    allows (PUTPART.BIN stays small). Returns ([(packed_from, packed_to, file_at)], stage)
    or None. Same rule as the installer's src/link.rs split()."""
    edges = [(0, 0)]
    p = r = 0
    while p + 8 <= len(packed):
        clen = struct.unpack_from(">I", packed, p)[0]
        r += struct.unpack_from(">I", packed, p + 4)[0]
        p += 8 + clen
        edges.append((p, r))
    n = len(edges) - 1
    last = n
    while last > 0 and edges[n][0] - edges[last - 1][0] <= cap:
        last -= 1
    if last == n:
        return None
    cuts, i = [], 0
    while i < last:
        cuts.append(i)
        j = i
        while j < last and edges[j + 1][0] - edges[i][0] <= cap:
            j += 1
        if j == i:
            return None
        i = j
    cuts += [last, n]
    parts = [(edges[a][0], edges[b][0], edges[a][1]) for a, b in zip(cuts, cuts[1:])]
    return parts, edges[last][1]


def upload(link, raw, name, log=say):
    """Save raw as name on the calculator: one go when it packs into 900 KiB (any CG100+ takes
    that), else in parts (a CG100+ from cab1 on: it answers putv). Each pute restarts the
    add-in; the result is read with putstat on the new link. Returns the last putstat."""
    import lzpack
    packed = lzpack.pack(raw)
    name12 = name.encode()[:12].ljust(12, b"\0")
    if len(packed) <= PUT_CAP_OLD:
        sends = [(name12 + be32(len(packed)) + be32(len(raw)), packed, "put %s %d 0" % (name, len(raw)))]
    else:
        v = link.ask("putv", b"", 3)
        if not v or not v.startswith("putv 2 "):
            raise RigError("toobig: %d B packed, and the CG100+ on the calculator takes at most %d "
                           "in one go (it is from before cab1): put this build on once by USB Flash "
                           "(rig flash), then the cable takes any size" % (len(packed), PUT_CAP_OLD))
        sp = split(packed, int(v.split()[2]))
        if not sp:
            raise RigError("could not cut %d B into parts" % len(packed))
        parts, stage = sp
        sends = []
        for a, b, at in parts:
            head = name12 + be32(b - a) + be32(len(raw)) + be32(at) + be32(stage)
            want = ("put %s %d 0" % (name, len(raw)) if at == stage else None)
            sends.append((head, packed[a:b], want))
    log("  %s: %d B, packed %d B, %d part%s" % (name, len(raw), len(packed), len(sends), "" if len(sends) == 1 else "s"))
    reply = None
    for k, (head, data, want) in enumerate(sends):
        r = link.ask("putb", head, 5)
        if r != "ok 0":
            raise RigError("upload refused: %s" % r)
        t0 = time.time()
        for pos in range(0, len(data), 1024):
            r = link.ask("putc", data[pos:pos + 1024], 5)
            if r != "ok %d" % min(pos + 1024, len(data)):
                raise RigError("upload broke at %d: %s" % (pos, r))
        log("  part %d of %d sent in %.1f s; saving..." % (k + 1, len(sends), time.time() - t0))
        link.send("pute")
        last = k == len(sends) - 1
        staged = len(raw) if last else 0
        if not link.after_restart(600 + 600 * staged / 1e6 if last else 300):
            raise RigError("nostart: the calculator did not come back after saving")
        reply = link.putstat()
        log("  " + str(reply))
        if want and reply != want:
            raise RigError("not saved: %s" % reply)
        if not want and not (reply and reply.startswith("part %s " % name) and reply.endswith(" 0")):
            raise RigError("part not kept: %s" % reply)
    return reply


# ---------------------------------------------------------------- builds

def build_id_of(data):
    """CGBUILD:<id> in the file (lib/remote.c, since rig1), else None."""
    i = data.find(b"CGBUILD:")
    if i < 0:
        return None
    j = i + 8
    while j < len(data) and 32 < data[j] < 127:
        j += 1
    return data[i + 8:j].decode()


def file_id(data):
    return build_id_of(data) or "sha-" + hashlib.sha256(data).hexdigest()[:12]


def preflight(data):
    """Refuse a file that would need hands: not a g3a, or one that can't take the next reload."""
    problems = []
    if data[:8] != G3A_MAGIC:
        problems.append("not a .g3a file")
    for word in (b"putstat", b"restart", b"putb", b"putc", b"pute"):
        if word not in data:
            problems.append("no '%s' in it: it couldn't take the next reload over the cable" % word.decode())
            break
    return problems


def state():
    try:
        return json.load(open(os.path.join(STORE, "state.json")))
    except (FileNotFoundError, ValueError):
        return {}


def save_state(st):
    os.makedirs(STORE, exist_ok=True)
    json.dump(st, open(os.path.join(STORE, "state.json"), "w"), indent=1)


def stored(bid):
    return os.path.join(STORE, "builds", bid + ".g3a")


def keep_build(data):
    bid = file_id(data)
    os.makedirs(os.path.join(STORE, "builds"), exist_ok=True)
    p = stored(bid)
    if not os.path.exists(p):
        open(p, "wb").write(data)
    return bid


def repo_root():
    try:
        top = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True).stdout.strip()
        if top and os.path.isdir(os.path.join(top, "cgos")):
            return top
    except Exception:
        pass
    return MAIN_REPO


def resolve_build(arg):
    """-> (path, label)"""
    st = state()
    if not arg:
        return os.path.join(repo_root(), "cgos", "CGOS.g3a"), "this checkout"
    if arg in ("previous", "current") and st.get(arg):
        return stored(st[arg]), arg
    if os.path.exists(stored(arg)):
        return stored(arg), arg
    if os.path.isfile(arg):
        return arg, arg
    if os.path.isdir(arg):
        return os.path.join(arg, "cgos", "CGOS.g3a"), arg
    for d in (MAIN_REPO if arg == "main" else MAIN_REPO + "-" + arg,):
        if os.path.isdir(d):
            return os.path.join(d, "cgos", "CGOS.g3a"), arg
    raise RigError("no build '%s' (a .g3a, a folder, a worktree name, previous, or one of: %s)"
                   % (arg, ", ".join(sorted(f[:-4] for f in os.listdir(os.path.join(STORE, "builds")))) if os.path.isdir(os.path.join(STORE, "builds")) else "none stored"))


# ---------------------------------------------------------------- the calculator's state

def ask_ver(link):
    """('CG100+', build) since rig1; (None, None) from an older build."""
    r = link.ask("ver", b"", 1.5)
    if r and r.startswith("ver 1 "):
        app, _, b = r[6:].partition(" ")
        return app, b
    return None, None


def dark(img):
    lo, hi = img.convert("L").getextrema()
    return hi < 16


def wake(link):
    """CG100+'s own off (SHIFT+AC, Auto Power Off) leaves a black screen until ON."""
    try:
        img = link.shot()
    except Timeout:
        raise RigError("the add-in does not answer (stuck, or off with the link asleep): needs a person")
    if dark(img):
        say("  screen dark (CG100+ off): pressing ON")
        link.press("ON")
        time.sleep(1.0)
        img = link.shot()
    return img


def go_home(link, settle=0.6):
    link.press("HOME")
    time.sleep(settle)


def cmd_status(args):
    devs = usb_devices()
    if not devs:
        n = sum(1 for l in todo_lines() if l and not l.startswith("#"))
        say("calculator: not connected" + (" (lsusb shows a Casio device, but pyusb can't see it)" if lsusb_present() else ""))
        say("DEVICE-TODO.md: %d line%s waiting" % (n, "" if n == 1 else "s"))
        return 0
    kinds = [k for _, k, _ in devs]
    if "link" not in kinds:
        if "flash" in kinds:
            say("calculator: connected as a USB flash drive (no add-in running): 'rig flash' can copy a build")
        else:
            say("calculator: connected, but no add-in has the cable (the OS's USB popup, or an add-in "
                "without the link): CG100+ is not running")
        return 0
    st = state()
    link = Link(5)
    try:
        app, b = ask_ver(link)
        ps = link.ask("putstat", b"", 3)
        if app:
            note = ""
            for k in ("current", "previous"):
                if st.get(k) == b:
                    note = " (= rig's %s)" % k
            say("calculator: connected, %s running, build %s%s" % (app, b, note))
        elif ps:
            say("calculator: connected, CG100+ from before rig1 running (no build id; rig's current: %s)"
                % st.get("current", "?"))
        else:
            say("calculator: connected, an add-in with the link is running (not CG100+, or it does not answer)")
        if ps:
            say("last upload: %s" % ps)
        if st.get("previous"):
            say("previous build (fallback): %s" % st["previous"])
        try:
            img = link.shot()
            p = os.path.join(STORE, "status.png")
            os.makedirs(STORE, exist_ok=True)
            img.save(p)
            say("screen: %s, saved to %s" % ("dark (CG100+ off)" if dark(img) else "on", p))
        except Timeout:
            say("screen: no screenshot (the add-in does not answer)")
    finally:
        link.release_all()
        link.close()
    return 0


def verify_running(link, want_id, raw_len):
    """After a reload: the right build answers and draws a screen."""
    app, b = ask_ver(link)
    if want_id and not want_id.startswith("sha-"):
        if b != want_id:
            return "it answers build %s, not %s" % (b, want_id)
    try:
        img = link.shot()
    except Timeout:
        return "no screenshot"
    lo, hi = img.convert("L").getextrema()
    if lo == hi:
        return "blank screen"
    return None


def cmd_reload(args):
    build = None
    do_build = "--build" in args
    rest = [a for a in args if a != "--build"]
    if rest:
        build = rest[0]
    path, label = resolve_build(build)
    if do_build:
        root = os.path.dirname(os.path.dirname(path))
        say("building %s ..." % root)
        r = subprocess.run(["./build.sh", "cgos"], cwd=root, capture_output=True, text=True)
        if r.returncode:
            say(r.stdout[-2000:])
            raise RigError("build failed")
    if not os.path.exists(path):
        raise RigError("no file %s (build it: ./build.sh cgos, or rig reload --build)" % path)
    data = open(path, "rb").read()
    bad = preflight(data)
    if bad:
        raise RigError("refusing %s: %s" % (path, "; ".join(bad)))
    bid = keep_build(data)
    say("build %s (%s, %d B)" % (bid, path, len(data)))
    devs = usb_devices()
    if not any(k == "link" for _, k, _ in devs):
        why = "not connected" if not devs else "connected without CG100+ running"
        return defer("rig reload %s" % stored(bid), "check: the calculator restarts into build %s with no key pressed, rig status shows it" % bid, why)
    st = state()
    link = Link(5)
    try:
        wake(link)
        old_app, old_b = ask_ver(link)
        go_home(link, 0)
        say("  on HOME; waiting 6 s for CG100+'s pause save before it restarts")
        link.release_all()
        time.sleep(6)
        try:
            upload(link, data, "CGOS.g3a")
        except RigError as e:
            msg = str(e)
            if msg.startswith("toobig"):
                todo_add(job_name(), "`rig flash %s` (the CG100+ on the calculator is from before cab1: one USB Flash update, then rig reload works for any size)" % stored(bid))
                raise
            if msg.startswith("nostart"):
                st["bad"] = bid
                save_state(st)
                todo_add(job_name(), "build %s did not start after rig reload: press EXIT/AC on the calculator, then `rig flash previous` (pick USB Flash when asked)" % bid)
                raise RigError(msg + ". It needs a person: see DEVICE-TODO.md (rig flash previous puts the last good build back by USB Flash)")
            raise
        problem = verify_running(link, bid, len(data))
        if problem:
            say("  the new build is not right: %s" % problem)
            prev = st.get("current")
            if prev and prev != bid and os.path.exists(stored(prev)):
                say("  putting the previous build %s back" % prev)
                upload(link, open(stored(prev), "rb").read(), "CGOS.g3a")
                st["bad"] = bid
                save_state(st)
                raise RigError("build %s failed (%s); %s is back on the calculator" % (bid, problem, prev))
            raise RigError("build %s failed (%s) and there is no previous build to put back" % (bid, problem))
        if st.get("current") != bid:
            st["previous"], st["current"] = st.get("current") or (old_b if old_b else None), bid
        st.setdefault("history", []).append({"id": bid, "at": datetime.datetime.now().isoformat(timespec="seconds"), "from": path})
        st["history"] = st["history"][-30:]
        save_state(st)
        go_home(link, 0.3)
        say("reloaded: %s running (previous: %s)" % (bid, st.get("previous")))
        return 0
    finally:
        link.release_all()
        link.close()


def cmd_flash(args):
    path, label = resolve_build(args[0] if args else None)
    data = open(path, "rb").read()
    bad = preflight(data)
    if bad:
        raise RigError("refusing %s: %s" % (path, "; ".join(bad)))
    bid = keep_build(data)
    push = os.path.join(CG, "bin", "cg100-push")
    if not any(k == "flash" for _, k, _ in usb_devices()):
        say("waiting up to 10 min for USB Flash: on the calculator, unplug and plug in the cable "
            "(from the OS's HOME) and pick USB Flash")
    r = subprocess.run([push, "%s=CGOS.g3a" % stored(bid)], env=dict(os.environ, CG100_WAIT="600"))
    if r.returncode:
        return defer("rig flash %s" % stored(bid), "put build %s on by USB Flash" % bid, "not in USB Flash mode")
    st = state()
    if st.get("current") != bid:
        st["previous"], st["current"] = st.get("current"), bid
        save_state(st)
    say("copied %s as CGOS.g3a; start CG100+ from the add-ins menu" % bid)
    return 0


# ---------------------------------------------------------------- run

def parse_steps(argv):
    steps = []
    for a in argv:
        up = a.upper()
        if up == "SHOT" or up.startswith("SHOT="):
            steps.append(("shot", a[5:] if "=" in a else ""))
        elif up == "OSSHOT" or up.startswith("OSSHOT="):
            steps.append(("osshot", a[7:] if "=" in a else ""))
        elif up.startswith("WAIT="):
            steps.append(("wait", int(a[5:])))
        elif up.startswith("HOLD="):
            name, _, ms = up[5:].partition(":")
            if name not in KEYS:
                raise RigError("unknown key " + name)
            steps.append(("key", (name, int(ms or 500))))
        elif up.startswith("CFG="):
            steps.append(("ask", ("cfg", a[4:].encode())))
        elif up in ("PUTSTAT", "VER", "MEM"):
            steps.append(("ask", (a.lower(), b"")))
        elif up.startswith("BL="):
            v = a[3:].lower()
            steps.append(("ask", ("bl", bytes([255 if v in ("os", "restore") else int(v) & 0xff]))))
        elif up == "RESTART":
            steps.append(("restart", None))
        elif up in KEYS:
            steps.append(("key", (up, TAP_MS)))
        else:
            raise RigError("unknown step '%s' (keys: %s)" % (a, " ".join(KEYS)))
    return steps


def restart(link):
    link.send("restart")
    try:
        link.text(3)
    except Timeout:
        pass
    if not link.after_restart(90, gone_s=20):
        raise RigError("CG100+ did not come back after the restart")
    time.sleep(1.0)


def cmd_run(args):
    safe = "--safe" in args
    steps = parse_steps([a for a in args if a != "--safe"])
    if not any(k == "link" for _, k, _ in usb_devices()):
        return defer("rig run %s" % " ".join(args), "replay these keys")
    link = Link(5)
    shots = 0
    try:
        wake(link)
        if safe:
            if link.ask("sandbox", b"", 2) != "sandbox 1":
                raise RigError("this build has no sandbox (from before rig1): run without --safe")
        for kind, arg in steps:
            if kind == "wait":
                time.sleep(arg / 1000)
            elif kind == "key":
                link.press(*arg)
            elif kind == "ask":
                say(link.ask(arg[0], arg[1], 20))
            elif kind == "restart":
                restart(link)
                say("restarted")
            else:
                path = arg
                if not path:
                    folder = os.path.join(STORE, "shots")
                    os.makedirs(folder, exist_ok=True)
                    shots += 1
                    path = os.path.join(folder, time.strftime("%H%M%S") + "-%d.png" % shots)
                time.sleep(0.15)
                link.shot(kind).save(path)
                say(path)
        if safe:
            restart(link)
    finally:
        link.release_all()
        link.close()
    return 0


# ---------------------------------------------------------------- replay

SIM_ENV = ("SIM_APP", "SIM_VANILLA", "SIM_RAD", "SIM_DEG", "SIM_FULL", "SIM_PANEL", "SIM_STORE", "SIM_X",
           "SIM_VARS", "SIM_ANS", "SIM_ABI")
WRAPPER = r'''#!/usr/bin/env python3
import json, os, sys
keep = %r
rec = {"env": {k: os.environ[k] for k in keep if k in os.environ}, "args": sys.argv[1:]}
with open(%r, "a") as f:
    f.write(json.dumps(rec) + "\n")
os.execv(%r, [%r] + sys.argv[1:])
'''


def link_tree(src, dst, skip=()):
    os.makedirs(dst, exist_ok=True)
    for n in os.listdir(src):
        if n not in skip:
            os.symlink(os.path.join(src, n), os.path.join(dst, n))


def record_calls(root, suite, log=say):
    """Run the suite with a sim that writes down every call (env and keys), then hands over
    to the real sim. Returns the calls, each once, in order."""
    tests = os.path.join(root, "cgos", "tests")
    sim = os.path.join(root, "cgos", "sim", "build", "sim")
    if not os.path.exists(os.path.join(tests, suite + ".py")):
        raise RigError("no suite %s in %s" % (suite, tests))
    if not os.path.exists(sim):
        subprocess.run([os.path.join(root, "cgos", "sim", "build.sh")], check=True, capture_output=True)
    tmp = tempfile.mkdtemp(prefix="rigrec")
    calls = os.path.join(tmp, "calls.jsonl")
    t = os.path.join(tmp, "cgos")
    link_tree(os.path.join(root, "cgos"), t, skip=("sim", "tests"))
    link_tree(os.path.join(root, "cgos", "sim"), os.path.join(t, "sim"), skip=("build",))
    link_tree(os.path.join(root, "cgos", "sim", "build"), os.path.join(t, "sim", "build"), skip=("sim",))
    link_tree(tests, os.path.join(t, "tests"))
    os.symlink(os.path.join(root, "lib"), os.path.join(tmp, "lib"))
    w = os.path.join(t, "sim", "build", "sim")
    open(w, "w").write(WRAPPER % (SIM_ENV, calls, sim, sim))
    os.chmod(w, 0o755)
    log("recording %s's simulator calls ..." % suite)
    env = dict(os.environ, SIM_VANILLA="1", SIM_RAD="1")      # as tests/run.sh
    subprocess.run([sys.executable, os.path.join(t, "tests", suite + ".py")], cwd=os.path.join(t, "tests"),
                   env=env, capture_output=True, timeout=1800)
    seen, out = set(), []
    for line in (open(calls).read().splitlines() if os.path.exists(calls) else []):
        rec = json.loads(line)
        k = json.dumps(rec, sort_keys=True)
        if k not in seen:
            seen.add(k)
            out.append(rec)
    shutil.rmtree(tmp, ignore_errors=True)
    return out


def device_plan(rec):
    """-> (app, cfg, keys) for the calculator, or (None, reason)."""
    env, args = rec["env"], rec["args"]
    for k in ("SIM_STORE", "SIM_X", "SIM_VARS", "SIM_ANS", "SIM_ABI"):
        if k in env:
            return None, "uses %s (simulator-only state)" % k
    if any(a.startswith("-") for a in args):
        return None, "not a key list"
    app = env.get("SIM_APP", "calc")
    if app in NEVER_APPS:
        return None, "app %s is never driven by the rig" % app
    if app not in APPS and app not in ("home", "os"):
        return None, "app %s" % app
    keys = list(args)
    if keys and keys[0] == "HOME":
        keys = keys[1:]
    while keys and keys[0].startswith("wait="):
        keys = keys[1:]
    if app in APPS and app not in ("calc", "sys") and keys and keys[0] == BADGE[APPS.index(app)]:
        keys = keys[1:]                     # the sim skips it too: rig presses it from HOME
    if app == "calc" and "SIM_APP" not in env and keys and keys[0] == "1":
        keys = keys[1:]
    for k in keys:
        if k not in KEYS and not k.startswith("wait="):
            return None, "key %s" % k
    if "SIM_FULL" in env or "SIM_PANEL" in env:
        return None, "Full Screen / panel frames"
    cfg = "extras=%d angle=%d" % (0 if "SIM_VANILLA" in env else 1, 0 if "SIM_DEG" in env else 1 if "SIM_RAD" in env else 0)
    return (app, cfg, keys), None


def sim_frame(root, rec):
    from PIL import Image
    import io
    env = dict(os.environ)
    for k in SIM_ENV:
        env.pop(k, None)
    env.update(rec["env"])
    r = subprocess.run([os.path.join(root, "cgos", "sim", "build", "sim")] + rec["args"], env=env,
                       capture_output=True, timeout=120)
    return Image.open(io.BytesIO(r.stdout)).convert("RGB")


def to565(img):
    return [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) for r, g, b in img.getdata()]


def crop_os(img):
    w, h = img.size
    if (w, h) == (OS_W, OS_H):
        return img
    x, y = (w - OS_W) // 2, (h - OS_H) // 2
    return img.crop((x, y, x + OS_W, y + OS_H))


def diff(a, b):
    """Pixels that differ at the panel's 16-bit colour, and the mask."""
    pa, pb = to565(a), to565(b)
    mask = [x != y for x, y in zip(pa, pb)]
    return sum(mask), mask


def sheet(sim, dev, mask, path):
    from PIL import Image
    w, h = sim.size
    out = Image.new("RGB", (w * 3 + 8, h), (128, 128, 128))
    out.paste(sim, (0, 0))
    out.paste(dev, (w + 4, 0))
    d = dev.convert("L").convert("RGB")
    px = d.load()
    for i, m in enumerate(mask):
        if m:
            px[i % w, i // w] = (255, 0, 0)
    out.paste(d, (2 * w + 8, 0))
    out.save(path)


class SimDevice:
    """RIG_FAKE=sim: a stand-in for the calculator made of the simulator's whole CG100+
    (SIM_APP=os: HOME, the app picked, HOME again), so 'rig replay' can be tried with no
    calculator. One difference: the calculator keeps each app's state between cases, this
    starts afresh at every HOME."""

    def __init__(self, root):
        self.root, self.keys, self.cfg = root, [], {"extras": 1, "angle": 0}

    def ask(self, mtype, payload=b"", timeout_s=5.0):
        if mtype == "ver":
            return "ver 1 CG100+ sim"
        if mtype == "sandbox":
            return "sandbox 1"
        if mtype == "cfg":
            for kv in payload.decode().split():
                k, _, v = kv.partition("=")
                self.cfg[k] = int(v)
            return "cfg extras=%d angle=%d" % (self.cfg["extras"], self.cfg["angle"])
        return None

    def press(self, name, ms=TAP_MS):
        if name == "HOME":
            self.keys = []
        else:
            self.keys.append(name)

    def shot(self, kind="shot", timeout_s=6.0):
        env = {"SIM_APP": "os"}
        if not self.cfg["extras"]:
            env["SIM_VANILLA"] = "1"
        if self.cfg["angle"] == 1:
            env["SIM_RAD"] = "1"
        img = sim_frame(self.root, {"env": env, "args": self.keys})
        from PIL import Image
        panel = Image.new("RGB", (396, 224))
        panel.paste(img, (6, 4))
        return panel

    def release_all(self):
        pass

    def close(self):
        pass


def settle_shot(link, ref, tries=4):
    """The screen once it stops changing; with the cursor blinking, the closer of two shots
    taken 0.5 s apart."""
    best = None
    prev = None
    for _ in range(tries):
        img = crop_os(link.shot())
        n, mask = diff(ref, img)
        if best is None or n < best[0]:
            best = (n, mask, img)
        if n == 0:
            break
        if prev is not None and diff(prev, img)[0] < 400:
            break                          # only the cursor (or nothing) changes now
        prev = img
        time.sleep(0.5)
    return best


def cmd_replay(args):
    suite, filt, limit, fresh, out = None, None, 0, False, None
    it = iter(args)
    for a in it:
        if a == "-k":
            filt = next(it)
        elif a == "-n":
            limit = int(next(it))
        elif a == "--fresh":
            fresh = True
        elif a == "--out":
            out = next(it)
        elif not suite:
            suite = a
    if not suite:
        raise RigError("rig replay SUITE")
    root = repo_root()
    if not os.path.exists(os.path.join(root, "cgos", "tests", suite + ".py")) and os.path.exists(
            os.path.join(root, "cgos", "tests", suite + "test.py")):
        suite += "test"
    fake = os.environ.get("RIG_FAKE") == "sim"
    if not fake and not any(k == "link" for _, k, _ in usb_devices()):
        return defer("rig replay %s" % " ".join(args), "compare the calculator's screens with the simulator's frames")
    calls = record_calls(root, suite)
    plan = []
    skipped = {}
    for rec in calls:
        p, why = device_plan(rec)
        if p is None:
            skipped[why] = skipped.get(why, 0) + 1
            continue
        if filt and filt not in " ".join(rec["args"]):
            continue
        plan.append((rec, p))
    if limit:
        plan = plan[:limit]
    out = out or os.path.join(STORE, "replay", "%s-%s" % (suite, time.strftime("%m%d-%H%M%S")))
    os.makedirs(out, exist_ok=True)
    say("%s: %d simulator calls, %d to replay, %d skipped%s" % (suite, len(calls), len(plan), sum(skipped.values()),
        "".join("\n  skipped %d: %s" % (n, w) for w, n in sorted(skipped.items()))))
    link = SimDevice(root) if fake else Link(5)
    results = []
    try:
        if not fake:
            wake(link)
        if link.ask("sandbox", b"", 2) != "sandbox 1":
            raise RigError("the build on the calculator has no sandbox (from before rig1): a replay could "
                           "change the student's files, so it doesn't run. rig reload a build from rig1 on")
        cfg_now = link.ask("cfg", b"", 2)
        for n, (rec, (app, cfg, keys)) in enumerate(plan):
            if fresh and not fake:
                restart(link)
                link.ask("sandbox", b"", 2)
                cfg_now = link.ask("cfg", b"", 2)
            if cfg_now != "cfg " + cfg:
                cfg_now = link.ask("cfg", cfg.encode(), 2)
            link.press("HOME")
            time.sleep(0.4)
            if app in APPS:
                link.press(BADGE[APPS.index(app)])
                time.sleep(0.6)
            for k in keys:
                if k.startswith("wait="):
                    time.sleep(int(k[5:]) / 1000)
                else:
                    link.press(k)
            time.sleep(0.3)
            ref = sim_frame(root, rec)
            px, mask, img = settle_shot(link, ref)
            name = "%03d" % n
            sheet(ref, img, mask, os.path.join(out, name + ".png"))
            results.append((name, px, app, " ".join(rec["args"])))
            say("  %s %6d px  %s: %s" % (name, px, app, " ".join(rec["args"])[:90]))
    finally:
        try:
            if not fake:
                say("  restarting CG100+ (ends the sandbox: the student's files are read back)")
                restart(link)
                go_home(link, 0.3)
        finally:
            link.release_all()
            link.close()
    same = sum(1 for r in results if r[1] == 0)
    with open(os.path.join(out, "summary.txt"), "w") as f:
        f.write("rig replay %s: %d same, %d differ, %d skipped (sheets: simulator | calculator | differences in red)\n"
                % (suite, same, len(results) - same, sum(skipped.values())))
        for r in results:
            f.write("%s %6d px  %s: %s\n" % r)
    say("%s: %d of %d screens the same as the simulator; summary %s" % (suite, same, len(results), os.path.join(out, "summary.txt")))
    return 0


# ---------------------------------------------------------------- todo, setup

def cmd_todo(args):
    if args and args[0] == "add":
        if len(args) < 3:
            raise RigError("rig todo add JOB TEXT")
        say("added" if todo_add(args[1], " ".join(args[2:])) else "already there")
        return 0
    lines = [l for l in todo_lines() if l.strip() and not l.startswith("#")]
    if args and args[0] == "run":
        if not any(k == "link" for _, k, _ in usb_devices()):
            say("calculator not connected: nothing run")
            return 0
        for l in lines:
            m = re.search(r"`(rig [^`]+)`", l)
            if not m or "rig flash" in m.group(1):
                continue
            say("> " + m.group(1))
            r = subprocess.run([sys.executable, os.path.realpath(__file__)] + m.group(1).split()[1:])
            if r.returncode == 0:
                todo_remove(l)
        lines = [l for l in todo_lines() if l.strip() and not l.startswith("#")]
    for i, l in enumerate(lines, 1):
        say("%2d. %s" % (i, l))
    return 0


UDEV = '''# rig1: the fx-CG100 (Casio, 07cf) for the user's tools without sudo: the add-in link
# (cg100-remote, rig) and the USB flash drive (udisks mounts it)
SUBSYSTEM=="usb", ATTR{idVendor}=="07cf", MODE="0660", GROUP="plugdev", TAG+="uaccess"
'''
POLKIT = '''// rig1: mount, unmount and power off removable drives (the fx-CG100's USB Flash mode)
// for %s without a password prompt, also from tmux/ssh sessions
polkit.addRule(function(action, subject) {
    if (subject.user == "%s" &&
        (action.id.indexOf("org.freedesktop.udisks2.filesystem-mount") == 0 ||
         action.id.indexOf("org.freedesktop.udisks2.filesystem-unmount-others") == 0 ||
         action.id.indexOf("org.freedesktop.udisks2.power-off-drive") == 0 ||
         action.id.indexOf("org.freedesktop.udisks2.eject-media") == 0)) {
        return polkit.Result.YES;
    }
});
'''


def sudo_write(path, text):
    r = subprocess.run(["sudo", "-n", "tee", path], input=text, text=True, capture_output=True)
    if r.returncode:
        raise RigError("could not write %s: %s" % (path, r.stderr.strip()))


def cmd_setup(args):
    import getpass
    user = getpass.getuser()
    sudo_write("/etc/udev/rules.d/70-cg100.rules", UDEV)
    subprocess.run(["sudo", "-n", "udevadm", "control", "--reload-rules"])
    subprocess.run(["sudo", "-n", "udevadm", "trigger", "--subsystem-match=usb", "--attr-match=idVendor=07cf"])
    sudo_write("/etc/polkit-1/rules.d/50-cg100-udisks.rules", POLKIT % (user, user))
    say("udev: /etc/udev/rules.d/70-cg100.rules; polkit: /etc/polkit-1/rules.d/50-cg100-udisks.rules")
    return 0


def main(argv):
    if len(argv) < 2 or argv[1] in ("-h", "--help", "help"):
        say(__doc__)
        return 0
    cmds = {"status": cmd_status, "reload": cmd_reload, "run": cmd_run, "replay": cmd_replay,
            "flash": cmd_flash, "todo": cmd_todo, "setup": cmd_setup}
    fn = cmds.get(argv[1])
    if not fn:
        say("unknown command %s\n%s" % (argv[1], __doc__))
        return 2
    try:
        return fn(argv[2:])
    except RigError as e:
        say("rig %s: %s" % (argv[1], e))
        return 1
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    sys.exit(main(sys.argv))
