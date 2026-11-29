"""Test of registers 30/31 (Modbus RTU address and baud rate) via modbus_tcp: rtu-true.yaml (v2.0, port 15030) and rtu-false.yaml (v1.0, port 15031).
Run: esphome compile rtu-true.yaml && ./.esphome/build/rtutesttrue/.pioenvs/rtutesttrue/program & ; python3 test_rtu.py 15030 true"""
import socket, struct, sys
port, active = int(sys.argv[1]), sys.argv[2] == "true"
tid = 0; ok = True
def q(s, pdu):
    global tid; tid += 1
    s.sendall(struct.pack(">HHHB", tid, 0, len(pdu) + 1, 1) + pdu)
    h = s.recv(7); l = struct.unpack(">HHHB", h)[2]; return s.recv(l - 1)
def check(n, got, exp):
    global ok
    r = got == exp; ok &= r
    print(f"[{'OK ' if r else 'FAIL'}] {n}: {got.hex()} (expected {exp.hex()})")
s = socket.create_connection(("127.0.0.1", port)); s.settimeout(2)
if active:
    check("read 30 (default address 1)", q(s, bytes([3, 0, 30, 0, 1])), bytes([3, 2, 0, 1]))
    check("write 30 = 5", q(s, bytes([6, 0, 30, 0, 5])), bytes([6, 0, 30, 0, 5]))
    check("read 30 after write", q(s, bytes([3, 0, 30, 0, 1])), bytes([3, 2, 0, 5]))
    check("write 30 = 0 (outside 1–247)", q(s, bytes([6, 0, 30, 0, 0])), bytes([0x86, 3]))
    check("write 30 = 248 (outside 1–247)", q(s, bytes([6, 0, 30, 0, 248])), bytes([0x86, 3]))
    check("write 31 = 2 (38400)", q(s, bytes([6, 0, 31, 0, 2])), bytes([6, 0, 31, 0, 2]))
    check("write 31 = 3 (bad code)", q(s, bytes([6, 0, 31, 0, 3])), bytes([0x86, 3]))
    check("read 30–31 together", q(s, bytes([3, 0, 30, 0, 2])), bytes([3, 4, 0, 5, 0, 2]))
else:
    check("v1.0: read 30 = no value (0xFFFF)", q(s, bytes([3, 0, 30, 0, 1])), bytes([3, 2, 0xFF, 0xFF]))
    check("v1.0: write 30 = 5 rejected", q(s, bytes([6, 0, 30, 0, 5])), bytes([0x86, 3]))
    check("v1.0: write 31 = 1 rejected", q(s, bytes([6, 0, 31, 0, 1])), bytes([0x86, 3]))
print("RESULT:", "all OK" if ok else "FAILURES")
