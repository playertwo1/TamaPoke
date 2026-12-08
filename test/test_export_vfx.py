#!/usr/bin/env python3
"""TDD tests for tools/export_vfx_sd.py (VFX1 binary packer)."""

from pathlib import Path
import struct
import sys
import tempfile
import unittest

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.export_vfx_sd import pack_vfx_dir, validate_vfx_blob


VFX_COUNT = 60
VFX_W = 32
VFX_H = 32
VFX_FRAMES = 4
VFX_BPP = 4
VFX_HEAD_SIZE = 16
VFX_PAL_BYTES = 32
VFX_FRAME_BYTES = 512
VFX_REC_SIZE = 2080
VFX_FILE_SIZE = 124816


def _rgb565(r: int, g: int, b: int) -> int:
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def _save_png(path: Path, size: tuple[int, int], pixels: list[tuple[int, int, int, int]]) -> None:
    img = Image.new("RGBA", size)
    img.putdata(pixels)
    img.save(path)


def _make_blank_32x32() -> list[tuple[int, int, int, int]]:
    return [(0, 0, 0, 0)] * (VFX_W * VFX_H)


def _populate_synthetic_vfx_dir(root: Path) -> None:
    for vfx_id in range(VFX_COUNT):
        c1 = ((vfx_id * 17) % 256, 40, 200, 255)
        c2 = (240, (vfx_id * 29) % 256, 32, 255)
        for frame_idx in range(VFX_FRAMES):
            pixels = _make_blank_32x32()
            # Pixel 0 stays transparent (index 0)
            # Pixel 1 uses c1, Pixel 2 uses c2, shifted by frame_idx
            pixels[1 + frame_idx * 2] = c1
            pixels[2 + frame_idx * 2] = c2
            _save_png(root / f"vfx_{vfx_id:02d}_f{frame_idx}.png", (VFX_W, VFX_H), pixels)


class TestExportVfxSd(unittest.TestCase):
    def test_pack_synthetic_60x4_header_roundtrip_and_determinism(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = Path(tmp) / "vfx"
            src_dir.mkdir()
            _populate_synthetic_vfx_dir(src_dir)

            # Customize id=0 with known colors and exact pixel pattern for nibble & RGB565 round-trip
            # Note: RGB565 values:
            # (248, 0, 0) -> (31 << 11) = 0xF800
            # (0, 252, 0) -> (63 << 5) = 0x07E0
            # (0, 0, 248) -> 31 = 0x001F
            red = (248, 0, 0, 255)
            green = (0, 252, 0, 255)
            blue = (0, 0, 248, 255)
            # Sorted by RGB565: blue (0x001F) -> idx 1, green (0x07E0) -> idx 2, red (0xF800) -> idx 3
            f0 = _make_blank_32x32()
            f0[0] = (0, 0, 0, 0)  # idx 0 (high nibble of byte 0)
            f0[1] = blue          # idx 1 (low nibble of byte 0) -> 0x01
            f0[2] = green         # idx 2 (high nibble of byte 1)
            f0[3] = red           # idx 3 (low nibble of byte 1) -> 0x23
            _save_png(src_dir / "vfx_00_f0.png", (VFX_W, VFX_H), f0)
            for frame_idx in range(1, VFX_FRAMES):
                _save_png(src_dir / f"vfx_00_f{frame_idx}.png", (VFX_W, VFX_H), _make_blank_32x32())

            out_bin = Path(tmp) / "vfx.bin"
            blob1 = pack_vfx_dir(src_dir, out_bin)
            blob2 = pack_vfx_dir(src_dir)

            self.assertEqual(blob1, blob2)
            self.assertTrue(out_bin.is_file())
            self.assertEqual(out_bin.read_bytes(), blob1)
            self.assertEqual(len(blob1), VFX_FILE_SIZE)
            validate_vfx_blob(blob1)

            # Header check
            self.assertEqual(blob1[0:4], b"VFX1")
            self.assertEqual(
                struct.unpack_from("<HBBBB", blob1, 4),
                (VFX_COUNT, VFX_W, VFX_H, VFX_FRAMES, VFX_BPP),
            )
            self.assertEqual(blob1[10:16], b"\x00" * 6)

            # Record 0 palette & nibble check
            rec0 = blob1[VFX_HEAD_SIZE : VFX_HEAD_SIZE + VFX_REC_SIZE]
            pal0 = struct.unpack_from("<16H", rec0, 0)
            self.assertEqual(pal0[0], 0x0000)
            self.assertEqual(pal0[1], _rgb565(0, 0, 248))
            self.assertEqual(pal0[2], _rgb565(0, 252, 0))
            self.assertEqual(pal0[3], _rgb565(248, 0, 0))
            for unused_idx in range(4, 16):
                self.assertEqual(pal0[unused_idx], 0x0000)

            frame0 = rec0[VFX_PAL_BYTES : VFX_PAL_BYTES + VFX_FRAME_BYTES]
            self.assertEqual(frame0[0], 0x01)
            self.assertEqual(frame0[1], 0x23)
            self.assertEqual(frame0[2:], b"\x00" * (VFX_FRAME_BYTES - 2))

    def test_rejects_wrong_dimensions(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = Path(tmp) / "vfx"
            src_dir.mkdir()
            _populate_synthetic_vfx_dir(src_dir)
            _save_png(src_dir / "vfx_05_f2.png", (16, 16), [(0, 0, 0, 0)] * (16 * 16))
            with self.assertRaises(ValueError):
                pack_vfx_dir(src_dir)

    def test_rejects_more_than_15_opaque_colors_across_frames(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = Path(tmp) / "vfx"
            src_dir.mkdir()
            _populate_synthetic_vfx_dir(src_dir)
            # Spread 16 distinct opaque colors across the 4 frames of effect 10
            for frame_idx in range(VFX_FRAMES):
                pixels = _make_blank_32x32()
                for c_idx in range(4):
                    val = (frame_idx * 4 + c_idx) * 16
                    pixels[c_idx] = (val, 255 - val, (val * 3) % 256, 255)
                _save_png(src_dir / f"vfx_10_f{frame_idx}.png", (VFX_W, VFX_H), pixels)

            with self.assertRaises(ValueError):
                pack_vfx_dir(src_dir)

    def test_rejects_missing_file(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = Path(tmp) / "vfx"
            src_dir.mkdir()
            _populate_synthetic_vfx_dir(src_dir)
            (src_dir / "vfx_59_f3.png").unlink()
            with self.assertRaises(ValueError):
                pack_vfx_dir(src_dir)

    def test_rejects_semi_transparent_alpha(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = Path(tmp) / "vfx"
            src_dir.mkdir()
            _populate_synthetic_vfx_dir(src_dir)
            pixels = _make_blank_32x32()
            pixels[10] = (100, 150, 200, 128)
            _save_png(src_dir / "vfx_00_f1.png", (VFX_W, VFX_H), pixels)
            with self.assertRaises(ValueError):
                pack_vfx_dir(src_dir)

    def test_validate_vfx_blob_rejections(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = Path(tmp) / "vfx"
            src_dir.mkdir()
            _populate_synthetic_vfx_dir(src_dir)
            valid = bytearray(pack_vfx_dir(src_dir))

        # Wrong size
        with self.assertRaises(ValueError):
            validate_vfx_blob(bytes(valid[:-1]))

        # Wrong magic
        bad_magic = bytearray(valid)
        bad_magic[0:4] = b"GYM1"
        with self.assertRaises(ValueError):
            validate_vfx_blob(bytes(bad_magic))

        # Invalid header fields
        bad_header = bytearray(valid)
        struct.pack_into("<HBBBB", bad_header, 4, 60, 32, 32, 4, 8)
        with self.assertRaises(ValueError):
            validate_vfx_blob(bytes(bad_header))

        # Non-zero header padding
        bad_pad = bytearray(valid)
        bad_pad[15] = 1
        with self.assertRaises(ValueError):
            validate_vfx_blob(bytes(bad_pad))

        # Non-zero palette[0] in a record
        bad_pal0 = bytearray(valid)
        struct.pack_into("<H", bad_pal0, VFX_HEAD_SIZE + 3 * VFX_REC_SIZE, 0xFFFF)
        with self.assertRaises(ValueError):
            validate_vfx_blob(bytes(bad_pal0))


if __name__ == "__main__":
    unittest.main()
