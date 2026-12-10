#!/usr/bin/env python3
"""Encode assets/background.jpg into assets/pic0.dds for the PS5 home screen.

The home screen only reads a BC7 DDS with a DX10 header for the background
behind the focused tile. It ignores a PNG with the same name, which is why
sce_sys/pic0.png showed nothing. This writes 1920x1080 BC7 mode 6 blocks,
the configuration the console accepts (1920x1080 or 3840x2160).

Uses numpy and Pillow. Run with `make pic0` when assets/background.jpg
changes; the generated file is committed so the ELF build needs neither.
"""
import os
import struct
import sys

import numpy as np
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SOURCE = os.path.join(ROOT, "assets", "background.jpg")
TARGET = os.path.join(ROOT, "assets", "pic0.dds")

WIDTH, HEIGHT = 1920, 1080
BLOCK = 4
# Interpolation weights of a 4-bit BC7 index (64 = endpoint 1).
WEIGHTS4 = [0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64]
CHUNK = 8192


def load_pixels(path):
    """Source picture as (blocks, 16 texels, 4 channels) 8-bit RGBA."""
    img = Image.open(path).convert("RGBA")
    if img.size != (WIDTH, HEIGHT):
        img = img.resize((WIDTH, HEIGHT), Image.LANCZOS)
    data = np.asarray(img, dtype=np.int32)
    blocks = data.reshape(HEIGHT // BLOCK, BLOCK, WIDTH // BLOCK, BLOCK, 4)
    return blocks.transpose(0, 2, 1, 3, 4).reshape(-1, BLOCK * BLOCK, 4)


def choose_indices(px, ep0, ep1):
    """Best 4-bit index per texel. Texel 0 has a 3-bit fix-up index (0..7)."""
    weights = np.asarray(WEIGHTS4, dtype=np.int32)
    pred = (ep0[:, None, None, :] * (64 - weights)[None, None, :, None]
            + ep1[:, None, None, :] * weights[None, None, :, None] + 32) >> 6
    err = ((pred - px[:, :, None, :]) ** 2).sum(axis=3)
    err[:, 0, 8:] = 1 << 30
    return err.argmin(axis=2).astype(np.int32)


def block_error(px, ep0, ep1, idx):
    """Squared error of the decoded block against the source picture."""
    w = np.asarray(WEIGHTS4, dtype=np.int32)[idx]
    pred = (ep0[:, None, :] * (64 - w)[:, :, None]
            + ep1[:, None, :] * w[:, :, None] + 32) >> 6
    return ((pred - px) ** 2).sum(axis=(1, 2))


def refit(px, idx, ep0, ep1):
    """Least-squares endpoints for the chosen indices, clipped to 8 bits."""
    t = np.asarray(WEIGHTS4, dtype=np.float64)[idx] / 64.0
    omt = 1.0 - t
    s11 = (omt * omt).sum(axis=1)
    s12 = (omt * t).sum(axis=1)
    s22 = (t * t).sum(axis=1)
    det = s11 * s22 - s12 * s12
    out0 = ep0.astype(np.float64).copy()
    out1 = ep1.astype(np.float64).copy()
    good = np.abs(det) > 1e-6
    for c in range(4):
        p = px[:, :, c].astype(np.float64)
        r1 = (omt * p).sum(axis=1)
        r2 = (t * p).sum(axis=1)
        a = (r1 * s22 - r2 * s12) / np.where(good, det, 1.0)
        b = (s11 * r2 - s12 * r1) / np.where(good, det, 1.0)
        out0[:, c] = np.where(good, a, out0[:, c])
        out1[:, c] = np.where(good, b, out1[:, c])
    return (np.clip(np.rint(out0), 0, 255).astype(np.int32),
            np.clip(np.rint(out1), 0, 255).astype(np.int32))


def pack_block(ep0, ep1, idx):
    """One 128-bit BC7 mode 6 block, bits written least significant first.

    Field order: 7 mode bits, 7-bit R0 R1 G0 G1 B0 B1 A0 A1, one p-bit per
    endpoint, then the 16 indices (texel 0 keeps 3 bits).
    """
    value = 0
    pos = 7  # six zero bits then a one: mode 6
    value |= 1 << 6
    for c in range(3):  # R, G, B, then alpha
        for ep in (ep0, ep1):
            value |= (int(ep[c]) >> 1) << pos
            pos += 7
    for ep in (ep0, ep1):
        value |= (int(ep[3]) >> 1) << pos
        pos += 7
    for ep in (ep0, ep1):
        value |= (int(ep[3]) & 1) << pos
        pos += 1
    for texel in range(16):
        bits = 3 if texel == 0 else 4
        value |= int(idx[texel]) << pos
        pos += bits
    assert pos == 128, pos
    return value.to_bytes(16, "little")


def dds_header(width, height):
    """128-byte DDS header plus a 20-byte DX10 header for BC7_UNORM."""
    linear = (width // 4) * (height // 4) * 16
    flags = 0x1 | 0x2 | 0x4 | 0x1000 | 0x80000  # caps, height, width, pf, linearsize
    out = struct.pack("<4s7I", b"DDS ", 124, flags, height, width, linear, 0, 0)
    out += b"\x00" * 44  # dwReserved1[11]
    out += struct.pack("<2I4s5I", 32, 0x4, b"DX10", 0, 0, 0, 0, 0)
    out += struct.pack("<5I", 0x1000, 0, 0, 0, 0)  # dwCaps .. dwReserved2
    out += struct.pack("<5I", 98, 3, 0, 1, 0)  # BC7_UNORM, TEXTURE2D, array 1
    assert len(out) == 148, len(out)
    return out


def main():
    if not os.path.exists(SOURCE):
        sys.exit("Error: assets/background.jpg is missing.")
    px = load_pixels(SOURCE)
    count = px.shape[0]
    blocks = bytearray()
    errors = []
    for start in range(0, count, CHUNK):
        chunk = px[start:start + CHUNK]
        ep0 = chunk.min(axis=1)
        ep1 = chunk.max(axis=1)
        # Fit the two endpoints, then keep the best of a few passes: the first
        # pass starts from the block's extents, the next ones from least squares.
        best = None
        for _ in range(3):
            idx = choose_indices(chunk, ep0, ep1)
            err = block_error(chunk, ep0, ep1, idx)
            if best is None:
                best = {"err": err, "ep0": ep0, "ep1": ep1, "idx": idx}
            else:
                better = err < best["err"]
                for key, value in (("err", err), ("ep0", ep0), ("ep1", ep1), ("idx", idx)):
                    merged = best[key].copy()
                    merged[better] = value[better]
                    best[key] = merged
            ep0, ep1 = refit(chunk, idx, ep0, ep1)
        ep0, ep1, idx = best["ep0"], best["ep1"], best["idx"]
        for i in range(chunk.shape[0]):
            blocks += pack_block(ep0[i], ep1[i], idx[i])
        errors.append(float(block_error(chunk, ep0, ep1, idx).sum()))
        done = min(start + CHUNK, count)
        print(f"\r  {done * 100 // count}% ({done}/{count} blocks)", end="", flush=True)
    print()

    with open(TARGET, "wb") as f:
        f.write(dds_header(WIDTH, HEIGHT))
        f.write(bytes(blocks))
    mse = sum(errors) / (count * 16 * 4)
    print(f"Wrote {os.path.relpath(TARGET, ROOT)} ({os.path.getsize(TARGET)} bytes, "
          f"{WIDTH}x{HEIGHT} BC7, {10 * np.log10(255.0 ** 2 / max(mse, 1e-9)):.2f} dB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
