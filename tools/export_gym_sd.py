#!/usr/bin/env python3
"""Pack Fase 10 gym leaders as deterministic, 4bpp SD assets."""
from pathlib import Path
import struct
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "docs/arte/fase10/ginasios"
OUT = ROOT / "tools/sdcard/mons"
TYPES = (
    "normal", "fogo", "agua", "planta", "eletrico", "gelo", "lutador", "veneno",
    "terra", "voador", "psiquico", "inseto", "pedra", "fantasma", "dragao", "sombrio",
    "aco", "fada",
)
POSES = ("idle", "ataque", "dano", "busto")


def read_image(path: Path, size: tuple[int, int], crop_leader: bool = False):
    image = Image.open(path).convert("RGBA")
    expected = (48, 48) if crop_leader else size
    if image.size != expected:
        raise ValueError(f"{path}: dimensao {image.size}, esperada {expected}")
    if crop_leader:
        # The supplied leader PNGs are 48x48; the binary contract stores the
        # central 48x46 area, dropping the transparent top/bottom border rows.
        image = image.crop((0, 1, 48, 47))
    colors = {(0, 0, 0, 0) if px[3] == 0 else px for px in image.getdata()}
    if len(colors) > 16:
        raise ValueError(f"{path}: {len(colors)} cores (maximo 16)")
    return image


def color565(rgba):
    r, g, b, a = rgba
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) if a else 0


def encode(image, colors):
    palette = bytearray().join(struct.pack("<H", color565(c)) for c in colors)
    palette += bytes(32 - len(palette))
    lookup = {c: i for i, c in enumerate(colors)}
    def nearest(px):
        if px[3] == 0:
            return 0
        # Palette colors are selected by the idle sprite; map other poses to
        # the nearest existing RGB565 value so the record remains 4bpp.
        channels = lambda c: ((c[0] >> 3), (c[1] >> 2), (c[2] >> 3))
        target = channels(px)
        return min(range(1, len(colors)), key=lambda i: sum((a - b) ** 2 for a, b in zip(target, channels(colors[i]))))
    indices = [lookup[px] if px in lookup else nearest(px) for px in image.getdata()]
    packed = bytearray()
    for i in range(0, len(indices), 2):
        packed.append((indices[i] << 4) | indices[i + 1])
    return palette, bytes(packed)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    expected_size = 4 + 32 + 4 * 1104 + 128
    for type_id, name in enumerate(TYPES):
        palette = None
        frames = []
        for pose in POSES:
            image = read_image(ART / f"lider_{name}_{pose}.png", (48, 46), True)
            if palette is None:
                idle = read_image(ART / f"lider_{name}_idle.png", (48, 46), True)
                colors = [(0, 0, 0, 0)] + sorted({px for px in idle.getdata() if px[3]}, key=color565)
                palette, _ = encode(idle, colors)
                if len(colors) > 16:
                    raise ValueError(f"lider_{name}_idle.png: paleta acima de 16 cores")
                palette_colors = colors
            _, data = encode(image, palette_colors)
            if len(data) != 1104:
                raise AssertionError("tamanho incorreto da pose")
            frames.append(data)
        badge_img = read_image(ART / f"emblema_{name}.png", (16, 16))
        _, badge = encode(badge_img, palette_colors)
        blob = b"GYM1" + palette + b"".join(frames) + badge
        if len(blob) != expected_size:
            raise AssertionError(f"gym{type_id:02}.bin: {len(blob)} bytes")
        (OUT / f"gym{type_id:02}.bin").write_bytes(blob)
        print(f"gym{type_id:02}.bin ({name}): {len(blob)} bytes")


if __name__ == "__main__":
    main()
