import socket
import sys

host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
port = 49500

udp_bad = [b"", b"NO_ITTOP", b"ITTOP|1|HELLO|1206", b"ITTOP|1|HELLO|1206|Evil"]
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
    for p in udp_bad:
        s.sendto(p, (host, port))

tcp_bad = [
    b"",
    b"NO_ITTOP",
    b"ITTOP|1|MSG|1206|Evil",
    b"ITTOP|1|MSG|1206|Evil|no newline",
]
for p in tcp_bad:
    with socket.create_connection((host, port), timeout=2) as s:
        if p:
            s.sendall(p)
        s.shutdown(socket.SHUT_WR)
