#!/usr/bin/env python3
"""Renderiza as imagens do README do CRYPTBOUND (v0.4.0: Guardiao com fases, baus, diario, HUD novo).

Le o MAPA e os objetos direto do firmware (cryptbound.ino) e
espelha paleta/tiles/bonecos do desenho por codigo em 240x135,
ampliado 2x com nearest-neighbor. Nao e foto do aparelho: e o
mesmo desenho que o jogo faz na tela, reproduzido fora do
hardware. Se o mundo mudar no .ino, as imagens acompanham.
"""
import math
import re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
ASSETS.mkdir(exist_ok=True)
W, H, S, TILE = 240, 135, 2, 16

BLACK = (5, 6, 7); BONE = (226, 218, 196); BONE_D = (132, 128, 116)
BLOOD = (128, 18, 24); EYE = (230, 42, 36); FLAME = (105, 168, 176)
FLAME2 = (242, 166, 62); GHOST = (128, 146, 152); MUTED = (126, 126, 118)
GOLD = (198, 154, 66); CLOAK = (23, 28, 27)
GRASS = (24, 37, 29); GRASS2 = (21, 34, 27)
FLOOR = (31, 32, 35); FLOOR2 = (28, 29, 32); PATH = (54, 46, 39)
WALL = (49, 51, 55); WALL_D = (18, 19, 22)
WATER = (10, 25, 35); WATER2 = (24, 52, 62)
TREE = (17, 33, 26); TREE2 = (27, 47, 35); TRUNK = (46, 35, 28)
PANEL = (6, 7, 8)

# ---- mundo real, lido do firmware ----
INO = (ROOT / "cryptbound" / "cryptbound.ino").read_text()
WORLD = re.findall(r'^  "([#\.,\+AtBCP\^~=ofDE@]{64})",$', INO, re.M)
assert len(WORLD) == 40, f"mapa: {len(WORLD)} linhas"

def pairs(name):
    m = re.search(name + r"[^=]*=\s*\{(.*?)\};", INO, re.S)
    return [(int(a), int(b)) for a, b in re.findall(r"\{(\d+),\s*(\d+)\}", m.group(1))]

FLAMES = pairs(r"FLAMES\[TOTAL_FLAMES\]")
KEYS = pairs(r"KEY_TILE")
GHOSTS = pairs(r"GHOST_HOME")
NPCS = [(16, 22), (31, 10), (50, 18)]
SIGNS = [(5, 19), (23, 19), (47, 19)]
_m = re.search(r"CHESTS\[N_CHESTS\][^=]*=\s*\{(.*?)\};", INO, re.S)
CHESTS = [(int(a), int(b), r) for a, b, r in
          re.findall(r"\{(\d+),\s*(\d+),\s*RW_(\w+)", _m.group(1))]
_m = re.search(r"REGIONS\[N_REGIONS\][^=]*=\s*\{(.*?)\};", INO, re.S)
REGIONS = [(n, int(a), int(b), int(c), int(e)) for n, a, b, c, e, _ in
           re.findall(r'\{"([^"]+)",\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d)\}',
                      _m.group(1))]
assert len(FLAMES) == 14 and len(KEYS) == 2 and len(CHESTS) == 3
assert len(REGIONS) == 10 and len(GHOSTS) == 9

def region_at(tx, ty):
    for i, (_, x0, y0, x1, y1) in enumerate(REGIONS):
        if x0 <= tx <= x1 and y0 <= ty <= y1:
            return i
    return -1

def font(size):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()

def text(d, s, x, y, col=BONE, size=8, anchor="mm"):
    d.text((x, y), s, font=font(size), fill=col, anchor=anchor)

def save(img, name, scale=S):
    img.resize((img.width * scale, img.height * scale),
               Image.NEAREST).save(ASSETS / name)
    print("assets/" + name)

def tile_at(tx, ty):
    if 0 <= tx < 64 and 0 <= ty < 40:
        return WORLD[ty][tx]
    return "#"

def draw_tile(d, tx, ty, sx, sy, keys_open=(True, True)):
    c = tile_at(tx, ty)
    alt = (tx + ty) % 2 == 1
    h = (tx * 374761393 + ty * 668265263) & 0xFFFF
    base = (GRASS if alt else GRASS2) if c in ",At" else (FLOOR if alt else FLOOR2)
    if c == "+":
        base = PATH
    if c == "~":
        base = WATER if alt else (8, 20, 30)
    d.rectangle([sx, sy, sx + 15, sy + 15], fill=base)
    # textura: rejunte de pedra, manchas, musgo morto, terra revirada
    if c in ".CPB^o@":
        d.line([(sx, sy + 15), (sx + 15, sy + 15)], fill=(14, 15, 17))
        vx = sx + (7 if alt else 15)
        d.line([(vx, sy), (vx, sy + 15)], fill=(20, 21, 24))
        if h % 4 == 0:
            gx, gy = sx + 2 + (h >> 3) % 10, sy + 3 + (h >> 6) % 9
            d.rectangle([gx, gy, gx + 2, gy + 1], fill=(38, 39, 42))
        if h % 7 == 0:
            gx = sx + 2 + (h >> 5) % 9
            d.line([(gx, sy + 13), (gx + 3, sy + 13)], fill=(24, 38, 29))
    if c in ",At":
        if h % 3 == 0:
            gx, gy = sx + 4 + (h >> 3) % 8, sy + 5 + (h >> 6) % 8
            d.ellipse([gx - 3, gy - 1, gx + 3, gy + 1], fill=(34, 28, 22))
        if h % 9 == 0:
            gx = sx + 3 + (h >> 4) % 9
            d.line([(gx, sy + 11), (gx + 2, sy + 11)], fill=BONE_D)
    if c == ",":
        if h % 3 == 0:
            gx, gy = sx + 3 + h % 9, sy + 5 + (h >> 4) % 8
            d.line([(gx, gy), (gx, gy + 4)], fill=TREE2)
            d.line([(gx + 3, gy + 1), (gx + 3, gy + 4)], fill=TREE2)
            d.point((gx + 1, gy - 1), fill=(52, 58, 40))
        if h % 11 == 0:
            d.line([(sx + 2, sy + 13), (sx + 9, sy + 10)], fill=TRUNK)
    elif c == ".":
        if h % 5 == 0:
            d.line([(sx + 3, sy + 11), (sx + 8, sy + 7)], fill=WALL_D)
            d.line([(sx + 8, sy + 7), (sx + 11, sy + 9)], fill=WALL_D)
    elif c == "+":
        d.line([(sx, sy), (sx + 15, sy)], fill=(44, 38, 32))
        d.line([(sx, sy + 15), (sx + 15, sy + 15)], fill=(44, 38, 32))
        d.ellipse([sx + 3 + h % 8, sy + 3 + (h >> 3) % 8,
                   sx + 5 + h % 8, sy + 5 + (h >> 3) % 8], fill=(88, 78, 66))
        if h % 4 == 0:
            d.point((sx + 3 + (h >> 5) % 10, sy + 10), fill=(40, 34, 28))
    elif c == "=":
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=(72, 54, 38))
        d.line([(sx, sy + 3), (sx + 15, sy + 3)], fill=(45, 34, 26))
        d.line([(sx, sy + 11), (sx + 15, sy + 11)], fill=(45, 34, 26))
        vx = sx + (5 if alt else 11)
        d.line([(vx, sy), (vx, sy + 15)], fill=(52, 40, 30))
        d.point((sx + 2 + h % 11, sy + 7), fill=(30, 38, 28))
    elif c == "~":
        d.line([(sx + 2, sy + 5), (sx + 8, sy + 5)], fill=WATER2)
        d.line([(sx + 7, sy + 11), (sx + 13, sy + 11)], fill=WATER2)
        if h % 6 == 0:
            d.point((sx + 4 + (h >> 3) % 8, sy + 8), fill=(70, 96, 102))
    elif c in "#f":
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=WALL_D)
        d.rectangle([sx, sy, sx + 15, sy + 10], fill=WALL)
        d.line([(sx, sy + 5), (sx + 15, sy + 5)], fill=WALL_D)
        vx = sx + (4 if alt else 11)
        d.line([(vx, sy), (vx, sy + 5)], fill=WALL_D)
        vx = sx + (11 if alt else 4)
        d.line([(vx, sy + 6), (vx, sy + 10)], fill=WALL_D)
        d.line([(sx, sy), (sx + 15, sy)], fill=(84, 88, 90))
        d.line([(sx, sy + 14), (sx + 15, sy + 14)], fill=(10, 11, 12))
        if h % 4 == 0:
            vx = sx + 2 + (h >> 3) % 11
            d.line([(vx, sy + 2), (vx, sy + 7)], fill=(24, 38, 29))
        if h % 8 == 0:
            d.line([(sx + 3, sy + 9), (sx + 7, sy + 5)], fill=(24, 25, 28))
    elif c == "A":
        d.ellipse([sx + 1, sy + 12, sx + 15, sy + 16], fill=(8, 13, 10))
        d.rectangle([sx + 7, sy + 9, sx + 9, sy + 15], fill=TRUNK)
        d.line([(sx + 8, sy + 13), (sx + 3, sy + 15)], fill=TRUNK)
        d.line([(sx + 9, sy + 13), (sx + 14, sy + 15)], fill=TRUNK)
        d.ellipse([sx + 1, sy, sx + 15, sy + 14], fill=TREE)
        d.ellipse([sx + 1, sy + 1, sx + 9, sy + 9], fill=TREE2)
        d.ellipse([sx + 7, sy + 5, sx + 15, sy + 13], fill=TREE2)
        d.line([(sx + 8, sy + 8), (sx + 2, sy + 1)], fill=(30, 24, 20))
        d.line([(sx + 8, sy + 7), (sx + 14, sy + 2)], fill=(30, 24, 20))
        d.line([(sx + 8, sy + 6), (sx + 9, sy)], fill=(30, 24, 20))
        if h % 4 == 0:
            d.point((sx + 10, sy + 4), fill=BLOOD)
    elif c == "t":
        d.ellipse([sx + 2, sy + 11, sx + 14, sy + 15], fill=(10, 17, 14))
        d.rounded_rectangle([sx + 3, sy + 2, sx + 13, sy + 14], 4, fill=(94, 98, 96))
        d.rectangle([sx + 10, sy + 3, sx + 12, sy + 12], fill=(66, 70, 68))
        d.line([(sx + 8, sy + 5), (sx + 8, sy + 11)], fill=WALL_D)
        d.line([(sx + 6, sy + 7), (sx + 11, sy + 7)], fill=WALL_D)
        d.line([(sx + 4, sy + 12), (sx + 7, sy + 9)], fill=(52, 56, 54))
        d.line([(sx + 3, sy + 13), (sx + 7, sy + 13)], fill=(24, 38, 29))
    elif c == "B":
        d.rectangle([sx + 1, sy + 1, sx + 14, sy + 14], fill=(48, 36, 28))
        d.line([(sx + 1, sy + 8), (sx + 14, sy + 8)], fill=(28, 21, 17))
        cols = [(96, 34, 34), (38, 58, 72), (42, 78, 54), (128, 98, 52)]
        for i in range(4):
            d.rectangle([sx + 3 + i * 3, sy + 3, sx + 4 + i * 3, sy + 7], fill=cols[(h + i) % 4])
            d.rectangle([sx + 3 + i * 3, sy + 9, sx + 4 + i * 3, sy + 13], fill=cols[(h + i + 2) % 4])
    elif c == "C":
        d.ellipse([sx + 1, sy + 4, sx + 15, sy + 14], fill=(52, 38, 18))
        d.ellipse([sx + 4, sy + 6, sx + 12, sy + 12], fill=(84, 58, 24))
        d.rectangle([sx + 6, sy + 7, sx + 9, sy + 12], fill=BONE)
        d.line([(sx + 9, sy + 8), (sx + 9, sy + 12)], fill=BONE_D)
        d.polygon([(sx + 6, sy + 7), (sx + 10, sy + 7), (sx + 8, sy + 1)], fill=FLAME2)
        d.point((sx + 8, sy + 5), fill=BONE)
    elif c == "P":
        d.ellipse([sx + 2, sy + 12, sx + 14, sy + 16], fill=WALL_D)
        d.rectangle([sx + 4, sy + 2, sx + 11, sy + 13], fill=(72, 76, 74))
        d.rectangle([sx + 9, sy + 2, sx + 11, sy + 13], fill=(48, 51, 50))
        d.rectangle([sx + 3, sy + 1, sx + 12, sy + 3], fill=BONE_D)
        d.rectangle([sx + 3, sy + 12, sx + 12, sy + 14], fill=BONE_D)
        d.line([(sx + 6, sy + 5), (sx + 8, sy + 9)], fill=(40, 43, 42))
    elif c == "^":
        d.ellipse([sx + 1, sy + 12, sx + 15, sy + 16], fill=(12, 13, 14))
        for i in range(3):
            d.polygon([(sx + 1 + i * 5, sy + 14), (sx + 6 + i * 5, sy + 14),
                       (sx + 3 + i * 5, sy + 4)], fill=BONE_D)
    elif c == "o":
        d.rectangle([sx, sy, sx + 2, sy + 15], fill=WALL)
        d.rectangle([sx + 13, sy, sx + 15, sy + 15], fill=WALL)
        d.rectangle([sx, sy, sx + 15, sy + 2], fill=WALL)
        d.line([(sx, sy), (sx + 15, sy)], fill=(84, 88, 90))
        d.line([(sx + 2, sy + 4), (sx + 2, sy + 11)], fill=(24, 38, 29))
    elif c in "DE":
        open_ = keys_open[0] if c == "D" else keys_open[1]
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=WALL_D)
        if open_:
            d.rectangle([sx + 3, sy, sx + 12, sy + 15], fill=FLOOR2)
        else:
            d.rectangle([sx + 2, sy + 1, sx + 13, sy + 15], fill=(34, 35, 37),
                        outline=BONE_D if c == "D" else GOLD)
            d.line([(sx + 5, sy + 1), (sx + 5, sy + 15)], fill=(20, 21, 23))
            d.line([(sx + 11, sy + 1), (sx + 11, sy + 15)], fill=(20, 21, 23))
            d.ellipse([sx + 6, sy + 6, sx + 10, sy + 10], fill=BLOOD)
    elif c == "@":
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=(29, 29, 31), outline=GOLD)
        d.ellipse([sx + 2, sy + 4, sx + 14, sy + 14], fill=(42, 34, 20))
        d.ellipse([sx + 4, sy + 3, sx + 12, sy + 13], fill=FLAME)
        d.ellipse([sx + 6, sy + 7, sx + 10, sy + 13], fill=BONE)

def draw_atmosphere(d):
    """Vinheta + nevoa nas bordas, igual ao firmware."""
    ink = (3, 4, 4)
    d.rectangle([0, 0, W - 1, 2], fill=ink)
    d.rectangle([0, H - 3, W - 1, H - 1], fill=ink)
    d.rectangle([0, 0, 2, H - 1], fill=ink)
    d.rectangle([W - 3, 0, W - 1, H - 1], fill=ink)
    d.polygon([(0, 0), (26, 0), (0, 18)], fill=ink)
    d.polygon([(W, 0), (W - 26, 0), (W, 18)], fill=ink)
    d.polygon([(0, H), (26, H), (0, H - 18)], fill=ink)
    d.polygon([(W, H), (W - 26, H), (W, H - 18)], fill=ink)
    for x in range(0, W, 2):
        if (x // 2) % 2 == 0:
            d.point((x, 4), fill=ink); d.point((x + 1, H - 5), fill=ink)
        if (x // 2) % 3 == 0:
            d.point((x, 6), fill=ink); d.point((x + 1, H - 7), fill=ink)
    for y in range(0, H, 2):
        if (y // 2) % 2 == 0:
            d.point((4, y), fill=ink); d.point((W - 5, y + 1), fill=ink)
        if (y // 2) % 3 == 0:
            d.point((6, y), fill=ink); d.point((W - 7, y + 1), fill=ink)
    for i in range(5):
        fx = (i * 53 + 24) % (W + 40) - 20
        fy = H - 10 - (i * 3) % 8 if i % 2 == 0 else 8 + (i * 5) % 8
        d.ellipse([fx - 14, fy - 2, fx + 14, fy + 2], fill=(38, 42, 42))
        d.ellipse([fx - 1, fy + 1, fx + 17, fy + 3], fill=(30, 34, 34))

def draw_world(d, camx, camy, keys_open=(True, True)):
    for ty in range(camy // TILE - 1, (camy + H) // TILE + 2):
        for tx in range(camx // TILE - 1, (camx + W) // TILE + 2):
            draw_tile(d, tx, ty, tx * TILE - camx, ty * TILE - camy, keys_open)
    draw_atmosphere(d)

# ---- bonecos top-down (espelham o firmware) ----
def skull(d, x, y, direction="down", bone=BONE, eye=EYE, flame_top=True):
    d.ellipse([x - 6, y - 6, x + 6, y + 6], fill=bone)
    if direction == "down":
        d.rectangle([x - 4, y + 4, x + 3, y + 6], fill=bone)
        for ex in (x - 3, x + 3):
            d.ellipse([ex - 2, y - 1, ex + 2, y + 3], fill=BLACK)
            d.point((ex, y + 1), fill=eye)
    elif direction == "up":
        d.arc([x - 4, y - 3, x + 4, y + 3], 200, 340, fill=BONE_D)
    else:
        s = 1 if direction == "right" else -1
        d.ellipse([x + s * 3 - 2, y - 1, x + s * 3 + 2, y + 3], fill=BLACK)
        d.point((x + s * 3, y + 1), fill=eye)
    if flame_top:
        d.polygon([(x - 2, y - 6), (x + 2, y - 6), (x, y - 11)], fill=FLAME2)

def vela(d, x, y, direction="down", walking=False, bob=0):
    d.ellipse([x - 6, y - 1, x + 6, y + 3], fill=(6, 7, 8))
    sway = 1 if walking and bob else 0
    d.polygon([(x - 7 + sway, y + 1), (x + 7 - sway, y + 1), (x, y - 9 - bob)], fill=CLOAK)
    d.ellipse([x - 6, y - 10 - bob, x + 6, y - 2 - bob], fill=CLOAK)
    d.line([(x - 7 + sway, y + 1), (x, y - 9 - bob)], fill=(62, 70, 64))
    d.line([(x + 7 - sway, y + 1), (x, y - 9 - bob)], fill=(62, 70, 64))
    if direction == "up":
        d.ellipse([x - 7, y - 16 - bob, x + 7, y - 6 - bob], fill=(36, 43, 41))
    skull(d, x, y - 12 - bob, direction)

def ghost(d, x, y, guardian=False, fx=0):
    """fx: 0 normal, 1 investida carregando, 2 atordoado, 3 invocado."""
    y -= 6
    body = (49, 53, 58) if guardian else ((122, 92, 96) if fx == 3 else GHOST)
    r = 11 if guardian else 8
    if fx == 1:
        d.ellipse([x - r - 5, y + 2 - r - 6, x + r + 5, y + 2 + r + 6], fill=(70, 12, 14))
        d.ellipse([x - r - 7, y + 2 - r - 8, x + r + 7, y + 2 + r + 8], outline=EYE)
    d.ellipse([x - r + 2, y + r + 2, x + r - 2, y + r + 6], fill=(6, 7, 8))
    d.ellipse([x - r, y - r - 1, x + r, y + r + 1], fill=body)
    d.rectangle([x - r, y, x + r, y + r - 2], fill=body)
    for i in range(4):
        d.polygon([(x - r + i * r // 2, y + r - 2),
                   (x - r + (i + 1) * r // 2, y + r - 2),
                   (x - r + i * r // 2 + r // 4, y + r + 3)], fill=body)
    for ex in (x - r // 2, x + r // 2):
        d.ellipse([ex - 2, y - 3, ex + 2, y + 1], fill=BLACK)
        if guardian:
            d.point((ex, y - 1), fill=EYE)
    d.ellipse([x - 2, y + 2, x + 2, y + 7], fill=BLACK)
    if guardian:
        for cx in (x - 5, x, x + 5):
            d.polygon([(cx - 3, y - r - 1), (cx + 3, y - r - 1),
                       (cx, y - r - 9)], fill=GOLD)
    if fx == 2:
        for i in range(3):
            a = i * 2.094
            sx, sy = x + int(math.cos(a) * 10), y - r - 4 + int(math.sin(a) * 3)
            d.ellipse([sx - 1, sy - 1, sx + 1, sy + 1], fill=GOLD)

def npc(d, x, y, idx):
    robe = [(62, 44, 32), (34, 48, 56), (50, 36, 30)][idx]
    d.ellipse([x - 6, y - 1, x + 6, y + 3], fill=(6, 7, 8))
    d.polygon([(x - 7, y + 1), (x + 7, y + 1), (x, y - 8)], fill=robe)
    d.ellipse([x - 6, y - 9, x + 6, y - 1], fill=robe)
    skull(d, x, y - 11, "down", BONE_D, FLAME, False)
    if idx == 0:
        d.arc([x - 7, y - 17, x + 7, y - 7], 180, 360, fill=(110, 72, 48))
    elif idx == 1:
        d.rectangle([x + 5, y - 4, x + 11, y], fill=(92, 32, 32))
    else:
        d.line([(x + 6, y + 1), (x + 11, y - 8)], fill=BONE_D)
        d.rectangle([x + 8, y - 11, x + 13, y - 7], fill=(92, 96, 94))

def flame_soul(d, x, y):
    d.ellipse([x - 4, y + 4, x + 4, y + 7], fill=(6, 7, 8))
    d.ellipse([x - 4, y - 10, x + 4, y + 2], fill=FLAME)
    d.ellipse([x - 2, y - 5, x + 2, y + 1], fill=BONE)

def key_item(d, x, y, col=GOLD):
    d.ellipse([x - 5, y + 3, x + 5, y + 6], fill=(6, 7, 8))
    d.ellipse([x - 8, y - 8, x, y], outline=col, width=2)
    d.line([(x, y - 4), (x + 9, y - 4)], fill=col, width=2)
    d.line([(x + 6, y - 4), (x + 6, y)], fill=col, width=2)
    d.line([(x + 9, y - 4), (x + 9, y + 1)], fill=col, width=2)

def sign_post(d, x, y):
    d.rectangle([x - 1, y - 8, x + 1, y], fill=TRUNK)
    d.rounded_rectangle([x - 7, y - 15, x + 7, y - 7], 2, fill=(72, 54, 38))
    d.line([(x - 5, y - 12), (x + 5, y - 12)], fill=BONE)
    d.line([(x - 5, y - 9), (x + 2, y - 9)], fill=BONE_D)

def chest(d, x, y, opened=False):
    """Bau de madeira podre com ferragens (espelha drawChest)."""
    d.ellipse([x - 8, y - 1, x + 8, y + 3], fill=(6, 7, 8))
    d.rectangle([x - 7, y - 8, x + 6, y], fill=(72, 50, 32), outline=(36, 25, 18))
    d.line([(x - 7, y - 4), (x + 6, y - 4)], fill=(44, 30, 20))
    if opened:
        d.rectangle([x - 7, y - 13, x + 6, y - 10], fill=(56, 40, 26))
        d.rectangle([x - 5, y - 7, x + 4, y - 6], fill=(18, 13, 10))
    else:
        d.rounded_rectangle([x - 7, y - 12, x + 6, y - 8], 2, fill=(86, 60, 38))
        d.line([(x - 4, y - 12), (x - 4, y)], fill=GOLD)
        d.line([(x + 3, y - 12), (x + 3, y)], fill=GOLD)
        d.rectangle([x - 1, y - 7, x + 1, y - 5], fill=GOLD)

def heart(d, x, y, full=True):
    c = BLOOD if full else (40, 22, 24)
    d.ellipse([x - 4, y - 3, x, y + 1], fill=c)
    d.ellipse([x, y - 3, x + 4, y + 1], fill=c)
    d.polygon([(x - 4, y), (x + 4, y), (x, y + 4)], fill=c)
    if full:
        d.point((x - 2, y - 2), fill=(220, 120, 110))

def battery(d, x, y, pct=77):
    d.rounded_rectangle([x - 2, y - 2, x + 17, y + 8], 3, fill=PANEL)
    d.rectangle([x, y, x + 13, y + 6], outline=BONE_D)
    d.rectangle([x + 14, y + 2, x + 15, y + 4], fill=BONE_D)
    w = pct * 12 // 100
    d.rectangle([x + 1, y + 1, x + w, y + 5], fill=FLAME if pct > 50 else GOLD)

def hud(d, title, souls, keys=1, lives=3, max_lives=3, boot=False):
    """HUD v0.4.0: coracoes cheios/vazios, almas, chaves, bota, bateria."""
    keys_w = 8 * keys
    hud_w = 8 + max_lives * 10 + 78 + (keys_w and 16) + (10 if boot else 0)
    d.rounded_rectangle([2, 2, 2 + hud_w, 15], 4, fill=PANEL)
    for i in range(max_lives):
        heart(d, 10 + i * 10, 8, i < lives)
    hx = 8 + max_lives * 10 + 2
    text(d, f"almas {souls}/14", hx, 9, FLAME, anchor="lm")
    hx += 76
    for k in range(keys):
        col = BONE_D if k == 0 else GOLD
        d.ellipse([hx, 5, hx + 4, 9], outline=col)
        d.line([(hx + 4, 7), (hx + 8, 7)], fill=col)
        d.line([(hx + 7, 7), (hx + 7, 10)], fill=col)
        hx += 8
    if boot:
        d.rectangle([hx + 1, 4, hx + 3, 9], fill=BONE)
        d.rectangle([hx + 1, 9, hx + 6, 10], fill=BONE)
    battery(d, W - 20, 4)
    if title:
        tw = min(232, len(title) * 6 + 12)
        d.rounded_rectangle([120 - tw // 2, 18, 120 + tw // 2, 31], 4,
                            fill=PANEL, outline=(48, 40, 26))
        text(d, title, 120, 25, GOLD)

def boss_bar(d, hp, can_hurt=True):
    d.rounded_rectangle([50, H - 14, 190, H - 3], 3, fill=PANEL)
    text(d, "GUARDIAO", 54, H - 8, GOLD, anchor="lm")
    for i in range(3):
        bx = 108 + i * 26
        d.rectangle([bx, H - 12, bx + 23, H - 6], outline=BONE_D)
        if i < hp:
            d.rectangle([bx + 1, H - 11, bx + 22, H - 7],
                        fill=BLOOD if can_hurt else MUTED)

def scene(camx, camy, player, direction="down", souls=5, keys=1, title="",
          walking=False, bob=0, keys_open=(True, True), collected=(),
          opened=(), lives=3, max_lives=3, boot=False, ghost_fx=None,
          extra_ghosts=(), boss_hp=None, ghosts_alive=None):
    """Cena top-down fiel: mundo + objetos + entidades por Y."""
    img = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(img)
    camx = max(0, min(64 * TILE - W, camx))
    camy = max(0, min(40 * TILE - H, camy))
    draw_world(d, camx, camy, keys_open)
    for i, (tx, ty) in enumerate(FLAMES):
        if i in collected:
            continue
        flame_soul(d, tx * TILE + 8 - camx, ty * TILE + 10 - camy)
    for k, (tx, ty) in enumerate(KEYS):
        if k < keys:
            continue
        key_item(d, tx * TILE + 8 - camx, ty * TILE + 10 - camy)
    for i, (tx, ty, _) in enumerate(CHESTS):
        chest(d, tx * TILE + 8 - camx, ty * TILE + 13 - camy, i in opened)
    for tx, ty in SIGNS:
        sign_post(d, tx * TILE + 8 - camx, ty * TILE + 14 - camy)
    ghost_fx = ghost_fx or {}
    ents = [(player[1], "vela", player)]
    ents += [(ty * TILE + 14, "npc", i) for i, (tx, ty) in enumerate(NPCS)]
    ents += [(ty * TILE + 8, "ghost", i) for i, (tx, ty) in enumerate(GHOSTS)
             if ghosts_alive is None or i in ghosts_alive]
    ents += [(y, "extra", (x, y)) for (x, y) in extra_ghosts]
    for _, kind, ref in sorted(ents, key=lambda e: e[0]):
        if kind == "vela":
            vela(d, ref[0] - camx, ref[1] - camy, direction, walking, bob)
        elif kind == "npc":
            tx, ty = NPCS[ref]
            npc(d, tx * TILE + 8 - camx, ty * TILE + 14 - camy, ref)
        elif kind == "extra":  # fantasma de sangue invocado
            ghost(d, ref[0] - camx, ref[1] - camy, fx=3)
        else:
            tx, ty = GHOSTS[ref]
            ghost(d, tx * TILE + 8 - camx, ty * TILE + 8 - camy,
                  guardian=(ref == len(GHOSTS) - 1), fx=ghost_fx.get(ref, 0))
    if boss_hp is not None:
        boss_bar(d, boss_hp, souls >= 8)
    hud(d, title, souls, keys, lives, max_lives, boot)
    return img

def at(tx, ty):
    return (tx * TILE + 8, ty * TILE + 12)

def cam_for(tx, ty):
    return (tx * TILE + 8 - W // 2, ty * TILE + 8 - H // 2)


# ---- loading cinematografico + menu + ajuda (espelham o firmware v0.4.0) ----
TIPS = re.findall(r'"(Dica: [^"]+)"',
                  re.search(r"LOADING_TIPS\[\] = \{(.*?)\};", INO, re.S).group(1))
assert len(TIPS) == 10
STAGES = ["abrindo os olhos...", "carregando o mundo...",
          "contando as almas...", "afinando a trilha...",
          "subindo o Wi-Fi do controle..."]

def _lerp(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

def _candle(d, x, y, lit):
    if lit:
        d.ellipse([x - 10, y - 15, x + 10, y - 1], fill=(38, 28, 14))
        d.ellipse([x - 6, y - 12, x + 6, y - 4], fill=(64, 44, 18))
    d.rectangle([x - 3, y - 4, x + 3, y + 7], fill=BONE if lit else BONE_D)
    if lit:
        d.polygon([(x - 3, y - 4), (x + 3, y - 4), (x, y - 13)], fill=FLAME2)
        d.point((x, y - 7), fill=BONE)

def loading_frame(elapsed):
    """Frame do loading de boot (7200ms), igual ao drawLoading()."""
    dur = 7200
    p = min(1.0, elapsed / dur)
    img = Image.new("RGB", (W, H), (3, 4, 4)); d = ImageDraw.Draw(img)
    for i in range(14):
        sx = (i * 61 + int(elapsed / 90) * (1 + i % 3)) % W
        sy = 8 + (i * 37) % 92 + int(math.sin(elapsed / 700 + i) * 3)
        d.ellipse([sx - 1, sy - 1, sx + 1, sy + 1],
                  fill=FLAME if i % 3 else GOLD)
    d.ellipse([-10, 126, 130, 138], fill=(30, 34, 34))
    d.ellipse([122, 125, 250, 135], fill=(38, 42, 42))
    bone = _lerp((10, 11, 11), BONE, (elapsed - 700) / 1900)
    cx, cy = 120, 36
    d.ellipse([cx - 19, cy - 18, cx + 19, cy + 18], fill=bone)
    d.rectangle([cx - 11, cy + 13, cx + 11, cy + 21], fill=bone)
    for i in range(4):
        d.line([(cx - 7 + i * 5, cy + 15), (cx - 7 + i * 5, cy + 20)],
               fill=BONE_D)
    eye_h = 1 + int(min(1.0, elapsed / 1200) * 5)
    for e in (-1, 1):
        ex = cx + e * 8
        d.ellipse([ex - 5, cy + 2 - eye_h, ex + 5, cy + 2 + eye_h],
                  fill=BLACK)
        if elapsed > 350:
            d.ellipse([ex - 4, cy - 2, ex + 4, cy + 6], fill=(70, 14, 14))
            d.ellipse([ex - 2, cy, ex + 2, cy + 4], fill=EYE)
    d.polygon([(cx - 3, cy + 8), (cx + 3, cy + 8), (cx, cy + 13)], fill=BLACK)
    if elapsed > 2600:
        d.polygon([(cx - 5, cy - 18), (cx + 5, cy - 18), (cx, cy - 30)],
                  fill=FLAME2)
        d.ellipse([cx - 2, cy - 23, cx + 2, cy - 19], fill=BONE)
    letters = 0 if elapsed < 1400 else min(10, int((elapsed - 1400) / 220) + 1)
    text(d, "CRYPTBOUND"[:letters], 121, 71, BLACK, size=20)
    text(d, "CRYPTBOUND"[:letters], 120, 70,
         _lerp(BONE_D, BONE, (elapsed - 700) / 1900), size=20)
    if elapsed > 3400:
        text(d, "Souls of the Hollow Crypt", 120, 86, FLAME)
    _candle(d, 26, 92, p > 0.35); _candle(d, 214, 92, p > 0.55)
    _candle(d, 48, 100, p > 0.72); _candle(d, 192, 100, p > 0.86)
    stage = 0 if p < 0.18 else 1 if p < 0.42 else 2 if p < 0.66 \
        else 3 if p < 0.86 else 4
    text(d, STAGES[stage], 120, 100, MUTED)
    d.rounded_rectangle([24, 108, 216, 115], 3, fill=(16, 18, 18),
                        outline=(58, 60, 58))
    if p > 0:
        d.rounded_rectangle([26, 110, 26 + int(188 * p), 113], 2, fill=FLAME2)
    vela(d, 28 + int(184 * p), 107, "right", walking=True,
         bob=int(elapsed / 130) % 2)
    text(d, f"{int(p * 100)}%", 216, 100, GOLD, anchor="rm")
    if elapsed > 2600 and (elapsed // 2400) % 2 == 1:
        text(d, "BtnA pula o loading", 120, 121, BONE_D)
    else:
        text(d, TIPS[(elapsed // 2400) % len(TIPS)], 120, 121, BONE_D)
    return img

def menu_frame(sel=0, elapsed=0):
    """Menu principal (espelha drawMenu), selecao parametrizavel."""
    img = Image.new("RGB", (W, H), BLACK); d = ImageDraw.Draw(img)
    draw_world(d, 20 + int(elapsed / 90) % 120, 250)
    for i in range(10):  # almas subindo (drawRisingSouls)
        t = elapsed + i * 1370
        life = t % 5200
        y = H + 6 - life * (H + 20) // 5200
        x = (i * 47 + 13) % W + int(math.sin(t / 600 + i) * 6)
        r = 1 if life > 4000 else 2
        d.ellipse([x - r, y - r, x + r, y + r], fill=GOLD if i % 3 == 0 else FLAME)
    vela(d, 52, 96, "right"); ghost(d, 204, 72)
    flame_soul(d, 168, 104); flame_soul(d, 88, 66)
    text(d, "CRYPTBOUND", 121, 25, BLACK, size=22)
    text(d, "CRYPTBOUND", 120, 24, size=22)
    text(d, "Souls of the Hollow Crypt", 120, 40, FLAME)
    d.rounded_rectangle([58, 48, 182, 126], 7, fill=PANEL,
                        outline=(58, 60, 58))
    battery(d, W - 20, 4)
    for i, it in enumerate(["Continuar  5/14", "Novo jogo", "Capitulos",
                            "Como jogar", "Volume: medio", "WiFi controle: ON"]):
        y = 56 + i * 12
        if i == sel:
            d.rounded_rectangle([64, y - 6, 176, y + 6], 4, fill=(62, 17, 21))
        text(d, it, 120, y, BONE if i == sel else MUTED)
    text(d, "Celular: rede CRYPTBOUND-CTRL", 120, 130)
    return img


def help_frame(elapsed=3600):
    """Tela 'Como jogar' (espelha drawHelp): passo a passo do celular."""
    img = Image.new("RGB", (W, H), BLACK); d = ImageDraw.Draw(img)
    draw_world(d, 20 + int(elapsed / 90) % 120, 250)
    d.rounded_rectangle([6, 4, 234, 131], 8, fill=PANEL,
                        outline=(58, 60, 58))
    text(d, "COMO JOGAR", 120, 15, size=14)
    lines = [("PELO CELULAR (WiFi)", FLAME2),
             ("1. Menu: WiFi controle ON", BONE),
             ("2. No celular, conecte na rede", BONE),
             ("CRYPTBOUND-CTRL (sem senha)", GOLD),
             ("3. O portal abre sozinho;", BONE),
             ("se nao abrir: 192.168.4.1", BONE),
             ("Direcional anda (8 direcoes)", MUTED),
             ("A age (segure: carrega)  B anda", MUTED),
             ("START abre o mapa e o diario", MUTED),
             ("SEM CELULAR: B gira/anda", FLAME),
             ("A age/ataca (mira sozinho) A+B mapa", FLAME),
             ("BtnA volta ao menu", BONE_D)]
    for i, (t, c) in enumerate(lines):
        text(d, t, 120, 30 + i * 8 + (2 if i > 0 else 0), c)
    return img

# ---- screenshots das regioes ----
REGIOES = [
    ("regiao-cemiterio.png", (6, 24), "right", "Cemiterio", 1, 0, (False, False)),
    ("regiao-tumulo.png", (7, 6), "up", "Tumulo Secreto", 2, 0, (False, False)),
    ("regiao-bosque.png", (17, 7), "up", "Bosque Secreto", 3, 0, (False, False)),
    ("regiao-salao.png", (16, 24), "up", "Salao das Velas", 3, 0, (False, False)),
    ("regiao-biblioteca.png", (29, 9), "up", "Biblioteca Morta", 6, 1, (True, False)),
    ("regiao-praca.png", (33, 20), "right", "Praca das Velas", 6, 1, (True, False)),
    ("regiao-poco.png", (34, 31), "down", "Poco das Almas", 7, 1, (True, False)),
    ("regiao-santuario.png", (40, 7), "up", "Santuario", 8, 1, (True, False)),
    ("regiao-antecamara.png", (50, 21), "right", "Antecamara", 9, 2, (True, True)),
    ("regiao-trono.png", (57, 22), "right", "Trono do Guardiao", 10, 2, (True, True)),
]
for name, (tx, ty), direction, title, souls, keys, ko in REGIOES:
    cx, cy = cam_for(tx, ty)
    save(scene(cx, cy, at(tx, ty), direction, souls, keys, title,
               keys_open=ko), name)

# gameplay em destaque (praca, andando) + guardiao
cx, cy = cam_for(33, 20)
save(scene(cx, cy, at(33, 20), "right", 6, 1, "Praca das Velas",
           walking=True, bob=1, keys_open=(True, False)), "gameplay.png")
# luta com o Guardiao: carregando a investida (aura), 1 fantasma de
# sangue invocado, barra de vida 2/3 e o checkpoint da vela do trono
cx, cy = cam_for(57, 21)
save(scene(cx, cy, at(55, 22), "right", 10, 2, "O Guardiao chama os mortos!",
           keys_open=(True, True), lives=3, max_lives=4, boot=True,
           ghost_fx={8: 1}, extra_ghosts=[(58 * TILE + 8 - 26, 21 * TILE + 8)],
           boss_hp=2, opened=(0, 1)), "guardiao.png")
# bau sendo aberto no Bosque Secreto (coracao extra)
cx, cy = cam_for(18, 8)
save(scene(cx, cy, at(20, 9) , "up", 4, 1, "Coracao extra! Vida maxima +1",
           lives=4, max_lives=4, opened=(0,), keys_open=(False, False)),
     "bau.png")

# ---- GIF: Vela explorando a praca (leste, depois norte) ----
frames = []
path = [(26 + i * 0.45, 20) for i in range(20)] + \
       [(35, 20 - i * 0.45) for i in range(1, 15)]
for f, (tx, ty) in enumerate(path):
    px_, py_ = int(tx * TILE + 8), int(ty * TILE + 12)
    direction = "right" if f < 20 else "up"
    img = scene(px_ - W // 2, py_ - H // 2, (px_, py_), direction,
                6, 1, "", walking=True, bob=f % 2, keys_open=(True, False))
    frames.append(img.resize((W * S, H * S), Image.NEAREST))
frames[0].save(ASSETS / "gameplay.gif", save_all=True,
               append_images=frames[1:], duration=110, loop=0)
print("assets/gameplay.gif")

# ---- menu / loading / capitulos / cutscenes / final ----
save(menu_frame(0, 3600), "menu.png")
save(help_frame(), "ajuda.png")
save(loading_frame(5600), "loading.png")
_frames = [loading_frame(t).resize((W * S, H * S), Image.NEAREST)
           for t in range(0, 7201, 300)]
_frames[0].save(ASSETS / "loading.gif", save_all=True,
                append_images=_frames[1:], duration=300, loop=0)
print("assets/loading.gif")

img = Image.new("RGB", (W, H), BLACK); d = ImageDraw.Draw(img)
draw_world(d, 20, 250)
d.rounded_rectangle([16, 12, 224, 116], 8, fill=PANEL, outline=(58, 60, 58))
text(d, "Capitulos", 120, 28, size=14)
for i, t in enumerate(["Capitulo 1 - O Despertar",
                       "Capitulo 2 - Alem da Porta de Pedra",
                       "Capitulo 3 - O Guardiao [trancado]"]):
    y = 56 + i * 22
    if i == 0:
        d.rounded_rectangle([24, y - 9, 216, y + 9], 5, fill=(62, 17, 21))
    text(d, t, 120, y, BONE if i == 0 else MUTED)
text(d, "BtnB troca   BtnA joga", 120, 128)
save(img, "capitulos.png")

def cutscene(name, title, line, spawn, guardian=False, outro=False):
    img = Image.new("RGB", (W, H), BLACK); d = ImageDraw.Draw(img)
    draw_world(d, spawn[0] * TILE - 60, spawn[1] * TILE - 70)
    if outro:
        for (x, y) in [(60, 60), (96, 44), (132, 56), (168, 40), (198, 62)]:
            flame_soul(d, x, y)
    vela(d, 48, 88, "right")
    ghost(d, 194, 82 if guardian else 76, guardian)
    flame_soul(d, 120, 88)
    text(d, title, 120, 14, GOLD)
    d.rounded_rectangle([12, 94, 228, 130], 6, fill=PANEL, outline=FLAME)
    text(d, line, 120, 108)
    text(d, "BtnA >", 216, 124, MUTED)
    save(img, name)

cutscene("dialogo.png", "Capitulo 1 - O Despertar",
         "VELA: As almas da cripta", (3, 20))
cutscene("cutscene-cap2.png", "Capitulo 2 - Alem da Porta de Pedra",
         "VELA: A praca das velas.", (23, 20))
cutscene("cutscene-cap3.png", "Capitulo 3 - O Guardiao",
         "GUARDIAO: Quem ousa acender", (47, 20), guardian=True)
cutscene("final.png", "Final", "VELA: Boa noite, Guardiao.", (47, 20), outro=True)
cutscene("final-verdadeiro.png", "Final verdadeiro",
         "O sino da torre volta a tocar", (47, 20), outro=True)

# ---- minimapa do jogo + mapa do mundo inteiro ----
def minimap_col(c):
    return {"#": WALL, "f": WALL, ",": GRASS, "+": PATH, "~": WATER,
            "=": (72, 54, 38), "A": TREE, "D": BLOOD, "E": BLOOD,
            "@": GOLD}.get(c, FLOOR)

# mapa do jogo (drawMap v0.4.0): nevoa nas regioes nunca visitadas,
# chamas/baus so onde ja explorou, ponto de renascer e a Vela
VISITED = {"Cemiterio", "Tumulo Secreto", "Salao das Velas",
           "Praca das Velas", "Biblioteca Morta", "Poco das Almas"}
COLLECTED = {0, 1, 3, 5, 7}
def visited(tx, ty):
    r = region_at(tx, ty)
    return r < 0 or REGIONS[r][0] in VISITED
img = Image.new("RGB", (W, H), (7, 8, 9)); d = ImageDraw.Draw(img)
text(d, "Mapa do Mundo - Cripta", 120, 8)
for ty in range(40):
    for tx in range(64):
        c = tile_at(tx, ty)
        col = minimap_col(c)
        if c != "#" and not visited(tx, ty):
            col = (16, 17, 19) if (tx + ty) & 1 else (13, 14, 16)
        if c == "D":
            col = GOLD
        d.rectangle([24 + tx * 3, 14 + ty * 3, 26 + tx * 3, 16 + ty * 3], fill=col)
for i, (tx, ty) in enumerate(FLAMES):
    if i not in COLLECTED and visited(tx, ty):
        d.ellipse([24 + tx * 3, 14 + ty * 3, 26 + tx * 3, 16 + ty * 3], fill=FLAME)
for tx, ty, _ in CHESTS:
    if visited(tx, ty):
        d.rectangle([24 + tx * 3, 14 + ty * 3, 26 + tx * 3, 16 + ty * 3],
                    fill=(150, 100, 50))
for k, (tx, ty) in enumerate(KEYS):
    if k == 1:
        d.ellipse([23 + tx * 3, 13 + ty * 3, 27 + tx * 3, 17 + ty * 3], fill=GOLD)
d.ellipse([24 + 13 * 3 - 1, 14 + 17 * 3 - 1, 24 + 13 * 3 + 3, 14 + 17 * 3 + 3],
          outline=FLAME2)
d.ellipse([24 + 33 * 3 - 1, 14 + 20 * 3 - 1, 24 + 33 * 3 + 3, 14 + 20 * 3 + 3],
          fill=EYE)
text(d, "Praca das Velas 5/14  A volta  B diario", 120, 130, GOLD)
save(img, "mapa.png")

# Diario da Vela (drawDiary): resumo, estatisticas e objetivo atual
img = Image.new("RGB", (W, H), (10, 9, 8)); d = ImageDraw.Draw(img)
d.rounded_rectangle([6, 4, 233, 130], 6, fill=(30, 26, 21), outline=(92, 74, 46))
d.line([(14, 22), (225, 22)], fill=(72, 58, 38))
text(d, "~ Diario da Vela ~", 120, 13, GOLD)
text(d, "Capitulo 2 - Alem da Porta de Pedra", 14, 30, BONE, anchor="lm")
text(d, "Almas 5/14   Chaves 1/2   Baus 1/3", 14, 42, FLAME, anchor="lm")
text(d, "Vida max 4   Bota de osso: nao", 14, 53, BONE_D, anchor="lm")
text(d, "Tempo 0:23:41   Mortes 2", 14, 64, BONE_D, anchor="lm")
text(d, "Regioes exploradas 6/10", 14, 75, BONE_D, anchor="lm")
d.line([(14, 84), (225, 84)], fill=(72, 58, 38))
text(d, "Objetivo:", 14, 93, FLAME2, anchor="lm")
text(d, "Ache a chave do silencio no", 14, 104, BONE, anchor="lm")
text(d, "Santuario (nordeste da praca).", 14, 114, BONE, anchor="lm")
text(d, "A volta ao jogo   B mapa", 120, 125, MUTED)
save(img, "diario.png")

# mundo inteiro em tiles de verdade (64x40 -> 512x320, ampliado 2x)
img = Image.new("RGB", (64 * 8, 40 * 8), BLACK); d = ImageDraw.Draw(img)
for ty in range(40):
    for tx in range(64):
        d.rectangle([tx * 8, ty * 8, tx * 8 + 7, ty * 8 + 7],
                    fill=minimap_col(tile_at(tx, ty)))
for tx, ty in FLAMES:
    d.ellipse([tx * 8 + 2, ty * 8 + 1, tx * 8 + 6, ty * 8 + 7], fill=FLAME)
for tx, ty in KEYS:
    d.ellipse([tx * 8 + 1, ty * 8 + 1, tx * 8 + 7, ty * 8 + 7], fill=GOLD)
save(img, "mundo-completo.png", scale=2)

# ---- fichas: personagens (Vela nas 4 direcoes) e itens ----
def sheet(title, cards, name):
    rows = (len(cards) + 2) // 3
    img = Image.new("RGB", (480, 48 + rows * 126), (7, 8, 9)); d = ImageDraw.Draw(img)
    text(d, title, 240, 24, size=17)
    for i, (label, sub, fn) in enumerate(cards):
        cx, cy = 16 + (i % 3) * 156, 48 + (i // 3) * 126
        d.rounded_rectangle([cx, cy, cx + 144, cy + 116], 10,
                            fill=(16, 18, 18), outline=(58, 60, 58))
        tile = Image.new("RGB", (56, 56), (16, 18, 18))
        fn(ImageDraw.Draw(tile))
        img.paste(tile.resize((96, 96), Image.NEAREST), (cx + 24, cy + 2))
        text(d, label, cx + 72, cy + 100, GOLD, size=10)
        text(d, sub, cx + 72, cy + 112, MUTED, size=8)
    save(img, name, scale=2)

def sheet_rows(n):
    return 48 + ((n + 2) // 3) * 126 + 6

sheet("Personagens da cripta (visao de cima)", [
    ("VELA", "frente / costas / perfil",
     lambda td: (vela(td, 14, 40, "down"), vela(td, 28, 40, "up"),
                 vela(td, 42, 40, "right"))),
    ("FANTASMA", "vagueia e persegue", lambda td: ghost(td, 28, 34)),
    ("GUARDIAO", "do Silencio", lambda td: ghost(td, 28, 36, True)),
    ("VELA ANCIA", "no Salao das Velas", lambda td: npc(td, 28, 40, 0)),
    ("BIBLIOTECARIO", "na Biblioteca Morta", lambda td: npc(td, 28, 40, 1)),
    ("FERREIRO", "de Ossos, na Antecamara", lambda td: npc(td, 28, 40, 2)),
    ("INVESTIDA", "o aviso: saia da frente!", lambda td: ghost(td, 28, 36, True, 1)),
    ("ATORDOADO", "a hora de golpear", lambda td: ghost(td, 28, 36, True, 2)),
    ("FANTASMA DE SANGUE", "invocado pelo Guardiao", lambda td: ghost(td, 28, 34, fx=3)),
], "personagens.png")

def item_tile(kind):
    def fn(td):
        if kind == "alma":
            flame_soul(td, 28, 34)
        elif kind == "chave-pedra":
            key_item(td, 24, 32, BONE_D)
        elif kind == "chave-silencio":
            key_item(td, 24, 32, GOLD)
        elif kind == "porta":
            draw_tile(td, 21, 20, 20, 20, keys_open=(False, False))
        elif kind == "altar":
            draw_tile(td, 60, 20, 20, 20)
        elif kind == "espinhos":
            draw_tile(td, 8, 19, 20, 20)
        elif kind == "bau":
            chest(td, 28, 38)
        elif kind == "coracao":
            heart(td, 22, 30); heart(td, 34, 30, False)
        elif kind == "vela":
            draw_tile(td, 13, 16, 20, 20)
            td.ellipse([18, 15, 38, 35], outline=(120, 82, 30))
    return fn

sheet("Itens e segredos", [
    ("CHAMA DA ALMA", "14 escondidas", item_tile("alma")),
    ("CHAVE DE PEDRA", "no Tumulo Secreto", item_tile("chave-pedra")),
    ("CHAVE DO SILENCIO", "no Santuario", item_tile("chave-silencio")),
    ("PORTA TRANCADA", "pede a chave certa", item_tile("porta")),
    ("ALTAR DO TRONO", "leve 8+ almas", item_tile("altar")),
    ("ESPINHOS", "nao pise!", item_tile("espinhos")),
    ("BAU", "3 escondidos: vida e bota", item_tile("bau")),
    ("CORACAO", "fantasmas deixam cair", item_tile("coracao")),
    ("VELA ACESA", "ponto de renascer", item_tile("vela")),
], "itens.png")

# ---- controle pelo celular (mockup fiel ao gamepad web retro v0.3.2) ----
img = Image.new("RGB", (640, 380), (5, 6, 7)); d = ImageDraw.Draw(img)
# carcaca do portatil antigo: pedra escura, canto inferior direito arredondado
d.rounded_rectangle([28, 16, 612, 364], 30, fill=(36, 38, 34), outline=(12, 13, 12), width=4)
d.rounded_rectangle([34, 22, 606, 358], 26, outline=(90, 92, 84), width=2)
for (sx, sy) in [(48, 36), (592, 36), (48, 344), (586, 332)]:
    d.ellipse([sx-6, sy-6, sx+6, sy+6], fill=(120, 122, 114), outline=(20, 21, 20))
    d.line([(sx-4, sy+3), (sx+4, sy-3)], fill=(20, 21, 20), width=2)
# LEDs + placa
d.ellipse([66, 34, 76, 44], fill=EYE); text(d, "POWER", 104, 39, MUTED, size=9)
d.ellipse([140, 34, 150, 44], fill=FLAME2); text(d, "LINK", 172, 39, MUTED, size=9)
text(d, "CRYPTBOUND", 540, 39, BONE, size=12)
# moldura + LCD decorativo
d.rounded_rectangle([150, 54, 490, 196], 18, fill=(8, 9, 9), outline=(0, 0, 0), width=3)
d.rectangle([164, 66, 476, 176], fill=(10, 21, 18), outline=(0, 0, 0), width=2)
for yy in range(68, 176, 4):
    d.line([(164, yy), (476, yy)], fill=(6, 13, 11))
# caveirinha + velas na tela
for fx in (238, 402):
    d.ellipse([fx-6, 78, fx+6, 98], fill=FLAME2)
    d.ellipse([fx-3, 84, fx+3, 96], fill=(255, 243, 196))
d.ellipse([296, 72, 344, 112], fill=BONE)
d.rectangle([306, 106, 334, 120], fill=BONE)
for ex in (310, 330):
    d.ellipse([ex-6, 88, ex+6, 100], fill=BLACK)
    d.ellipse([ex-2, 92, ex+2, 96], fill=EYE)
d.polygon([(320, 100), (316, 108), (324, 108)], fill=BLACK)
for tx in (312, 320, 328):
    d.line([(tx, 112), (tx, 119)], fill=BLACK, width=2)
text(d, "CRYPTBOUND", 320, 138, FLAME2, size=22)
text(d, "SOULS OF THE HOLLOW CRYPT", 320, 156, (159, 216, 201), size=9)
text(d, "CONECTADO - CRYPTBOUND-CTRL", 320, 169, BONE, size=9)
text(d, "DOT MATRIX WITH CANDLELIGHT", 320, 187, MUTED, size=8)
# D-pad em cruz classico (cantos = diagonais)
cx, cy, a = 128, 282, 34
for (ox, oy, lab) in [(0, -a, "^"), (0, a, "v"), (-a, 0, "<"), (a, 0, ">")]:
    d.rectangle([cx+ox-a//2, cy+oy-a//2, cx+ox+a//2, cy+oy+a//2],
                fill=(24, 25, 24), outline=(76, 78, 72), width=2)
    text(d, lab, cx+ox, cy+oy, (207, 200, 174), size=15)
d.rectangle([cx-a//2, cy-a//2, cx+a//2, cy+a//2], fill=(24, 25, 24))
d.ellipse([cx-9, cy-9, cx+9, cy+9], fill=(51, 53, 47), outline=(12, 13, 12))
for (ox, oy) in [(-a, -a), (a, -a), (-a, a), (a, a)]:
    text(d, ".", cx+ox, cy+oy, (86, 88, 78), size=16)
# SELECT / START em pilula inclinadas + alto-falante
for i, lab in enumerate(["SELECT", "START"]):
    px, py = 252 + i * 92, 262 - i * 10
    d.rounded_rectangle([px, py, px+72, py+22], 11, fill=(52, 54, 48),
                        outline=(12, 13, 12), width=2)
    text(d, lab, px+36, py+32, MUTED, size=9)
for i in range(6):
    sx = 282 + i * 14
    d.line([(sx, 336), (sx+16, 306)], fill=(13, 14, 13), width=6)
# botoes A/B redondos inclinados (sangue / ambar)
for (bx, by, lab, col, sub) in [(452, 268, "B", (196, 122, 30), "ANDAR"),
                                (532, 232, "A", (143, 29, 29), "ACAO")]:
    d.ellipse([bx-36, by-32, bx+36, by+40], fill=(20, 10, 8))
    d.ellipse([bx-36, by-36, bx+36, by+36], fill=col, outline=(12, 13, 12), width=3)
    d.ellipse([bx-24, by-30, bx+2, by-12], fill=(255, 220, 180))
    text(d, lab, bx, by+2, (255, 243, 223), size=26)
    text(d, sub, bx, by+50, MUTED, size=9)
save(img, "controle-celular.png", scale=2)

# ---- divisor + banner (SVG) ----
(ASSETS / "divisor.svg").write_text('''<svg xmlns="http://www.w3.org/2000/svg" width="960" height="48" viewBox="0 0 960 48">
<line x1="40" y1="24" x2="400" y2="24" stroke="#3a3c3a" stroke-width="2"/>
<line x1="560" y1="24" x2="920" y2="24" stroke="#3a3c3a" stroke-width="2"/>
<g transform="translate(480,24)">
<ellipse cx="0" cy="-2" rx="17" ry="16" fill="#e2dac4"/>
<rect x="-9" y="10" width="18" height="8" fill="#e2dac4"/>
<circle cx="-6" cy="-2" r="4.5" fill="#050607"/><circle cx="7" cy="-2" r="4.5" fill="#050607"/>
<circle cx="-6" cy="-2" r="1.8" fill="#e62a24"/><circle cx="7" cy="-2" r="1.8" fill="#e62a24"/>
<polygon points="-5,-19 5,-19 0,-34" fill="#f2a63e"/>
</g>
<circle cx="420" cy="24" r="4" fill="#69a8b0"/><circle cx="540" cy="24" r="4" fill="#69a8b0"/>
</svg>
''')
print("assets/divisor.svg")

candles = "".join(
    f'<g transform="translate({x},{y})"><rect x="-3" y="0" width="6" height="26" '
    f'fill="#848074"/><polygon points="-6,0 6,0 0,-20" fill="#f2a63e"/>'
    f'<circle cx="0" cy="-6" r="16" fill="#f2a63e" opacity="0.14"/></g>'
    for (x, y) in [(70, 330), (150, 356), (1050, 330), (1130, 356),
                   (250, 372), (950, 372)])
souls = "".join(
    f'<g transform="translate({x},{y})" opacity="0.9">'
    f'<ellipse cx="0" cy="0" rx="9" ry="14" fill="#69a8b0"/>'
    f'<ellipse cx="0" cy="5" rx="4.5" ry="7" fill="#e2dac4"/></g>'
    for (x, y) in [(330, 120), (880, 96), (420, 70), (790, 150), (600, 58)])
tombs = "".join(
    f'<g transform="translate({x},392)"><rect x="-26" y="-64" width="52" '
    f'height="64" rx="24" fill="#141616"/><path d="M0 -44 v18 M-9 -36 h18" '
    f'stroke="#7e7e76" stroke-width="3"/></g>'
    for x in (210, 420, 780, 990))
arches = "".join(
    f'<path d="M{x} 392 V150 Q{x+70} 70 {x+140} 150 V392" fill="none" '
    f'stroke="#171918" stroke-width="16"/>'
    for x in (30, 360, 690))
(ASSETS / "banner.svg").write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="420" viewBox="0 0 1200 420">
<defs>
<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#030404"/><stop offset="0.55" stop-color="#0b0d0c"/>
<stop offset="1" stop-color="#101511"/></linearGradient>
<radialGradient id="glow" cx="0.5" cy="0.42" r="0.55">
<stop offset="0" stop-color="#69a8b0" stop-opacity="0.20"/>
<stop offset="1" stop-color="#69a8b0" stop-opacity="0"/></radialGradient>
<linearGradient id="title" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#fff8e6"/><stop offset="0.55" stop-color="#e2dac4"/>
<stop offset="1" stop-color="#b8a888"/></linearGradient>
</defs>
<rect width="1200" height="420" fill="url(#sky)"/>
<rect width="1200" height="420" fill="url(#glow)"/>
<circle cx="1064" cy="74" r="42" fill="#c9c2aa"/>
<circle cx="1042" cy="60" r="38" fill="#070808"/>
{arches}
{souls}
{tombs}
<rect y="392" width="1200" height="28" fill="#111312"/>
<rect y="392" width="1200" height="3" fill="#69a8b0"/>
{candles}
<g transform="translate(196,238)">
<polygon points="-52,154 58,154 0,26" fill="#171c1a"/>
<polygon points="-52,154 58,154 0,26" fill="none" stroke="#3a3c3a" stroke-width="3"/>
<ellipse cx="0" cy="8" rx="46" ry="46" fill="#e2dac4"/>
<rect x="-26" y="42" width="52" height="24" fill="#e2dac4"/>
<path d="M-14 48 v14 M0 48 v14 M14 48 v14" stroke="#848074" stroke-width="4"/>
<circle cx="-18" cy="8" r="12" fill="#050607"/><circle cx="20" cy="8" r="12" fill="#050607"/>
<circle cx="-15" cy="8" r="4.5" fill="#e62a24"/><circle cx="23" cy="8" r="4.5" fill="#e62a24"/>
<polygon points="-4,26 6,26 1,38" fill="#050607"/>
<polygon points="-12,-40 12,-40 0,-86" fill="#f2a63e"/>
<circle cx="0" cy="-52" r="26" fill="#f2a63e" opacity="0.16"/>
</g>
<g transform="translate(1004,222)" opacity="0.95">
<ellipse cx="0" cy="0" rx="56" ry="64" fill="#31363a"/>
<rect x="-56" y="0" width="112" height="58" fill="#31363a"/>
<polygon points="-56,58 -28,58 -42,78" fill="#31363a"/>
<polygon points="-28,58 0,58 -14,78" fill="#31363a"/>
<polygon points="0,58 28,58 14,78" fill="#31363a"/>
<polygon points="28,58 56,58 42,78" fill="#31363a"/>
<circle cx="-24" cy="-12" r="9" fill="#050607"/><circle cx="24" cy="-12" r="9" fill="#050607"/>
<circle cx="-24" cy="-12" r="3.5" fill="#e62a24"/><circle cx="24" cy="-12" r="3.5" fill="#e62a24"/>
<ellipse cx="0" cy="16" rx="8" ry="13" fill="#050607"/>
<polygon points="-36,-66 -12,-66 -24,-106" fill="#c69a42"/>
<polygon points="-12,-66 12,-66 0,-116" fill="#c69a42"/>
<polygon points="12,-66 36,-66 24,-106" fill="#c69a42"/>
</g>
<text x="600" y="196" text-anchor="middle" font-family="Georgia, 'Times New Roman', serif"
 font-size="104" font-weight="bold" fill="url(#title)" letter-spacing="8">CRYPTBOUND</text>
<line x1="330" y1="226" x2="540" y2="226" stroke="#69a8b0" stroke-width="2"/>
<line x1="660" y1="226" x2="870" y2="226" stroke="#69a8b0" stroke-width="2"/>
<circle cx="600" cy="226" r="6" fill="#f2a63e"/>
<text x="600" y="272" text-anchor="middle" font-family="Georgia, serif" font-size="38"
 font-style="italic" fill="#69a8b0">Souls of the Hollow Crypt</text>
<text x="600" y="326" text-anchor="middle" font-family="monospace" font-size="22"
 fill="#b8b4a6">mundo aberto top-down para M5StickS3</text>
<text x="600" y="360" text-anchor="middle" font-family="monospace" font-size="17"
 fill="#7e7e76">64x40 tiles - 10 regioes - 3 capitulos - 14 almas - controle pelo celular</text>
</svg>
''')
print("assets/banner.svg")
