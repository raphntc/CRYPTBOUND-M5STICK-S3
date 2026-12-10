#!/usr/bin/env python3
"""Renderiza as imagens do README do CRYPTBOUND (v0.2, top-down).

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

BLACK = (8, 6, 14); BONE = (232, 224, 205); BONE_D = (150, 140, 125)
BLOOD = (178, 24, 32); EYE = (255, 60, 48); FLAME = (120, 220, 255)
FLAME2 = (255, 190, 80); GHOST = (170, 200, 230); MUTED = (140, 128, 150)
GOLD = (240, 200, 90); CLOAK = (52, 34, 82)
GRASS = (34, 52, 44); GRASS2 = (28, 44, 38)
FLOOR = (52, 42, 68); FLOOR2 = (46, 37, 60); PATH = (96, 78, 66)
WALL = (72, 58, 96); WALL_D = (40, 30, 58)
WATER = (24, 52, 96); WATER2 = (36, 76, 128)
TREE = (26, 70, 52); TREE2 = (36, 92, 64); TRUNK = (74, 50, 36)
PANEL = (14, 10, 24)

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
assert len(FLAMES) == 14 and len(KEYS) == 2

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
        base = WATER if alt else (20, 44, 84)
    d.rectangle([sx, sy, sx + 15, sy + 15], fill=base)
    if c == "," and h % 3 == 0:
        gx, gy = sx + 3 + h % 9, sy + 5 + (h >> 4) % 8
        d.line([(gx, gy), (gx, gy + 4)], fill=TREE2)
        d.line([(gx + 3, gy + 1), (gx + 3, gy + 4)], fill=TREE2)
    elif c == "." and h % 5 == 0:
        d.line([(sx + 3, sy + 11), (sx + 8, sy + 7)], fill=WALL_D)
    elif c == "+":
        d.ellipse([sx + 3 + h % 8, sy + 3 + (h >> 3) % 8,
                   sx + 5 + h % 8, sy + 5 + (h >> 3) % 8], fill=(122, 102, 86))
    elif c == "=":
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=(104, 74, 48))
        d.line([(sx, sy + 3), (sx + 15, sy + 3)], fill=(74, 50, 32))
        d.line([(sx, sy + 11), (sx + 15, sy + 11)], fill=(74, 50, 32))
    elif c == "~":
        d.line([(sx + 2, sy + 5), (sx + 8, sy + 5)], fill=WATER2)
        d.line([(sx + 7, sy + 11), (sx + 13, sy + 11)], fill=WATER2)
    elif c in "#f":
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=WALL_D)
        d.rectangle([sx, sy, sx + 15, sy + 10], fill=WALL)
        d.line([(sx, sy + 5), (sx + 15, sy + 5)], fill=WALL_D)
        d.line([(sx + (4 if alt else 11), sy), (sx + (4 if alt else 11), sy + 5)], fill=WALL_D)
        d.line([(sx, sy), (sx + 15, sy)], fill=(104, 86, 132))
    elif c == "A":
        d.rectangle([sx + 7, sy + 10, sx + 9, sy + 15], fill=TRUNK)
        d.ellipse([sx + 1, sy, sx + 15, sy + 14], fill=TREE)
        d.ellipse([sx + 1, sy + 1, sx + 9, sy + 9], fill=TREE2)
        d.ellipse([sx + 7, sy + 5, sx + 15, sy + 13], fill=TREE2)
    elif c == "t":
        d.ellipse([sx + 2, sy + 11, sx + 14, sy + 15], fill=(20, 32, 28))
        d.rounded_rectangle([sx + 3, sy + 2, sx + 13, sy + 14], 4, fill=(120, 114, 130))
        d.line([(sx + 8, sy + 5), (sx + 8, sy + 11)], fill=WALL_D)
        d.line([(sx + 6, sy + 7), (sx + 11, sy + 7)], fill=WALL_D)
    elif c == "B":
        d.rectangle([sx + 1, sy + 1, sx + 14, sy + 14], fill=(74, 50, 34))
        cols = [(150, 50, 50), (50, 90, 140), (60, 130, 80), (190, 150, 70)]
        for i in range(4):
            d.rectangle([sx + 3 + i * 3, sy + 3, sx + 4 + i * 3, sy + 7], fill=cols[(h + i) % 4])
            d.rectangle([sx + 3 + i * 3, sy + 9, sx + 4 + i * 3, sy + 13], fill=cols[(h + i + 2) % 4])
    elif c == "C":
        d.ellipse([sx + 3, sy + 10, sx + 13, sy + 14], fill=(30, 24, 44))
        d.rectangle([sx + 6, sy + 7, sx + 9, sy + 12], fill=BONE)
        d.polygon([(sx + 6, sy + 7), (sx + 10, sy + 7), (sx + 8, sy + 1)], fill=FLAME2)
    elif c == "P":
        d.ellipse([sx + 2, sy + 12, sx + 14, sy + 16], fill=WALL_D)
        d.rectangle([sx + 4, sy + 2, sx + 11, sy + 13], fill=(104, 92, 128))
        d.rectangle([sx + 3, sy + 1, sx + 12, sy + 3], fill=BONE_D)
        d.rectangle([sx + 3, sy + 12, sx + 12, sy + 14], fill=BONE_D)
    elif c == "^":
        for i in range(3):
            d.polygon([(sx + 1 + i * 5, sy + 14), (sx + 6 + i * 5, sy + 14),
                       (sx + 3 + i * 5, sy + 4)], fill=BONE_D)
    elif c == "o":
        d.rectangle([sx, sy, sx + 2, sy + 15], fill=WALL)
        d.rectangle([sx + 13, sy, sx + 15, sy + 15], fill=WALL)
        d.rectangle([sx, sy, sx + 15, sy + 2], fill=WALL)
    elif c in "DE":
        open_ = keys_open[0] if c == "D" else keys_open[1]
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=WALL_D)
        if open_:
            d.rectangle([sx + 3, sy, sx + 12, sy + 15], fill=FLOOR2)
        else:
            d.rectangle([sx + 2, sy + 1, sx + 13, sy + 15], fill=(58, 44, 78),
                        outline=BONE_D if c == "D" else GOLD)
            d.ellipse([sx + 6, sy + 6, sx + 10, sy + 10], fill=BLOOD)
    elif c == "@":
        d.rectangle([sx, sy, sx + 15, sy + 15], fill=(58, 44, 84), outline=GOLD)
        d.ellipse([sx + 4, sy + 3, sx + 12, sy + 13], fill=FLAME)
        d.ellipse([sx + 6, sy + 7, sx + 10, sy + 13], fill=BONE)

def draw_world(d, camx, camy, keys_open=(True, True)):
    for ty in range(camy // TILE - 1, (camy + H) // TILE + 2):
        for tx in range(camx // TILE - 1, (camx + W) // TILE + 2):
            draw_tile(d, tx, ty, tx * TILE - camx, ty * TILE - camy, keys_open)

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
    d.ellipse([x - 6, y - 1, x + 6, y + 3], fill=(14, 10, 24))
    sway = 1 if walking and bob else 0
    d.polygon([(x - 7 + sway, y + 1), (x + 7 - sway, y + 1), (x, y - 9 - bob)], fill=CLOAK)
    d.ellipse([x - 6, y - 10 - bob, x + 6, y - 2 - bob], fill=CLOAK)
    if direction == "up":
        d.ellipse([x - 7, y - 16 - bob, x + 7, y - 6 - bob], fill=(64, 44, 98))
    skull(d, x, y - 12 - bob, direction)

def ghost(d, x, y, guardian=False):
    y -= 6
    body = (96, 74, 138) if guardian else GHOST
    r = 11 if guardian else 8
    d.ellipse([x - r + 2, y + r + 2, x + r - 2, y + r + 6], fill=(14, 10, 24))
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

def npc(d, x, y, idx):
    robe = [(90, 60, 40), (40, 60, 90), (70, 44, 34)][idx]
    d.ellipse([x - 6, y - 1, x + 6, y + 3], fill=(14, 10, 24))
    d.polygon([(x - 7, y + 1), (x + 7, y + 1), (x, y - 8)], fill=robe)
    d.ellipse([x - 6, y - 9, x + 6, y - 1], fill=robe)
    skull(d, x, y - 11, "down", BONE_D, FLAME, False)
    if idx == 0:
        d.arc([x - 7, y - 17, x + 7, y - 7], 180, 360, fill=(150, 90, 60))
    elif idx == 1:
        d.rectangle([x + 5, y - 4, x + 11, y], fill=(120, 40, 40))
    else:
        d.line([(x + 6, y + 1), (x + 11, y - 8)], fill=BONE_D)
        d.rectangle([x + 8, y - 11, x + 13, y - 7], fill=(120, 120, 130))

def flame_soul(d, x, y):
    d.ellipse([x - 4, y + 4, x + 4, y + 7], fill=(14, 10, 24))
    d.ellipse([x - 4, y - 10, x + 4, y + 2], fill=FLAME)
    d.ellipse([x - 2, y - 5, x + 2, y + 1], fill=BONE)

def key_item(d, x, y, col=GOLD):
    d.ellipse([x - 5, y + 3, x + 5, y + 6], fill=(14, 10, 24))
    d.ellipse([x - 8, y - 8, x, y], outline=col, width=2)
    d.line([(x, y - 4), (x + 9, y - 4)], fill=col, width=2)
    d.line([(x + 6, y - 4), (x + 6, y)], fill=col, width=2)
    d.line([(x + 9, y - 4), (x + 9, y + 1)], fill=col, width=2)

def sign_post(d, x, y):
    d.rectangle([x - 1, y - 8, x + 1, y], fill=TRUNK)
    d.rounded_rectangle([x - 7, y - 15, x + 7, y - 7], 2, fill=(104, 74, 48))
    d.line([(x - 5, y - 12), (x + 5, y - 12)], fill=BONE)
    d.line([(x - 5, y - 9), (x + 2, y - 9)], fill=BONE_D)

def hud(d, title, souls, keys=1):
    d.rounded_rectangle([2, 2, 163, 15], 4, fill=PANEL)
    for i in range(3):
        d.ellipse([6 + i * 12, 5, 14 + i * 12, 13], fill=BLOOD)
    text(d, f"almas {souls}/14", 48, 9, FLAME, anchor="lm")
    if keys:
        text(d, "chaves 2" if keys == 2 else "chave 1", 108, 9, GOLD, anchor="lm")
    if title:
        d.rounded_rectangle([40, 18, 200, 31], 4, fill=PANEL)
        text(d, title, 120, 25, GOLD)

def scene(camx, camy, player, direction="down", souls=5, keys=1, title="",
          walking=False, bob=0, keys_open=(True, True), collected=()):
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
    for tx, ty in SIGNS:
        sign_post(d, tx * TILE + 8 - camx, ty * TILE + 14 - camy)
    ents = [(player[1], "vela", player)]
    ents += [(ty * TILE + 14, "npc", i) for i, (tx, ty) in enumerate(NPCS)]
    ents += [(ty * TILE + 8, "ghost", i) for i, (tx, ty) in enumerate(GHOSTS)]
    for _, kind, ref in sorted(ents, key=lambda e: e[0]):
        if kind == "vela":
            vela(d, ref[0] - camx, ref[1] - camy, direction, walking, bob)
        elif kind == "npc":
            tx, ty = NPCS[ref]
            npc(d, tx * TILE + 8 - camx, ty * TILE + 14 - camy, ref)
        else:
            tx, ty = GHOSTS[ref]
            ghost(d, tx * TILE + 8 - camx, ty * TILE + 8 - camy,
                  guardian=(ref == len(GHOSTS) - 1))
    hud(d, title, souls, keys)
    return img

def at(tx, ty):
    return (tx * TILE + 8, ty * TILE + 12)

def cam_for(tx, ty):
    return (tx * TILE + 8 - W // 2, ty * TILE + 8 - H // 2)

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
cx, cy = cam_for(57, 20)
save(scene(cx, cy, at(56, 20), "right", 10, 2, "Trono do Guardiao",
           keys_open=(True, True)), "guardiao.png")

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

# ---- menu / capitulos / cutscenes / final ----
img = Image.new("RGB", (W, H), BLACK); d = ImageDraw.Draw(img)
draw_world(d, 60, 250)
vela(d, 52, 96, "right"); ghost(d, 204, 72)
flame_soul(d, 168, 104); flame_soul(d, 88, 66)
text(d, "CRYPTBOUND", 121, 25, BLACK, size=22)
text(d, "CRYPTBOUND", 120, 24, size=22)
text(d, "Souls of the Hollow Crypt", 120, 42, FLAME)
d.rounded_rectangle([62, 52, 178, 128], 7, fill=PANEL, outline=(70, 56, 96))
for i, it in enumerate(["Continuar", "Novo jogo", "Capitulos", "Som: ON",
                        "WiFi controle: ON"]):
    y = 62 + i * 14
    if i == 0:
        d.rounded_rectangle([68, y - 7, 172, y + 7], 4, fill=(70, 20, 30))
    text(d, it, 120, y, BONE if i == 0 else MUTED)
text(d, "Celular: rede CRYPTBOUND-CTRL", 120, 130)
save(img, "menu.png")

img = Image.new("RGB", (W, H), BLACK); d = ImageDraw.Draw(img)
draw_world(d, 20, 250)
d.rounded_rectangle([16, 12, 224, 116], 8, fill=PANEL, outline=(70, 56, 96))
text(d, "Capitulos", 120, 28, size=14)
for i, t in enumerate(["Capitulo 1 - O Despertar",
                       "Capitulo 2 - Alem da Porta de Pedra",
                       "Capitulo 3 - O Guardiao [trancado]"]):
    y = 56 + i * 22
    if i == 0:
        d.rounded_rectangle([24, y - 9, 216, y + 9], 5, fill=(70, 20, 30))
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

# ---- minimapa do jogo + mapa do mundo inteiro ----
def minimap_col(c):
    return {"#": WALL, "f": WALL, ",": GRASS, "+": PATH, "~": WATER,
            "=": (104, 74, 48), "A": TREE, "D": BLOOD, "E": BLOOD,
            "@": GOLD}.get(c, FLOOR)

img = Image.new("RGB", (W, H), (12, 9, 22)); d = ImageDraw.Draw(img)
text(d, "Mapa do Mundo - Cripta", 120, 8)
for ty in range(40):
    for tx in range(64):
        d.rectangle([24 + tx * 3, 14 + ty * 3, 26 + tx * 3, 16 + ty * 3],
                    fill=minimap_col(tile_at(tx, ty)))
for i, (tx, ty) in enumerate(FLAMES):
    if i >= 5:
        d.ellipse([24 + tx * 3, 14 + ty * 3, 26 + tx * 3, 16 + ty * 3], fill=FLAME)
for tx, ty in KEYS:
    d.ellipse([23 + tx * 3, 13 + ty * 3, 27 + tx * 3, 17 + ty * 3], fill=GOLD)
d.ellipse([24 + 33 * 3 - 1, 14 + 20 * 3 - 1, 24 + 33 * 3 + 3, 14 + 20 * 3 + 3],
          fill=EYE)
text(d, "Praca das Velas - almas 5/14 - BtnA volta", 120, 130, GOLD)
save(img, "mapa.png")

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
    img = Image.new("RGB", (480, 300), (12, 9, 22)); d = ImageDraw.Draw(img)
    text(d, title, 240, 24, size=17)
    for i, (label, sub, fn) in enumerate(cards):
        cx, cy = 16 + (i % 3) * 156, 48 + (i // 3) * 126
        d.rounded_rectangle([cx, cy, cx + 144, cy + 116], 10,
                            fill=(24, 18, 42), outline=(70, 56, 96))
        tile = Image.new("RGB", (56, 56), (24, 18, 42))
        fn(ImageDraw.Draw(tile))
        img.paste(tile.resize((96, 96), Image.NEAREST), (cx + 24, cy + 2))
        text(d, label, cx + 72, cy + 100, GOLD, size=10)
        text(d, sub, cx + 72, cy + 112, MUTED, size=8)
    save(img, name, scale=2)

sheet("Personagens da cripta (visao de cima)", [
    ("VELA", "frente / costas / perfil",
     lambda td: (vela(td, 14, 40, "down"), vela(td, 28, 40, "up"),
                 vela(td, 42, 40, "right"))),
    ("FANTASMA", "vagueia e persegue", lambda td: ghost(td, 28, 34)),
    ("GUARDIAO", "do Silencio", lambda td: ghost(td, 28, 36, True)),
    ("VELA ANCIA", "no Salao das Velas", lambda td: npc(td, 28, 40, 0)),
    ("BIBLIOTECARIO", "na Biblioteca Morta", lambda td: npc(td, 28, 40, 1)),
    ("FERREIRO", "de Ossos, na Antecamara", lambda td: npc(td, 28, 40, 2)),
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
    return fn

sheet("Itens e segredos", [
    ("CHAMA DA ALMA", "14 escondidas", item_tile("alma")),
    ("CHAVE DE PEDRA", "no Tumulo Secreto", item_tile("chave-pedra")),
    ("CHAVE DO SILENCIO", "no Santuario", item_tile("chave-silencio")),
    ("PORTA TRANCADA", "pede a chave certa", item_tile("porta")),
    ("ALTAR DO TRONO", "leve 8+ almas", item_tile("altar")),
    ("ESPINHOS", "nao pise!", item_tile("espinhos")),
], "itens.png")

# ---- controle pelo celular (mockup fiel ao gamepad web) ----
img = Image.new("RGB", (480, 300), (10, 8, 20)); d = ImageDraw.Draw(img)
d.rounded_rectangle([70, 14, 410, 286], 26, fill=(16, 12, 34),
                    outline=(90, 76, 120), width=3)
text(d, "CRYPTBOUND", 240, 44, size=19)
text(d, "Souls of the Hollow Crypt - controle", 240, 66, FLAME, size=10)
text(d, "rede Wi-Fi: CRYPTBOUND-CTRL", 240, 84, MUTED, size=9)
for (bx, by, lab) in [(150, 108, "^"), (104, 146, "<"),
                      (196, 146, ">"), (150, 184, "v")]:
    d.rounded_rectangle([bx, by, bx + 40, by + 34], 9, fill=(52, 40, 66),
                        outline=FLAME, width=2)
    text(d, lab, bx + 20, by + 17, size=14)
for (bx, by, lab, col) in [(292, 158, "B", FLAME), (352, 128, "A", FLAME2)]:
    d.ellipse([bx, by, bx + 52, by + 52], fill=(52, 40, 66), outline=col, width=3)
    text(d, lab, bx + 26, by + 26, size=18)
d.rounded_rectangle([176, 232, 304, 258], 9, fill=(52, 40, 66),
                    outline=FLAME, width=2)
text(d, "START / MAPA", 240, 245, size=11)
text(d, "direcional explora - A interage/ataca - B anda", 240, 274, MUTED, size=9)
save(img, "controle-celular.png", scale=2)

# ---- divisor + banner (SVG) ----
(ASSETS / "divisor.svg").write_text('''<svg xmlns="http://www.w3.org/2000/svg" width="960" height="48" viewBox="0 0 960 48">
<line x1="40" y1="24" x2="400" y2="24" stroke="#46385e" stroke-width="2"/>
<line x1="560" y1="24" x2="920" y2="24" stroke="#46385e" stroke-width="2"/>
<g transform="translate(480,24)">
<ellipse cx="0" cy="-2" rx="17" ry="16" fill="#e8e0cd"/>
<rect x="-9" y="10" width="18" height="8" fill="#e8e0cd"/>
<circle cx="-6" cy="-2" r="4.5" fill="#08060e"/><circle cx="7" cy="-2" r="4.5" fill="#08060e"/>
<circle cx="-6" cy="-2" r="1.8" fill="#ff3c30"/><circle cx="7" cy="-2" r="1.8" fill="#ff3c30"/>
<polygon points="-5,-19 5,-19 0,-34" fill="#ffbe50"/>
</g>
<circle cx="420" cy="24" r="4" fill="#78dcff"/><circle cx="540" cy="24" r="4" fill="#78dcff"/>
</svg>
''')
print("assets/divisor.svg")

candles = "".join(
    f'<g transform="translate({x},{y})"><rect x="-3" y="0" width="6" height="26" '
    f'fill="#968c7d"/><polygon points="-6,0 6,0 0,-20" fill="#ffbe50"/>'
    f'<circle cx="0" cy="-6" r="16" fill="#ffbe50" opacity="0.14"/></g>'
    for (x, y) in [(70, 330), (150, 356), (1050, 330), (1130, 356),
                   (250, 372), (950, 372)])
souls = "".join(
    f'<g transform="translate({x},{y})" opacity="0.9">'
    f'<ellipse cx="0" cy="0" rx="9" ry="14" fill="#78dcff"/>'
    f'<ellipse cx="0" cy="5" rx="4.5" ry="7" fill="#e8e0cd"/></g>'
    for (x, y) in [(330, 120), (880, 96), (420, 70), (790, 150), (600, 58)])
tombs = "".join(
    f'<g transform="translate({x},392)"><rect x="-26" y="-64" width="52" '
    f'height="64" rx="24" fill="#1c1830"/><path d="M0 -44 v18 M-9 -36 h18" '
    f'stroke="#8c8096" stroke-width="3"/></g>'
    for x in (210, 420, 780, 990))
arches = "".join(
    f'<path d="M{x} 392 V150 Q{x+70} 70 {x+140} 150 V392" fill="none" '
    f'stroke="#241c3e" stroke-width="16"/>'
    for x in (30, 360, 690))
(ASSETS / "banner.svg").write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="420" viewBox="0 0 1200 420">
<defs>
<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#0a0818"/><stop offset="0.55" stop-color="#1c1232"/>
<stop offset="1" stop-color="#341c40"/></linearGradient>
<radialGradient id="glow" cx="0.5" cy="0.42" r="0.55">
<stop offset="0" stop-color="#78dcff" stop-opacity="0.20"/>
<stop offset="1" stop-color="#78dcff" stop-opacity="0"/></radialGradient>
<linearGradient id="title" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#fff8e6"/><stop offset="0.55" stop-color="#e8e0cd"/>
<stop offset="1" stop-color="#b8a888"/></linearGradient>
</defs>
<rect width="1200" height="420" fill="url(#sky)"/>
<rect width="1200" height="420" fill="url(#glow)"/>
<circle cx="1064" cy="74" r="42" fill="#dcd6be"/>
<circle cx="1042" cy="60" r="38" fill="#100c22"/>
{arches}
{souls}
{tombs}
<rect y="392" width="1200" height="28" fill="#2c203e"/>
<rect y="392" width="1200" height="3" fill="#78dcff"/>
{candles}
<g transform="translate(196,238)">
<polygon points="-52,154 58,154 0,26" fill="#342252"/>
<polygon points="-52,154 58,154 0,26" fill="none" stroke="#46385e" stroke-width="3"/>
<ellipse cx="0" cy="8" rx="46" ry="46" fill="#e8e0cd"/>
<rect x="-26" y="42" width="52" height="24" fill="#e8e0cd"/>
<path d="M-14 48 v14 M0 48 v14 M14 48 v14" stroke="#968c7d" stroke-width="4"/>
<circle cx="-18" cy="8" r="12" fill="#08060e"/><circle cx="20" cy="8" r="12" fill="#08060e"/>
<circle cx="-15" cy="8" r="4.5" fill="#ff3c30"/><circle cx="23" cy="8" r="4.5" fill="#ff3c30"/>
<polygon points="-4,26 6,26 1,38" fill="#08060e"/>
<polygon points="-12,-40 12,-40 0,-86" fill="#ffbe50"/>
<circle cx="0" cy="-52" r="26" fill="#ffbe50" opacity="0.16"/>
</g>
<g transform="translate(1004,222)" opacity="0.95">
<ellipse cx="0" cy="0" rx="56" ry="64" fill="#5a448a"/>
<rect x="-56" y="0" width="112" height="58" fill="#5a448a"/>
<polygon points="-56,58 -28,58 -42,78" fill="#5a448a"/>
<polygon points="-28,58 0,58 -14,78" fill="#5a448a"/>
<polygon points="0,58 28,58 14,78" fill="#5a448a"/>
<polygon points="28,58 56,58 42,78" fill="#5a448a"/>
<circle cx="-24" cy="-12" r="9" fill="#08060e"/><circle cx="24" cy="-12" r="9" fill="#08060e"/>
<circle cx="-24" cy="-12" r="3.5" fill="#ff3c30"/><circle cx="24" cy="-12" r="3.5" fill="#ff3c30"/>
<ellipse cx="0" cy="16" rx="8" ry="13" fill="#08060e"/>
<polygon points="-36,-66 -12,-66 -24,-106" fill="#f0c85a"/>
<polygon points="-12,-66 12,-66 0,-116" fill="#f0c85a"/>
<polygon points="12,-66 36,-66 24,-106" fill="#f0c85a"/>
</g>
<text x="600" y="196" text-anchor="middle" font-family="Georgia, 'Times New Roman', serif"
 font-size="104" font-weight="bold" fill="url(#title)" letter-spacing="8">CRYPTBOUND</text>
<line x1="330" y1="226" x2="540" y2="226" stroke="#78dcff" stroke-width="2"/>
<line x1="660" y1="226" x2="870" y2="226" stroke="#78dcff" stroke-width="2"/>
<circle cx="600" cy="226" r="6" fill="#ffbe50"/>
<text x="600" y="272" text-anchor="middle" font-family="Georgia, serif" font-size="38"
 font-style="italic" fill="#78dcff">Souls of the Hollow Crypt</text>
<text x="600" y="326" text-anchor="middle" font-family="monospace" font-size="22"
 fill="#c9bdd6">mundo aberto top-down para M5StickS3</text>
<text x="600" y="360" text-anchor="middle" font-family="monospace" font-size="17"
 fill="#8c8096">64x40 tiles - 10 regioes - 3 capitulos - 14 almas - controle pelo celular</text>
</svg>
''')
print("assets/banner.svg")
