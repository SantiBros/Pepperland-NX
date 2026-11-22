#!/usr/bin/env python3
"""lock_nro.py: the release's tbrb.nro, locked with the game's own default.xex, and unlocked again.

    python3 tools/lock_nro.py lock   <tbrb.nro> <default.xex> <out.nro.locked>
    python3 tools/lock_nro.py unlock <in.nro.locked> <default.xex> <out.nro>
    python3 tools/lock_nro.py check  <default.xex>          (is it the supported one?)

The .nro holds code made from the game (its executable, recompiled for the Switch), so a release never
carries it as it is: it is compressed (raw deflate) and encrypted with AES-256-GCM under a key made from
the game's default.xex, so only someone with the game can make it again. The installer page
(installer/index.html) unlocks it the same way, in the player's browser.

The locked file: a 64 byte header, then the ciphertext with GCM's 16 byte tag at its end. The header (all
of it the authenticated data) is "PEPLAND1", the 12 byte nonce, 4 bytes of flags (little endian; bit 0:
raw deflate inside), the .nro's size (8 bytes, little endian), the SHA-1 of default.xex (20 bytes) and 12
zero bytes. The key is the SHA-256 of "Pepperland lock 1" and a zero byte, then the whole default.xex.
"""
import hashlib
import os
import struct
import sys
import zlib

MAGIC = b"PEPLAND1"
LABEL = b"Pepperland lock 1\0"
FLAG_DEFLATE = 1
# The Beatles: Rock Band (World) (En,Fr,De,Es,It), Xbox 360: its default.xex
SUPPORTED_SHA256 = "a47cbafbc7fc81e4e6cc9bd3ce317db5eaa9e57fe46aa5ebe09e153c37ca898b"


def check(xex: bytes):
    got = hashlib.sha256(xex).hexdigest()
    if got != SUPPORTED_SHA256:
        sys.exit("this default.xex is not the supported one (SHA-256 %s)" % got)


def key(xex: bytes) -> bytes:
    return hashlib.sha256(LABEL + xex).digest()


def lock_bytes(nro: bytes, xex: bytes) -> bytes:
    from cryptography.hazmat.primitives.ciphers.aead import AESGCM
    raw = zlib.compressobj(9, zlib.DEFLATED, -15)
    packed = raw.compress(nro) + raw.flush()
    nonce = os.urandom(12)
    header = (MAGIC + nonce + struct.pack("<IQ", FLAG_DEFLATE, len(nro)) + hashlib.sha1(xex).digest() +
              b"\0" * 12)
    assert len(header) == 64
    return header + AESGCM(key(xex)).encrypt(nonce, packed, header)


def unlock_bytes(locked: bytes, xex: bytes) -> bytes:
    from cryptography.hazmat.primitives.ciphers.aead import AESGCM
    header, sealed = locked[:64], locked[64:]
    if header[:8] != MAGIC:
        sys.exit("not a locked Pepperland .nro")
    if hashlib.sha1(xex).digest() != header[32:52]:
        sys.exit("this default.xex is not the one this .nro was locked with")
    flags, size = struct.unpack_from("<IQ", header, 20)
    data = AESGCM(key(xex)).decrypt(header[8:20], sealed, header)
    if flags & FLAG_DEFLATE:
        data = zlib.decompress(data, -15)
    if len(data) != size:
        sys.exit("the unlocked .nro has the wrong size")
    return data


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    if cmd == "check" and len(sys.argv) == 3:
        check(open(sys.argv[2], "rb").read())
        print("supported default.xex")
    elif cmd == "lock" and len(sys.argv) == 5:
        nro, xex = open(sys.argv[2], "rb").read(), open(sys.argv[3], "rb").read()
        check(xex)
        if nro[0x10:0x14] != b"NRO0" and nro[:4] != b"\x7fELF":
            sys.exit("%s is not an .nro or an .elf" % sys.argv[2])
        out = lock_bytes(nro, xex)
        open(sys.argv[4], "wb").write(out)
        print("%s: %d bytes locked into %s (%d bytes)" % (sys.argv[2], len(nro), sys.argv[4], len(out)))
    elif cmd == "unlock" and len(sys.argv) == 5:
        nro = unlock_bytes(open(sys.argv[2], "rb").read(), open(sys.argv[3], "rb").read())
        open(sys.argv[4], "wb").write(nro)
        print("%s unlocked into %s (%d bytes)" % (sys.argv[2], sys.argv[4], len(nro)))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
