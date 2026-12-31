#!/usr/bin/env python3
"""Render the GuguWheel in-game wheel without starting the game.

Pillow-only renderer of the UI described by plugin/BrushWheel.cs. It uses the
same atlases embedded in the plugin: plugin/Wheel.png and WheelOptions.png.
No icons or shapes are downloaded, generated or hand drawn here.

Unity coordinates are logical pixels (wheel 460 px, centred on the canvas).
Unity uses a bottom-left origin for UVs and y; helpers below convert to
Pillow's top-left coordinates.

Examples:
    python tools/render_wheel_preview.py
    python tools/render_wheel_preview.py --out docs/images --size 960
    python tools/render_wheel_preview.py --raw .local/wheel-transparent
"""

from __future__ import annotations

import argparse
import math
import sys
from dataclasses import dataclass
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parent.parent

# Mirror of BrushWheel.cs. Keep this table in the same order as Names[].
NAMES = (
    "普通画笔", "锋笔", "铅笔", "勾线笔", "马克笔", "毛笔", "平头笔", "喷枪",
    "形状", "渐变上色", "选区渐变", "矩形选区", "套索选区", "橡皮",
    "填充", "取色", "液化", "修正液", "单线橡皮", "多线橡皮",
    "起始色", "终点色", "单层", "全层",
)
LIQUID, CORRECTION, SINGLE, MULTI = 16, 17, 18, 19

# The canvas is rendered at 640 logical px and downsampled. At 2x
# supersampling with the default 960 px output one logical pixel is 3 px.
LOGICAL = 640
SUPERSAMPLE = 2
DEFAULT_SIZE = 960

WHITE = (255, 255, 255, 255)
FONT_REGULAR = Path(r"C:\Windows\Fonts\msyh.ttc")
FONT_FALLBACKS = (
    Path(r"C:\Windows\Fonts\simhei.ttf"),
    Path(r"C:\Windows\Fonts\arial.ttf"),
)


def load_texture(name: str, expected: int) -> Image.Image:
    path = ROOT / "plugin" / name
    image = Image.open(path).convert("RGBA")
    if image.size != (expected, expected):
        raise ValueError(f"unexpected texture size for {path.name}: {image.size}")
    return image


ATLAS = load_texture("Wheel.png", 2048)
OPTIONS = load_texture("WheelOptions.png", 1024)


def uv_rect(x: float, y: float, w: float, h: float) -> tuple[int, int, int, int]:
    """Unity RawImage.uvRect on a 2048 atlas -> Pillow crop (top-left origin)."""
    width = height = 2048
    left = round(x * width)
    right = round((x + w) * width)
    top = round((1 - y - h) * height)
    bottom = round((1 - y) * height)
    return left, top, right, bottom


def uv_options(x: float, y: float, w: float, h: float) -> tuple[int, int, int, int]:
    """Unity RawImage.uvRect on the 1024 WheelOptions texture."""
    width = height = 1024
    left = round(x * width)
    right = round((x + w) * width)
    top = round((1 - y - h) * height)
    bottom = round((1 - y) * height)
    return left, top, right, bottom


def art_crop(cell: int) -> tuple[int, int, int, int]:
    # Art(): uvRect = (cell % 4 * .25, .75 - cell // 4 * .25, .25, .25).
    return uv_rect((cell % 4) * 0.25, 0.75 - (cell // 4) * 0.25, 0.25, 0.25)


def position(index: int, radius: float) -> tuple[float, float]:
    """BrushWheel.Position(): result in disk-local logical pixels, y up."""
    if index < 8:
        degrees = 45 * index + 22.5
    elif index <= LIQUID:
        degrees = (index - 8) * 40 + 20
    else:
        degrees = 220 + (index - SINGLE) * 17
    angle = math.radians(degrees)
    return math.sin(angle) * radius, math.cos(angle) * radius


def icon_source(index: int) -> tuple[Image.Image, tuple[int, int, int, int]]:
    # BrushWheel.Create(), lines 156-168.
    if index < LIQUID:
        x = (index % 8) / 8
        y = 0.125 - (index // 8) * 0.125
        return ATLAS, uv_rect(x, y, 0.125, 0.125)
    if index < 20:
        x = 0.75 + (index % 2) * 0.125
        y = 0.875 - ((index - LIQUID) // 2) * 0.125
        return ATLAS, uv_rect(x, y, 0.125, 0.125)
    return OPTIONS, uv_options((index - 20) * 0.25, 0.25, 0.25, 0.25)


def tint(image: Image.Image, rgba: tuple[int, int, int, int]) -> Image.Image:
    """Multiply straight-alpha RGBA by a Unity vertex colour."""
    if rgba == WHITE:
        return image
    r, g, b, a = image.split()
    tr, tg, tb, ta = rgba
    r = r.point(lambda v: (v * tr + 127) // 255)
    g = g.point(lambda v: (v * tg + 127) // 255)
    b = b.point(lambda v: (v * tb + 127) // 255)
    a = a.point(lambda v: (v * ta + 127) // 255)
    return Image.merge("RGBA", (r, g, b, a))


@dataclass(frozen=True)
class State:
    """A state reachable in Display(id) and the fields it reads.

    board is "Normal" (ordinary drawing board) or "Sketchbook" (佳作簿).
    current is WheelBridge.Read(); active_eraser is derived by Open().
    """

    name: str
    caption: str
    id: int
    branch: int = -1
    current: int = 0
    active_eraser: int = SINGLE
    ready: bool = True
    mode: str = "Normal"
    board: str = "Normal"
    can_liquify: bool = True


class Renderer:
    def __init__(self, final_size: int = DEFAULT_SIZE):
        if final_size < 320 or final_size > 2048:
            raise ValueError("--size should be between 320 and 2048")
        self.final_size = final_size
        self.k = final_size * SUPERSAMPLE / LOGICAL
        self.internal = round(LOGICAL * self.k)
        self.fonts: dict[int, ImageFont.FreeTypeFont] = {}

    def font(self, logical_px: int) -> ImageFont.FreeTypeFont:
        if logical_px not in self.fonts:
            path = next((p for p in (FONT_REGULAR, *FONT_FALLBACKS) if p.exists()), None)
            if path is None:
                raise FileNotFoundError("Microsoft YaHei, SimHei or Arial is required for labels")
            self.fonts[logical_px] = ImageFont.truetype(str(path), round(logical_px * self.k))
        return self.fonts[logical_px]

    def sprite(
        self,
        canvas: Image.Image,
        source: Image.Image,
        crop: tuple[int, int, int, int],
        size: float,
        xy: tuple[float, float] = (0.0, 0.0),
        *,
        colour: tuple[int, int, int, int] = WHITE,
        rotation: float = 0.0,
        scale: float = 1.0,
    ) -> None:
        """Draw one RawImage centred at disk-local xy (logical, y up)."""
        pixels = max(1, round(size * scale * self.k))
        piece = source.crop(crop).resize((pixels, pixels), Image.Resampling.LANCZOS)
        piece = tint(piece, colour)
        if rotation:
            # Quaternion.Euler(0,0,z) is counter-clockwise; Pillow positive
            # angles are also counter-clockwise.
            piece = piece.rotate(rotation, resample=Image.Resampling.BICUBIC, expand=False)
        centre_x = self.internal / 2 + xy[0] * self.k
        centre_y = self.internal / 2 - xy[1] * self.k
        left = round(centre_x - pixels / 2)
        top = round(centre_y - pixels / 2)
        if left < 0 or top < 0 or left + pixels > self.internal or top + pixels > self.internal:
            raise ValueError("sprite leaves the render canvas")
        canvas.alpha_composite(piece, (left, top))

    def art(self, canvas, cell: int, size: float, **kwargs) -> None:
        self.sprite(canvas, ATLAS, art_crop(cell), size, **kwargs)

    def text(self, canvas, value: str, font_px: int, colour: tuple[int, int, int, int], xy) -> None:
        if not value:
            return
        draw = ImageDraw.Draw(canvas)
        pixel_xy = (
            self.internal / 2 + xy[0] * self.k,
            self.internal / 2 - xy[1] * self.k,
        )
        draw.text(pixel_xy, value, font=self.font(font_px), fill=colour, anchor="mm")

    def allowed(self, ident: int, state: State) -> bool:
        """BrushWheel.Allowed(), evaluated for the given board state."""
        mode = state.mode
        if ident == CORRECTION:
            return mode not in ("Invisible", "Weight")
        if ident == MULTI:
            return mode not in ("Invisible", "PixelArt")
        if ident in (SINGLE, 13, 14):
            return mode != "Invisible"
        if ident == LIQUID:
            return state.ready and state.can_liquify
        if ident == 8:
            return mode != "PixelArt"
        return ident == 15 or (
            state.ready
            and (ident != 7 or state.board == "Sketchbook")
            and (ident < 9 or mode == "Normal")
        )

    def render(self, state: State) -> Image.Image:
        canvas = Image.new("RGBA", (self.internal, self.internal), (0, 0, 0, 0))
        ident, branch = state.id, state.branch
        allowed = lambda i: self.allowed(i, state)

        expanded = branch >= 9
        pair = expanded and branch < 13
        first = 20 if branch < 11 else 22
        mid = (branch - 8) * 40 + 20
        brushes = 0 <= ident < 8
        tools = ident >= 8 or expanded

        # Disc children, in Unity sibling order (BrushWheel.Create/Display).
        self.art(canvas, 4, 460)  # Shadow
        self.art(canvas, 0, 460)  # Brush ring
        # Tool ring: bright cell 1 when tools are active, otherwise dim cell 9.
        self.sprite(canvas, ATLAS, art_crop(1 if tools else 9), 460,
                    colour=(255, 255, 255, 250 if tools else 145))
        self.art(canvas, 2, 460)  # Hub
        self.art(canvas, 8, 460)  # Inner dividers

        mark = state.active_eraser if branch == 13 and state.current == 13 else state.current
        if 0 <= mark < len(NAMES):
            radius = 128 if mark < 8 else 202 if mark < 17 else 275
            alpha = 95 if state.current >= 8 and brushes else 255
            self.art(canvas, 2, 43, xy=position(mark, radius), colour=(39, 156, 128, alpha))

        if 0 <= ident <= LIQUID and allowed(ident):
            ux, uy = (0.5, 0.5) if brushes else (0.75, 0.5)
            self.sprite(canvas, ATLAS, uv_rect(ux, uy, 0.25, 0.25), 460,
                        rotation=-45 * ident if brushes else -40 * (ident - 8))

        if tools:
            self.art(canvas, 5, 460)  # Outer dividers

        if expanded:
            if pair:
                self.sprite(canvas, OPTIONS, uv_options(0, 0.5, 0.5, 0.5), 608, rotation=-mid)
            else:
                self.sprite(canvas, ATLAS, art_crop(10), 608)

        if ident >= CORRECTION and allowed(ident):
            if pair:
                self.sprite(canvas, OPTIONS, uv_options(0.5, 0.5, 0.5, 0.5), 608,
                            rotation=-mid - (ident - first) * 20 + 10)
            else:
                self.sprite(canvas, ATLAS, art_crop(11), 608, rotation=-17 * (ident - SINGLE))

        for i in range(len(NAMES)):
            enabled = i < CORRECTION or (branch == 13 and i < 20) or (pair and first <= i < first + 2)
            if not enabled:
                continue
            radius = 99 if i < 8 else 178 if i < CORRECTION else 251
            size = 42 if i < 8 else 32 if i >= 20 else 39
            xy = position(i, radius)
            label_xy = None
            if i >= 20:
                angle = math.radians(mid + (i - first) * 20 - 10)
                px, py = math.sin(angle) * 251, math.cos(angle) * 251
                xy = (px, py + 9)          # + Vector2.up * 9
                label_xy = (px, py - 13)   # - Vector2.up * 13
            dim = i >= 8 and not tools
            alpha = (0.40 if dim else 1.0) if allowed(i) else (0.14 if dim else 0.22)
            source, crop = icon_source(i)
            self.sprite(canvas, source, crop, size, xy,
                        colour=(255, 255, 255, round(alpha * 255)),
                        scale=1.095 if i == ident and allowed(i) else 1.0)
            if label_xy is not None:
                self.text(canvas, NAMES[i], 13, (39, 68, 71, 255), label_xy)

        if ident < 0:
            title = "" if state.ready else "笔刷"
        else:
            title = NAMES[ident]
        title_px = 14 if len(title) > 3 else 16
        warn = ident >= 0 and not allowed(ident)
        show_hint = warn or (ident < 0 and not state.ready)
        self.text(canvas, title, title_px, (45, 61, 68, 255), (0, 8 if show_hint else 0))
        if show_hint:
            hint = "未就绪" if not state.ready else "仅佳作簿" if ident == 7 else "不可用"
            self.text(canvas, hint, 11, (37, 114, 102, 255), (0, -12))
        return canvas

    def backdrop(self) -> Image.Image:
        """Opaque documentation backdrop; not part of the plugin."""
        size = self.internal
        yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
        # Soft radial teal so the white wheel and its shadow both read well.
        radius = np.sqrt((xx - size / 2) ** 2 + (yy - size * 0.46) ** 2) / (size * 0.72)
        t = np.clip(radius, 0, 1) ** 1.5
        inner = np.array([46, 83, 94], dtype=np.float32)
        outer = np.array([18, 38, 52], dtype=np.float32)
        rgb = inner + (outer - inner) * t[..., None]
        # A tiny deterministic dither removes visible banding in the gradient.
        rng = np.random.default_rng(120)
        rgb = np.clip(np.rint(rgb + rng.uniform(-0.5, 0.5, rgb.shape)), 0, 255).astype(np.uint8)
        alpha = np.full((size, size, 1), 255, dtype=np.uint8)
        return Image.fromarray(np.concatenate([rgb, alpha], axis=2), "RGBA")

    def finished(self, state: State, *, opaque: bool) -> Image.Image:
        layer = self.render(state)
        image = self.backdrop() if opaque else Image.new("RGBA", layer.size, (0, 0, 0, 0))
        image.alpha_composite(layer)
        image = image.resize((self.final_size, self.final_size), Image.Resampling.LANCZOS)
        return image.convert("RGB") if opaque else image


STATES = (
    # Default open state on an ordinary board with brush 0 active and ready.
    State("wheel", "待机：当前为普通画笔；工具环收起时降低亮度", id=-1, current=0),
    # Hovering the eraser expands its choices; pointer on 单线橡皮.
    State("wheel-eraser", "橡皮展开：当前为单线橡皮，指针位于单线橡皮选项",
          id=SINGLE, branch=13, current=13, active_eraser=SINGLE),
    # Hovering 选区渐变 expands its choices; pointer on 起始色.
    State("wheel-selection", "选区渐变展开：指针位于起始色选项",
          id=20, branch=10, current=0),
)


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=ROOT / "docs" / "images",
                        help="directory for the opaque README PNGs (default: docs/images)")
    parser.add_argument("--raw", type=Path, help="also write transparent RGBA renders here")
    parser.add_argument("--size", type=int, default=DEFAULT_SIZE, help="output edge in pixels")
    parser.add_argument("--only", choices=[s.name for s in STATES], help="render one state")
    args = parser.parse_args()

    renderer = Renderer(args.size)
    args.out.mkdir(parents=True, exist_ok=True)
    if args.raw:
        args.raw.mkdir(parents=True, exist_ok=True)
    for state in STATES:
        if args.only and state.name != args.only:
            continue
        opaque = renderer.finished(state, opaque=True)
        path = args.out / f"{state.name}.png"
        opaque.save(path, optimize=True)
        shown = path.relative_to(ROOT) if path.is_relative_to(ROOT) else path
        print(f"{shown}  {opaque.width}x{opaque.height}  {state.caption}")
        if args.raw:
            raw = renderer.finished(state, opaque=False)
            raw.save(args.raw / f"{state.name}.png", optimize=True)


if __name__ == "__main__":
    main()