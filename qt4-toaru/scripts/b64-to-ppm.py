#!/usr/bin/env python3
"""b64-to-ppm.py LOG OUT.ppm - extract the picture of cmfb-mem's "b64" command from a
serial log (the only channel out of a headless ToaruOS VM).

The data starts with "b64 W H" and ends with "b64 end"; four base64 characters per
pixel (three RGB bytes), 76 characters per line.  ANSI escapes and shell echo around
the payload are ignored by keeping only base64 characters, so the log may contain the
usual prompt repaints."""
import sys

ALPHABET = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: b64-to-ppm.py LOG OUT.ppm")
    raw = open(sys.argv[1], "rb").read()
    start = raw.find(b"b64 ")
    if start < 0:
        sys.exit("no 'b64 W H' marker in the log")
    end = raw.find(b"b64 end", start)
    if end < 0:
        sys.exit("no 'b64 end' marker (truncated log?)")
    header = raw[start:end].split(b"\n", 1)[0].split()
    width, height = int(header[1]), int(header[2])
    payload = bytes(c for c in raw[start:end] if c in ALPHABET)
    wanted = 4 * width * height
    if len(payload) < wanted:
        sys.exit("short payload: %d of %d characters" % (len(payload), wanted))
    payload = payload[-wanted:] if len(payload) > wanted else payload
    values = {c: i for i, c in enumerate(ALPHABET)}
    rgb = bytearray()
    for i in range(0, wanted, 4):
        q = payload[i:i + 4]
        n = (values[q[0]] << 18) | (values[q[1]] << 12) | (values[q[2]] << 6) | values[q[3]]
        rgb += bytes(((n >> 16) & 255, (n >> 8) & 255, n & 255))
    with open(sys.argv[2], "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (width, height))
        f.write(rgb)
    print("%s: %dx%d PPM" % (sys.argv[2], width, height))


if __name__ == "__main__":
    main()
