#!/usr/bin/env python3
"""Offline keygen. Never commit privkey.pem."""
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature
import base64, json, sys, time

PRIV = "privkey.pem"
PUB  = "pubkey.txt"

def init():
    k = ec.generate_private_key(ec.SECP256R1())
    open(PRIV, "wb").write(k.private_bytes(
        serialization.Encoding.PEM,
        serialization.PrivateFormat.PKCS8,
        serialization.NoEncryption()))
    n = k.public_key().public_numbers()
    raw = n.x.to_bytes(32, 'big') + n.y.to_bytes(32, 'big')
    open(PUB, "wb").write(raw)
    print("PUBKEY_HEX=" + raw.hex())

def make(hwid, days):
    k = serialization.load_pem_private_key(open(PRIV, "rb").read(), password=None)
    exp = int(time.time()) + int(days) * 86400
    body = json.dumps({"h": hwid, "e": str(exp)}, separators=(",", ":"))
    b64p = base64.urlsafe_b64encode(body.encode()).decode().rstrip("=")
    der = k.sign(b64p.encode(), ec.ECDSA(hashes.SHA256()))
    r, s = decode_dss_signature(der)
    sig = r.to_bytes(32, "big") + s.to_bytes(32, "big")
    b64s = base64.urlsafe_b64encode(sig).decode().rstrip("=")
    print("LICENSE_KEY=" + b64p + "." + b64s)

if __name__ == "__main__":
    c = sys.argv[1] if len(sys.argv) > 1 else "help"
    if   c == "init": init()
    elif c == "make": make(sys.argv[2], sys.argv[3])
    else: print("usage: keygen.py init | make <hwid> <days>")
