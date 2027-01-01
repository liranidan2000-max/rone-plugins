"""SteadyDownload against a server that goes silent on purpose.  python run.py <steady_download_test> [curl]
Every case has its own path, so all of them run at the same time. Exit 1 when one fails."""
import hashlib, http.server, json, os, shutil, subprocess, sys, tempfile, threading, time
from concurrent.futures import ThreadPoolExecutor

exe = os.path.abspath(sys.argv[1])
curl = sys.argv[2] if len(sys.argv) > 2 else ("/usr/bin/curl" if sys.platform == "darwin" else r"C:\Windows\System32\curl.exe")
BODY = os.urandom(1 << 20) * 3
SHA = hashlib.sha256(BODY).hexdigest()
seen, lock, stop = {}, threading.Lock(), threading.Event()


class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def quiet(self): stop.wait(40); self.close_connection = True
    def head(self, code, length, **extra):
        self.send_response(code); self.send_header("Content-Length", str(length)); self.send_header("Connection", "close")
        for k, v in extra.items(): self.send_header(k.replace("_", "-"), v)
        self.end_headers(); self.close_connection = True
    def do_HEAD(self):
        k = self.path[1:]
        if k == "silent-all": return self.quiet()
        if k == "redirect": return self.head(302, 0, Location="/good")
        if k.startswith("gone"): return self.head(404, 99)
        self.head(200, len(BODY))
    def do_GET(self):
        k = self.path[1:]
        rng = self.headers.get("Range")
        with lock:
            seen.setdefault(k, []).append(rng); n = len(seen[k])
        start = int(rng.split("=")[1].split("-")[0]) if rng else 0
        if k == "redirect": return self.head(302, 0, Location="/good")
        if k.startswith("gone"): return self.head(404, 0)
        if k.startswith("busy") or (k == "heals" and n < 4): return self.head(503, 0)
        if (k == "blink" and 1 < n < 7) or (k == "crawl" and n % 2 == 0):      # cut before a byte, as without a network
            self.connection.close(); self.close_connection = True; return
        if k == "keep" and n == 2: return self.quiet()
        if k in ("silent-all", "silent-body"): return self.quiet()
        if k.startswith("dead"):
            self.head(200, len(BODY)); self.wfile.flush(); return self.quiet()
        if k == "norange" and rng:
            start = 0; part = BODY
            self.head(200, len(BODY))
        elif start: part = BODY[start:]; self.head(206, len(part), Content_Range=f"bytes {start}-{len(BODY)-1}/{len(BODY)}")
        else: part = BODY; self.head(200, len(part))
        if k == "crawl":
            self.wfile.write(part[:1 << 18]); self.wfile.flush(); self.connection.close(); return
        if k == "trickle":                                                     # 100 KB and a cut, every time, for longer than the offline limit
            time.sleep(.2); self.wfile.write(part[:100000]); self.wfile.flush(); self.connection.close(); return
        if k in ("half", "norange", "blink", "keep", "site-cut") and n == 1:
            self.wfile.write(part[:len(BODY)//2]); self.wfile.flush(); return self.quiet()
        if k == "thirds" and n < 3:
            self.wfile.write(part[:1 << 20]); self.wfile.flush(); return self.quiet()
        if k == "drop" and n == 1:
            self.wfile.write(part[:len(BODY)//2]); self.wfile.flush(); self.connection.close(); return
        self.wfile.write(part)


class S(http.server.ThreadingHTTPServer):
    daemon_threads = True
    def handle_error(self, *a): pass

srv = S(("127.0.0.1", 0), H)
threading.Thread(target=srv.serve_forever, daemon=True).start()
base = f"http://127.0.0.1:{srv.server_port}/"
tmp = tempfile.mkdtemp(prefix="steady-dl-")

def run(name, *paths, cancel=0):
    out = subprocess.run([exe, "fetch", curl, os.path.join(tmp, name + ".part"), str(cancel), *["http://127.0.0.1" + p if p[0] == ":" else base + p for p in paths]],
                         capture_output=True, text=True, timeout=55).stdout
    return json.loads(out)

good = lambda r: r["ok"] and r["sha"] == SHA
# goes on from the half that came; a curl ended while the computer is busy may still hold the last few KB
from_half = lambda rng: rng is not None and 0 <= len(BODY) // 2 - int(rng[6:-1]) <= 65536
CASES = {
    "plain":        (("good",), {}, lambda r: good(r) and r["tries"] == 1 and r["total"] == len(BODY)),
    "redirect":     (("redirect",), {}, lambda r: good(r) and r["total"] == len(BODY)),
    "half-stall":   (("half",), {}, lambda r: good(r) and r["tries"] == 2 and from_half(seen["half"][1])),
    "two-stalls":   (("thirds",), {}, lambda r: good(r) and r["tries"] == 3),
    "drop":         (("drop",), {}, lambda r: good(r) and r["tries"] == 2 and seen["drop"][1] is not None),
    "no-range":     (("norange",), {}, lambda r: good(r) and len(seen["norange"]) == 3 and from_half(seen["norange"][1]) and seen["norange"][2] is None),
    # what a second pair of eyes found before 2.1.83 went out
    "wifi-blinks":  (("blink",), {}, lambda r: good(r) and r["tries"] == 7 and from_half(seen["blink"][6])),
    "keeps-half":   (("keep", "site-cut"), {}, lambda r: good(r) and not r["other"] and len(seen["site-cut"]) == 1 and from_half(seen["keep"][2])),
    "busy-heals":   (("heals",), {}, lambda r: good(r) and r["tries"] == 4),
    "crawls":       (("crawl",), {}, lambda r: good(r) and r["tries"] > 12),
    "trickles":     (("trickle",), {}, lambda r: good(r) and r["ms"] > 6000),
    "offline":      ((":1/x", ":1/y"), {}, lambda r: not r["ok"] and 1400 < r["ms"] < 12000 and not r["stalled"]),
    "zero-percent": (("silent-all", "site-a"), {}, lambda r: good(r) and r["other"] and r["ms"] < 15000),
    "dead-body":    (("dead1", "site-b"), {}, lambda r: good(r) and r["other"]),
    "busy":         (("busy1", "site-c"), {}, lambda r: good(r) and r["other"]),
    "no-site":      (("dead2", "gone-site"), {}, lambda r: not r["ok"] and r["stalled"] and r["http"] == 0 and len(seen["dead2"]) == 4),
    "all-dead":     (("dead3", "dead4"), {}, lambda r: not r["ok"] and r["stalled"] and r["ms"] < 40000 and len(seen["dead3"]) == 4 and len(seen["dead4"]) == 2),
    "busy-only":    (("busy2",), {}, lambda r: not r["ok"] and r["http"] == 503 and r["tries"] == 4),
    "gone":         (("gone1", "site-d"), {}, lambda r: not r["ok"] and r["http"] == 404 and r["tries"] == 1 and "site-d" not in seen),
    "cancel-size":  (("silent-all",), {"cancel": 700}, lambda r: r["cancelled"] and not r["ok"] and r["ms"] < 1500),
    "cancel-body":  (("dead5",), {"cancel": 900}, lambda r: r["cancelled"] and not r["ok"] and r["ms"] < 1800),
}
bad = 0
with ThreadPoolExecutor(len(CASES)) as ex:
    jobs = {n: ex.submit(run, n, *p, **kw) for n, (p, kw, _) in CASES.items()}
    for n, j in jobs.items():
        try: r = j.result(); ok = bool(CASES[n][2](r)) and not r["backwards"]
        except Exception as e: r, ok = repr(e), False
        bad += not ok
        print("PASS" if ok else "FAIL", n, "" if ok else r, "" if ok else seen)
stop.set()

cat = os.path.join(tmp, "v.json")
json.dump({"plugins": [{"id": "A", "version": "2.0.1.508", "version_mac": "2.0.0.488"}, {"id": "B", "version": "1.0.0.1"}]}, open(cat, "w"))
got = subprocess.run([exe, "catalog", cat], capture_output=True, text=True).stdout.split("\n")
ok = [x.strip() for x in got if x.strip()] == ["win A 2.0.1.508", "win B 1.0.0.1", "mac A 2.0.0.488", "mac B 1.0.0.1", "root A 2.0.1.508", "root B 1.0.0.1"]
bad += not ok; print("PASS" if ok else "FAIL", "catalog", "" if ok else got)
got = subprocess.run([exe, "routes"], capture_output=True, text=True).stdout.strip()
ok = got == "https://roneaudio.com/download/reverb/mac|||"
bad += not ok; print("PASS" if ok else "FAIL", "routes", "" if ok else got)
shutil.rmtree(tmp, ignore_errors=True)
print("ALL PASS" if not bad else f"{bad} FAILED", flush=True); os._exit(1 if bad else 0)
