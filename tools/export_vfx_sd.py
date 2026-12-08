#!/usr/bin/env python3
"""Pack Fase 11 battle VFX sprites as a single deterministic VFX1 4bpp binary."""

from pathlib import Path
import struct
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SRC_DIR = ROOT / "docs/arte/fase11/vfx"
DEFAULT_OUT_PATH = ROOT / "tools/sdcard/mons/vfx.bin"

VFX_MAGIC = b"VFX1"
VFX_COUNT = 60
VFX_W = 32
VFX_H = 32
VFX_FRAMES = 4
VFX_BPP = 4
VFX_HEAD_SIZE = 16
VFX_PAL_COLORS = 16
VFX_PAL_BYTES = VFX_PAL_COLORS * 2
VFX_FRAME_BYTES = (VFX_W * VFX_H) // 2
VFX_REC_SIZE = VFX_PAL_BYTES + VFX_FRAMES * VFX_FRAME_BYTES
VFX_FILE_SIZE = VFX_HEAD_SIZE + VFX_COUNT * VFX_REC_SIZE


def _rgb565(rgb: tuple[int, int, int]) -> int:
    r, g, b = rgb
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def _read_vfx_frame(path: Path) -> list[tuple[int, int, int, int]]:
    if not path.is_file():
        raise ValueError(f"Arquivo faltando: {path}")
    with Image.open(path) as img:
        rgba = img.convert("RGBA")
        if rgba.size != (VFX_W, VFX_H):
            raise ValueError(f"{path}: dimensao {rgba.size}, esperada {(VFX_W, VFX_H)}")
        pixels = list(rgba.get_flattened_data() if hasattr(rgba, "get_flattened_data") else rgba.getdata())
    for _, _, _, a in pixels:
        if 0 < a < 255:
            raise ValueError(f"{path}: alfa nao binario ({a})")
    return pixels


def _pack_frame(pixels: list[tuple[int, int, int, int]], lookup: dict[tuple[int, int, int], int]) -> bytes:
    indices = [0 if a == 0 else lookup[(r, g, b)] for r, g, b, a in pixels]
    packed = bytearray(VFX_FRAME_BYTES)
    for k in range(VFX_FRAME_BYTES):
        packed[k] = (indices[2 * k] << 4) | indices[2 * k + 1]
    return bytes(packed)


def validate_vfx_blob(blob: bytes) -> None:
    """Validate VFX1 binary header, size, zero padding, and record palette[0]."""
    if len(blob) != VFX_FILE_SIZE:
        raise ValueError(f"Tamanho invalido: {len(blob)} bytes (esperado {VFX_FILE_SIZE})")
    if blob[:4] != VFX_MAGIC:
        raise ValueError(f"Magic invalido: {blob[:4]!r}")
    if struct.unpack_from("<HBBBB", blob, 4) != (VFX_COUNT, VFX_W, VFX_H, VFX_FRAMES, VFX_BPP):
        raise ValueError("Header VFX1 invalido")
    if blob[10:16] != b"\x00" * 6:
        raise ValueError("Padding do header VFX1 nao zerado")
    for vfx_id in range(VFX_COUNT):
        offset = VFX_HEAD_SIZE + vfx_id * VFX_REC_SIZE
        (pal0,) = struct.unpack_from("<H", blob, offset)
        if pal0 != 0:
            raise ValueError(f"Efeito {vfx_id:02d}: paleta[0] != 0 ({pal0:#06x})")


def pack_vfx_dir(src_dir: Path, out_path: Path | None = None) -> bytes:
    """Pack 60x4 VFX PNG frames from src_dir into a deterministic VFX1 binary blob."""
    src = Path(src_dir)
    header = VFX_MAGIC + struct.pack("<HBBBB", VFX_COUNT, VFX_W, VFX_H, VFX_FRAMES, VFX_BPP) + (b"\x00" * 6)
    out = bytearray(header)

    for vfx_id in range(VFX_COUNT):
        frames_pixels = [
            _read_vfx_frame(src / f"vfx_{vfx_id:02d}_f{frame_idx}.png")
            for frame_idx in range(VFX_FRAMES)
        ]
        opaque_colors = {
            (r, g, b)
            for pixels in frames_pixels
            for r, g, b, a in pixels
            if a == 255
        }
        if len(opaque_colors) > VFX_PAL_COLORS - 1:
            raise ValueError(
                f"vfx_{vfx_id:02d}: {len(opaque_colors)} cores opacas nos 4 quadros (maximo {VFX_PAL_COLORS - 1})"
            )

        sorted_colors = sorted(opaque_colors, key=lambda rgb: (_rgb565(rgb), rgb))
        lookup = {rgb: idx for idx, rgb in enumerate(sorted_colors, start=1)}

        palette = bytearray(VFX_PAL_BYTES)
        for idx, rgb in enumerate(sorted_colors, start=1):
            struct.pack_into("<H", palette, idx * 2, _rgb565(rgb))
        out.extend(palette)

        for pixels in frames_pixels:
            out.extend(_pack_frame(pixels, lookup))

    blob = bytes(out)
    validate_vfx_blob(blob)
    if out_path is not None:
        dest = Path(out_path)
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(blob)
    return blob


def main() -> None:
    blob = pack_vfx_dir(DEFAULT_SRC_DIR, DEFAULT_OUT_PATH)
    print(f"tools/sdcard/mons/vfx.bin: {len(blob)} bytes ({VFX_COUNT} efeitos, VFX1 OK)")


if __name__ == "__main__":
    main()
