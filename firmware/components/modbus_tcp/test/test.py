"""Test of the modbus_tcp server: ESPHome built as a Linux program (mbtest.yaml), then: python3 test.py [lan_ip].
Build and run (from this directory):
  esphome compile mbtest.yaml && ./.esphome/build/mbtest/.pioenvs/mbtest/program &
Optional argument lan_ip (this machine's LAN address) adds a test that a client outside allowed_ips is rejected."""
import socket, struct, time, sys
HOST, PORT = "127.0.0.1", 15020
tid = 0
def frame(unit, pdu):
    global tid; tid += 1
    return struct.pack(">HHHB", tid, 0, len(pdu) + 1, unit) + pdu
def recv(s, timeout=1.0):
    s.settimeout(timeout)
    try:
        h = s.recv(7)
        if len(h) < 7: return None
        t, p, l, u = struct.unpack(">HHHB", h)
        body = b""
        while len(body) < l - 1: body += s.recv(l - 1 - len(body))
        return body
    except socket.timeout:
        return None
def q(s, unit, pdu, timeout=1.0):
    s.sendall(frame(unit, pdu)); return recv(s, timeout)
ok = True
def check(name, got, exp):
    global ok
    r = "OK " if got == exp else "FAIL"
    if got != exp: ok = False
    print(f"[{r}] {name}: {got.hex() if isinstance(got, bytes) else got} (expected {exp.hex() if isinstance(exp, bytes) else exp})")
s = socket.create_connection((HOST, PORT))
check("FC03 read 1..2", q(s, 1, bytes([3, 0, 1, 0, 2])), bytes([3, 4, 0, 2, 0, 240]))
check("FC04 read 10 (int16 -55)", q(s, 1, bytes([4, 0, 10, 0, 1])), bytes([4, 2]) + struct.pack(">h", -55))
check("FC03 read 11 (no value = 0x8000)", q(s, 1, bytes([3, 0, 11, 0, 1])), bytes([3, 2, 0x80, 0]))
check("FC06 write 1=3 (echo)", q(s, 1, bytes([6, 0, 1, 0, 3])), bytes([6, 0, 1, 0, 3]))
check("  read after write", q(s, 1, bytes([3, 0, 1, 0, 1])), bytes([3, 2, 0, 3]))
check("FC06 write 1=9 (bad value)", q(s, 1, bytes([6, 0, 1, 0, 9])), bytes([0x86, 3]))
check("FC06 write 10 (read-only)", q(s, 1, bytes([6, 0, 10, 0, 1])), bytes([0x86, 2]))
check("FC16 write 1..2 = 5, 220", q(s, 1, bytes([0x10, 0, 1, 0, 2, 4, 0, 5, 0, 220])), bytes([0x10, 0, 1, 0, 2]))
check("  read after write", q(s, 1, bytes([3, 0, 1, 0, 2])), bytes([3, 4, 0, 5, 0, 220]))
check("FC16 write 1..3 (3 does not exist)", q(s, 1, bytes([0x10, 0, 1, 0, 3, 6, 0, 1, 0, 200, 0, 0])), bytes([0x90, 2]))
check("  values unchanged", q(s, 1, bytes([3, 0, 1, 0, 2])), bytes([3, 4, 0, 5, 0, 220]))
check("FC03 address 5 (missing)", q(s, 1, bytes([3, 0, 5, 0, 1])), bytes([0x83, 2]))
check("FC03 quantity 0", q(s, 1, bytes([3, 0, 1, 0, 0])), bytes([0x83, 3]))
check("FC01 (unsupported)", q(s, 1, bytes([1, 0, 0, 0, 1])), bytes([0x81, 1]))
check("unit 7 (foreign) — no response", q(s, 7, bytes([3, 0, 1, 0, 1]), 0.8), None)
check("unit 0", q(s, 0, bytes([3, 0, 1, 0, 1])), bytes([3, 2, 0, 5]))
check("unit 255", q(s, 255, bytes([3, 0, 2, 0, 1])), bytes([3, 2, 0, 220]))
# two frames in one packet
s.sendall(frame(1, bytes([3, 0, 1, 0, 1])) + frame(1, bytes([3, 0, 2, 0, 1])))
check("joined frames: 1", recv(s), bytes([3, 2, 0, 5])); check("joined frames: 2", recv(s), bytes([3, 2, 0, 220]))
# frame split into two packets
f = frame(1, bytes([3, 0, 10, 0, 1])); s.sendall(f[:5]); time.sleep(0.3); s.sendall(f[5:])
check("split frame", recv(s), bytes([4 - 1, 2]) + struct.pack(">h", -55))
# second client while the first is connected
s2 = socket.create_connection((HOST, PORT)); s2.sendall(frame(1, bytes([3, 0, 1, 0, 1])))
r2 = recv(s2, 1.0)
check("second client during the first — not served", r2, None)
s.close(); time.sleep(0.5)
r2 = recv(s2, 2.0)
print(f"[info] second client after the first disconnected: {r2.hex() if r2 else None} (pending request in TCP queue)")
check("second client served after release", q(s2, 1, bytes([3, 0, 2, 0, 1]), 2.0), bytes([3, 2, 0, 220]))
# 10 s idle -> disconnect
s2.settimeout(15); t0 = time.time()
try:
    d = s2.recv(10)
except Exception as e:
    d = repr(e)
print(f"[info] after {time.time()-t0:.1f} s idle: {d!r} (b'' = server closed the connection)")
check("disconnect after ~10 s idle", d == b"" and 9 <= time.time() - t0 <= 13, True)
# garbage (bad header) does not hang the server
s3 = socket.create_connection((HOST, PORT)); s3.sendall(b"\x00\x01\x12\x34\x00\x06\x01\x03\x00\x01\x00\x01")
time.sleep(0.3)
check("next request works after garbage", q(s3, 1, bytes([3, 0, 1, 0, 1])), bytes([3, 2, 0, 5]))
s3.close()
# allowed IP list: connect from the LAN address given as argument (not 127.0.0.1)
s4 = socket.create_connection((sys.argv[1], PORT)) if len(sys.argv) > 1 else None
if s4:
    try:
        s4.sendall(frame(1, bytes([3, 0, 1, 0, 1])))
        r = recv(s4, 2.0)
    except ConnectionResetError:
        r = None   # server rejected the connection (expected)
    check("address outside allowed_ips — not served", r, None)
print("RESULT:", "all OK" if ok else "FAILURES")
