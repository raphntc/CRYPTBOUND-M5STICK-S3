#!/usr/bin/env python3
"""Renderiza as imagens do README do CRYPTBOUND.

Espelha a paleta e o desenho por codigo do firmware
(cryptbound/cryptbound.ino) em 240x135, ampliado 2x com
nearest-neighbor. Nao e foto do aparelho: e o mesmo desenho
que o jogo faz na tela, reproduzido fora do hardware.
"""
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
ASSETS.mkdir(exist_ok=True)
W, H, S = 240, 135, 2

BLACK = (8, 6, 14); BONE = (232, 224, 205); BONE_D = (150, 140, 125)
BLOOD = (178, 24, 32); EYE = (255, 60, 48); FLAME = (120, 220, 255)
FLAME2 = (255, 190, 80); GHOST = (170, 200, 230); MUTED = (140, 128, 150)
GOLD = (240, 200, 90); CLOAK = (52, 34, 82)

def font(size):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()

def canvas():
    return Image.new("RGB", (W, H), BLACK)

def bg(d, top, bot, ground, accent, cam=0):
    for y in range(116):
        t = y / 116
        col = tuple(int(top[i] * (1 - t) + bot[i] * t) for i in range(3))
        d.line([(0, y), (W, y)], fill=col)
    for x in range(-(cam // 2 % 48), W, 48):
        d.line([(x, 18), (x, 116)], fill=(0, 0, 0))
    d.line([(0, 44), (W, 44)], fill=(0, 0, 0))
    d.line([(0, 82), (W, 82)], fill=(0, 0, 0))
    for i in range(3):
        tx = (i * 160 + 60 - int(cam * 0.7)) % 480 - 60
        if -10 < tx < W + 10:
            d.rectangle([tx - 1, 40, tx + 1, 50], fill=BONE_D)
            d.polygon([(tx - 3, 40), (tx + 4, 40), (tx, 30)], fill=FLAME2)
    for i in range(-1, 4):
        tx = i * 90 - int(cam * 0.4) % 90 + 30
        d.rounded_rectangle([tx, 92, tx + 15, 116], 7, fill=(28, 24, 42))
        d.line([(tx + 7, 98), (tx + 7, 105)], fill=MUTED)
        d.line([(tx + 4, 101), (tx + 11, 101)], fill=MUTED)
    d.rectangle([0, 116, W, H], fill=ground)
    d.line([(0, 116), (W, 116)], fill=accent)

Z1 = ((16, 12, 34), (38, 24, 54), (52, 40, 66), FLAME)
Z2 = ((26, 10, 22), (58, 22, 38), (66, 36, 44), FLAME2)
Z3 = ((8, 8, 20), (30, 14, 34), (40, 30, 52), EYE)

def vela(d, x, y, bob=0):
    d.polygon([(x - 7, y + 16), (x + 8, y + 16), (x, y + 3)], fill=CLOAK)
    d.ellipse([x - 7, y - 5 - bob, x + 7, y + 9 - bob], fill=BONE)
    d.rectangle([x - 4, y + 6 - bob, x + 4, y + 10 - bob], fill=BONE)
    for i in range(3):
        d.line([(x - 2 + i * 2, y + 7 - bob), (x - 2 + i * 2, y + 10 - bob)], fill=BONE_D)
    for ex in (x - 1, x + 5):
        d.ellipse([ex - 2, y - bob, ex + 2, y + 4 - bob], fill=BLACK)
        d.point((ex, y + 2 - bob), fill=EYE)
    d.polygon([(x - 2, y - 6 - bob), (x + 2, y - 6 - bob), (x, y - 12 - bob)], fill=FLAME2)

def ghost(d, x, y, guardian=False):
    body = (96, 74, 138) if guardian else GHOST
    r = 14 if guardian else 9
    d.ellipse([x - r, y - r - 2, x + r, y + r + 2], fill=body)
    d.rectangle([x - r, y, x + r, y + r], fill=body)
    for i in range(4):
        d.polygon([(x - r + i * r // 2, y + r), (x - r + (i + 1) * r // 2, y + r),
                   (x - r + i * r // 4 + r // 4, y + r + 5)], fill=body)
    for ex in (x - r // 2, x + r // 2):
        d.ellipse([ex - 2, y - 4, ex + 2, y], fill=BLACK)
        if guardian:
            d.point((ex, y - 2), fill=EYE)
    d.ellipse([x - 2, y + 2, x + 2, y + 7], fill=BLACK)
    if guardian:
        for cx in (x - 6, x, x + 6):
            d.polygon([(cx - 3, y - r - 2), (cx + 3, y - r - 2),
                       (cx, y - r - 11)], fill=GOLD)

def flame(d, x, y):
    d.ellipse([x - 4, y - 6, x + 4, y + 6], fill=FLAME)
    d.ellipse([x - 2, y - 1, x + 2, y + 5], fill=BONE)

def npc(d, x, y, robe):
    d.polygon([(x - 8, y + 16), (x + 8, y + 16), (x, y + 2)], fill=robe)
    d.ellipse([x - 6, y - 6, x + 6, y + 6], fill=BONE_D)
    d.point((x - 2, y), fill=FLAME); d.point((x + 2, y), fill=FLAME)

def text(d, s, x, y, col=BONE, size=8, anchor="mm"):
    d.text((x, y), s, font=font(size), fill=col, anchor=anchor)

def save(img, name):
    img.resize((W * S, H * S), Image.NEAREST).save(ASSETS / name)
    print("assets/" + name)

# --- Menu ---
img = canvas(); d = ImageDraw.Draw(img)
bg(d, *Z1, cam=60); vela(d, 46, 88); ghost(d, 200, 62)
flame(d, 160, 92); flame(d, 84, 70)
text(d, "CRYPTBOUND", 120, 28, size=22)
text(d, "Souls of the Hollow Crypt", 120, 48, MUTED)
for i, it in enumerate(["Continuar", "Novo jogo", "Capitulos", "Som: ON", "WiFi controle: ON"]):
    y = 64 + i * 14
    if i == 0:
        d.rounded_rectangle([68, y - 7, 172, y + 7], 4, fill=(70, 20, 30))
    text(d, it, 120, y, BONE if i == 0 else MUTED)
save(img, "menu.png")

# --- Dialogo (cutscene cap. 1) ---
img = canvas(); d = ImageDraw.Draw(img)
bg(d, *Z1); vela(d, 48, 88); ghost(d, 194, 70); flame(d, 120, 84)
text(d, "Capitulo 1 - O Despertar", 120, 16, GOLD)
d.rounded_rectangle([12, 94, 228, 130], 6, fill=(14, 10, 24), outline=FLAME)
text(d, "VELA: As almas da cripta", 120, 108)
text(d, "BtnA >", 216, 124, MUTED)
save(img, "dialogo.png")

# --- Gameplay zona 1 (Salao das Velas) ---
def gameplay(cam, px, py, zone, ghost_x, guardian=False, altar=False):
    img = canvas(); d = ImageDraw.Draw(img)
    bg(d, *zone, cam=cam)
    for (x, y, w) in [(150, 90, 64), (260, 70, 64), (216, 46, 64), (370, 88, 64)]:
        sx = x - cam
        d.rounded_rectangle([sx, y, sx + w, y + 6], 3, fill=zone[2])
        d.line([(sx, y), (sx + w, y)], fill=zone[3])
    for x in range(300 - cam, 340 - cam, 8):
        d.polygon([(x, 116), (x + 8, 116), (x + 4, 105)], fill=BONE_D)
    flame(d, 402 - cam, 74)
    npc(d, 120 - cam, 100, (90, 60, 40))
    ghost(d, ghost_x - cam, 96 if not guardian else 92, guardian)
    if altar:
        sx = 430 - cam
        d.rectangle([sx - 16, 90, sx + 16, 116], fill=(40, 30, 58), outline=GOLD)
        flame(d, sx, 76)
        text(d, "altar: 8/8 almas", sx, 58, GOLD)
    vela(d, px - cam, py, bob=(px // 8) % 2)
    for i in range(3):
        d.ellipse([6 + i * 13, 6, 14 + i * 13, 14], fill=BLOOD)
    text(d, "almas 5/14", 54, 10, FLAME, anchor="lm")
    text(d, "Salao das Velas", 120, 22, GOLD)
    return img

save(gameplay(90, 190, 100, Z1, 380), "gameplay.png")
save(gameplay(240, 330, 100, Z3, 400, guardian=True, altar=True), "guardiao.png")

# --- Mapa ---
img = Image.new("RGB", (W, H), (12, 9, 22)); d = ImageDraw.Draw(img)
text(d, "Mapa da Cripta", 120, 16, size=13)
rooms = [(0,1),(1,1),(1,0),(2,1),(3,1),(3,0),(4,1),(4,0),(5,1),(6,1)]
for i, (gx, gy) in enumerate(rooms):
    x, y = 18 + gx * 30, 40 + gy * 34
    visited = i <= 4
    here = i == 1
    fill = (110, 30, 40) if here else (52, 42, 72) if visited else (26, 22, 40)
    d.rounded_rectangle([x, y, x + 26, y + 26], 4, fill=fill,
                        outline=EYE if here else MUTED)
    text(d, str(i + 1) if visited else "?", x + 13, y + 13,
         BONE if visited else MUTED)
    if here:
        flame(d, x + 13, y - 6)
text(d, "Voce esta: Salao das Velas", 120, 116, GOLD)
text(d, "almas 5/14   chaves 1/2   BtnA volta", 120, 128, MUTED)
save(img, "mapa.png")

# --- GIF: Vela atravessando o salao, pulando o fantasma ---
frames = []
for f in range(36):
    px = 120 + f * 7
    jump = max(0.0, math.sin((f - 16) / 9 * math.pi)) if 16 <= f <= 25 else 0
    py = 100 - int(jump * 34)
    cam = max(0, min(240, px - 90))
    fr = gameplay(cam, px, py, Z1, 380 - (f % 12))
    frames.append(fr.resize((W * S, H * S), Image.NEAREST))
frames[0].save(ASSETS / "gameplay.gif", save_all=True,
               append_images=frames[1:], duration=90, loop=0)
print("assets/gameplay.gif")

# --- Banner SVG ---
(ASSETS / "banner.svg").write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="960" height="300" viewBox="0 0 960 300">
<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#100c22"/><stop offset="1" stop-color="#2a1836"/>
</linearGradient></defs>
<rect width="960" height="300" fill="url(#g)"/>
<circle cx="830" cy="60" r="34" fill="#dcd6be"/><circle cx="812" cy="48" r="30" fill="#14102a"/>
<g fill="#1c1830">{''.join(f'<rect x="{40+i*120}" y="210" width="46" height="90" rx="20"/>' for i in range(8))}</g>
<rect y="262" width="960" height="38" fill="#342842"/><rect y="262" width="960" height="3" fill="#78dcff"/>
<g transform="translate(150,150)">
<polygon points="-34,112 38,112 0,18" fill="#342252"/>
<ellipse cx="0" cy="6" rx="34" ry="34" fill="#e8e0cd"/>
<rect x="-19" y="30" width="38" height="18" fill="#e8e0cd"/>
<circle cx="-13" cy="6" r="9" fill="#08060e"/><circle cx="15" cy="6" r="9" fill="#08060e"/>
<circle cx="-11" cy="6" r="3.5" fill="#ff3c30"/><circle cx="17" cy="6" r="3.5" fill="#ff3c30"/>
<polygon points="-9,-30 9,-30 0,-62" fill="#ffbe50"/>
</g>
<g transform="translate(790,150)" opacity="0.92">
<ellipse cx="0" cy="0" rx="42" ry="48" fill="#5a448a"/>
<rect x="-42" y="0" width="84" height="42" fill="#5a448a"/>
<circle cx="-18" cy="-8" r="7" fill="#08060e"/><circle cx="18" cy="-8" r="7" fill="#08060e"/>
<circle cx="-18" cy="-8" r="2.5" fill="#ff3c30"/><circle cx="18" cy="-8" r="2.5" fill="#ff3c30"/>
<polygon points="-26,-52 -8,-52 -17,-82" fill="#f0c85a"/>
<polygon points="-9,-52 9,-52 0,-90" fill="#f0c85a"/>
<polygon points="8,-52 26,-52 17,-82" fill="#f0c85a"/>
</g>
<text x="480" y="128" text-anchor="middle" font-family="monospace" font-size="84"
 font-weight="bold" fill="#e8e0cd" letter-spacing="6">CRYPTBOUND</text>
<text x="480" y="172" text-anchor="middle" font-family="monospace" font-size="30"
 fill="#78dcff">Souls of the Hollow Crypt</text>
<text x="480" y="216" text-anchor="middle" font-family="monospace" font-size="20"
 fill="#8c8096">jogo 2D de historia e exploracao para M5StickS3</text>
</svg>
''')
print("assets/banner.svg")

# =====================================================================
# Galeria estendida: salas, personagens, itens, mapa completo,
# controle pelo celular, cutscenes e banner cinematografico.
# Tudo espelha paleta/bonecos do firmware; nada e foto do aparelho.
# =====================================================================

def save_big(img, name, scale=2):
    img.resize((img.width * scale, img.height * scale),
               Image.NEAREST).save(ASSETS / name)
    print("assets/" + name)

def key_draw(d, x, y, col=GOLD):
    d.ellipse([x - 4, y - 4, x + 4, y + 4], outline=col, width=2)
    d.line([(x + 4, y), (x + 15, y)], fill=col, width=2)
    d.line([(x + 11, y), (x + 11, y + 5)], fill=col, width=2)
    d.line([(x + 15, y), (x + 15, y + 6)], fill=col, width=2)

def door_draw(d, x, locked, accent):
    d.rounded_rectangle([x, 64, x + 32, 116], 13, fill=(22, 16, 36),
                        outline=BLOOD if locked else accent)
    d.ellipse([x + 13, 83, x + 19, 89], fill=BLOOD if locked else GOLD)
    if locked:
        d.line([(x + 8, 94), (x + 24, 94)], fill=BLOOD, width=2)
        d.line([(x + 8, 78), (x + 24, 78)], fill=BLOOD, width=2)

def hud(d, title, souls, keys=0):
    for i in range(3):
        d.ellipse([6 + i * 13, 6, 14 + i * 13, 14], fill=BLOOD)
    text(d, f"almas {souls}/14", 54, 10, FLAME, anchor="lm")
    if keys:
        text(d, "chaves 2" if keys == 2 else "chave 1", 128, 10, GOLD, anchor="lm")
    text(d, title, 120, 22, GOLD)

def room_shot(name, zone, title, souls, keys=0, npc_robe=None, npc_kind=None,
              key=False, ghost_x=None, guardian=False, altar=False,
              door=None, flames_at=((196, 74),), plats=((140, 90, 64), (30, 70, 56)),
              spikes=False, cam=40):
    img = canvas(); d = ImageDraw.Draw(img)
    bg(d, *zone, cam=cam)
    for (x, y, w) in plats:
        d.rounded_rectangle([x, y, x + w, y + 6], 3, fill=zone[2])
        d.line([(x, y), (x + w, y)], fill=zone[3])
    if spikes:
        for x in range(168, 208, 8):
            d.polygon([(x, 116), (x + 8, 116), (x + 4, 105)], fill=BONE_D)
    if door is not None:
        door_draw(d, 196, door, zone[3])
    for (x, y) in flames_at:
        flame(d, x, y)
    if key:
        key_draw(d, 168, 92)
    if npc_robe is not None:
        npc(d, 150, 100, npc_robe)
        if npc_kind == "livro":
            d.rectangle([155, 108, 163, 114], fill=(120, 40, 40))
            d.line([(156, 110), (162, 110)], fill=BONE)
        elif npc_kind == "martelo":
            d.line([(156, 114), (162, 104)], fill=BONE_D)
            d.rectangle([159, 100, 166, 105], fill=(120, 120, 130))
        elif npc_kind == "chale":
            d.arc([143, 88, 157, 102], 180, 360, fill=(150, 90, 60))
    if ghost_x is not None:
        ghost(d, ghost_x, 92 if guardian else 96, guardian)
    if altar:
        d.rectangle([176, 90, 208, 116], fill=(40, 30, 58), outline=GOLD)
        flame(d, 192, 76)
        text(d, "altar: 8/8 almas", 192, 58, GOLD)
    vela(d, 64, 100, bob=1)
    hud(d, title, souls, keys)
    save(img, name)

# Salas de cada zona (nomes/cores iguais aos do firmware)
room_shot("sala-entrada.png", Z1, "Entrada da Cripta", 0,
          flames_at=((150, 74),), plats=((120, 90, 64),), cam=0)
room_shot("sala-tumulo.png", ((10, 10, 26), (30, 20, 44), (44, 34, 58), GOLD),
          "Tumulo Secreto", 2, key=True, flames_at=((96, 58),),
          plats=((80, 74, 64), (150, 90, 64)), cam=20)
room_shot("sala-porta.png", Z1, "Porta de Pedra", 3, keys=1, door=True,
          ghost_x=150, flames_at=((110, 74),), cam=80)
room_shot("sala-biblioteca.png", ((14, 16, 30), (34, 30, 52), (48, 42, 62), FLAME),
          "Biblioteca Morta", 6, keys=1, npc_robe=(40, 60, 90),
          npc_kind="livro", flames_at=((96, 58), (196, 74)), cam=30)
room_shot("sala-poco.png", ((10, 14, 28), (28, 30, 52), (42, 44, 64), FLAME),
          "Poco das Almas", 7, keys=1, ghost_x=150, spikes=True,
          flames_at=((110, 58),), cam=60)
room_shot("sala-santuario.png", ((22, 14, 30), (52, 30, 50), (62, 42, 60), GOLD),
          "Santuario", 8, keys=1, key=True,
          flames_at=((90, 58), (196, 74)), cam=10)
room_shot("sala-antecamara.png", Z3, "Antecamara", 9, keys=2,
          npc_robe=(70, 44, 34), npc_kind="martelo", door=False,
          flames_at=((104, 74),), cam=90)

# Cutscenes dos capitulos 2 e 3 + final (falas reais do firmware)
def cutscene(name, title, line, zone, guardian=False, outro=False):
    img = canvas(); d = ImageDraw.Draw(img)
    bg(d, *zone, cam=0)
    if outro:
        for (x, y) in [(60, 60), (96, 44), (132, 56), (168, 40), (198, 62)]:
            flame(d, x, y)
    vela(d, 48, 88)
    ghost(d, 194, 76 if guardian else 70, guardian)
    flame(d, 120, 84)
    text(d, title, 120, 16, GOLD)
    d.rounded_rectangle([12, 94, 228, 130], 6, fill=(14, 10, 24),
                        outline=zone[3])
    text(d, line, 120, 108)
    text(d, "BtnA >", 216, 124, MUTED)
    save(img, name)

cutscene("cutscene-cap2.png", "Capitulo 2 - Corredor das Velas",
         "VELA: O corredor das velas.", Z2)
cutscene("cutscene-cap3.png", "Capitulo 3 - O Guardiao",
         "GUARDIAO: Quem ousa acender", Z3, guardian=True)
cutscene("final.png", "Final", "VELA: Boa noite, Guardiao.", Z3, outro=True)

# Tela de capitulos
img = canvas(); d = ImageDraw.Draw(img)
bg(d, *Z1, cam=0)
text(d, "Capitulos", 120, 22, size=14)
for i, t in enumerate(["Capitulo 1 - O Despertar",
                       "Capitulo 2 - Corredor das Velas",
                       "Capitulo 3 - O Guardiao [trancado]"]):
    y = 54 + i * 24
    if i == 0:
        d.rounded_rectangle([24, y - 10, 216, y + 10], 5, fill=(70, 20, 30))
    text(d, t, 120, y, BONE if i == 0 else MUTED)
text(d, "BtnB troca   BtnA joga", 120, 130, MUTED)
save(img, "capitulos.png")

# --- Ficha de personagens (480x270, sprites ampliados) ---
def sprite_tile(draw_fn):
    tile = Image.new("RGB", (56, 56), (24, 18, 42))
    td = ImageDraw.Draw(tile)
    draw_fn(td)
    return tile.resize((96, 96), Image.NEAREST)

chars = [
    ("VELA", "a caveirinha", lambda td: vela(td, 28, 32)),
    ("FANTASMA", "faminto", lambda td: ghost(td, 28, 28)),
    ("GUARDIAO", "do Silencio", lambda td: ghost(td, 28, 30, True)),
    ("VELA ANCIA", "dicas do salao",
     lambda td: (npc(td, 28, 32, (90, 60, 40)),
                 td.arc([21, 20, 35, 34], 180, 360, fill=(150, 90, 60)))),
    ("BIBLIOTECARIO", "guarda o Poco",
     lambda td: (npc(td, 28, 32, (40, 60, 90)),
                 td.rectangle([33, 40, 41, 46], fill=(120, 40, 40)))),
    ("FERREIRO", "de Ossos",
     lambda td: (npc(td, 28, 32, (70, 44, 34)),
                 td.line([(34, 46), (40, 36)], fill=BONE_D),
                 td.rectangle([37, 32, 44, 37], fill=(120, 120, 130)))),
]
img = Image.new("RGB", (480, 300), (12, 9, 22)); d = ImageDraw.Draw(img)
text(d, "Personagens da cripta", 240, 24, size=17)
for i, (name, sub, fn) in enumerate(chars):
    cx, cy = 16 + (i % 3) * 156, 48 + (i // 3) * 126
    d.rounded_rectangle([cx, cy, cx + 144, cy + 116], 10,
                        fill=(24, 18, 42), outline=(70, 56, 96))
    img.paste(sprite_tile(fn), (cx + 24, cy + 2))
    text(d, name, cx + 72, cy + 100, GOLD, size=10)
    text(d, sub, cx + 72, cy + 112, MUTED, size=8)
save_big(img, "personagens.png", scale=2)

# --- Ficha de itens ---
def item_tile(kind):
    tile = Image.new("RGB", (56, 56), (24, 18, 42))
    td = ImageDraw.Draw(tile)
    if kind == "alma":
        flame(td, 28, 28)
    elif kind == "chave-pedra":
        key_draw(td, 18, 28, BONE_D)
    elif kind == "chave-silencio":
        key_draw(td, 18, 28, GOLD)
    elif kind == "porta":
        td.rounded_rectangle([14, 6, 42, 52], 12, fill=(22, 16, 36),
                             outline=BLOOD)
        td.ellipse([25, 25, 31, 31], fill=BLOOD)
        td.line([(20, 38), (36, 38)], fill=BLOOD, width=2)
    elif kind == "altar":
        td.rectangle([12, 32, 44, 52], fill=(40, 30, 58), outline=GOLD)
        flame(td, 28, 20)
    elif kind == "espinhos":
        for x in range(8, 48, 8):
            td.polygon([(x, 50), (x + 8, 50), (x + 4, 34)], fill=BONE_D)
    return tile.resize((96, 96), Image.NEAREST)

items = [("alma", "CHAMA DA ALMA", "14 escondidas"),
         ("chave-pedra", "CHAVE DE PEDRA", "no Tumulo Secreto"),
         ("chave-silencio", "CHAVE DO SILENCIO", "no Santuario"),
         ("porta", "PORTA TRANCADA", "pede a chave certa"),
         ("altar", "ALTAR DO TRONO", "leve 8+ almas"),
         ("espinhos", "ESPINHOS", "nao pise!")]
img = Image.new("RGB", (480, 300), (12, 9, 22)); d = ImageDraw.Draw(img)
text(d, "Itens e segredos", 240, 24, size=17)
for i, (kind, name, sub) in enumerate(items):
    cx, cy = 16 + (i % 3) * 156, 48 + (i // 3) * 126
    d.rounded_rectangle([cx, cy, cx + 144, cy + 116], 10,
                        fill=(24, 18, 42), outline=(70, 56, 96))
    img.paste(item_tile(kind), (cx + 24, cy + 2))
    text(d, name, cx + 72, cy + 100, GOLD, size=9)
    text(d, sub, cx + 72, cy + 112, MUTED, size=8)
save_big(img, "itens.png", scale=2)

# --- Mapa completo com nomes (480x270) ---
img = Image.new("RGB", (480, 270), (12, 9, 22)); d = ImageDraw.Draw(img)
text(d, "Mapa da Cripta - 10 salas, 3 capitulos", 240, 26, size=16)
room_names = ["Entrada", "Salao das\nVelas", "Tumulo\nSecreto",
              "Porta de\nPedra", "Corredor\ndas Velas", "Biblioteca\nMorta",
              "Poco das\nAlmas", "Santuario", "Antecamara", "Trono do\nGuardiao"]
room_pos = [(0,1),(1,1),(1,0),(2,1),(3,1),(3,0),(4,1),(4,0),(5,1),(6,1)]
room_zone = [0,0,0,0,1,1,1,1,2,2]
zone_col = [(52,42,72),(72,36,48),(64,28,44)]
for i, (gx, gy) in enumerate(room_pos):
    x, y = 22 + gx * 64, 56 + gy * 84
    d.rounded_rectangle([x, y, x + 58, y + 66], 8,
                        fill=zone_col[room_zone[i]], outline=MUTED)
    for j, ln in enumerate(room_names[i].split("\n")):
        text(d, ln, x + 29, y + 24 + j * 13, BONE, size=9)
    text(d, str(i + 1), x + 29, y + 10, GOLD, size=9)
    if i in (2, 7):
        key_draw(d, x + 20, y + 56)
    if i == 9:
        flame(d, x + 29, y + 54)
for (a, b) in [(0,1),(1,3),(3,4),(4,6),(6,8),(8,9)]:
    ax, ay = 22 + room_pos[a][0] * 64 + 58, 56 + room_pos[a][1] * 84 + 33
    bx = 22 + room_pos[b][0] * 64
    d.line([(ax, ay), (bx, ay)], fill=FLAME, width=2)
for (a, b) in [(1,2),(4,5),(6,7)]:
    ax = 22 + room_pos[a][0] * 64 + 29
    ay = 56 + room_pos[a][1] * 84
    by = 56 + room_pos[b][1] * 84 + 66
    d.line([(ax, ay), (ax, by)], fill=FLAME, width=2)
text(d, "Cap.1 O Despertar      Cap.2 Corredor das Velas      Cap.3 O Guardiao",
     240, 244, MUTED, size=10)
text(d, "chave nas salas 3 e 8 - portas trancadas nas salas 4 e 9 - altar na sala 10",
     240, 260, GOLD, size=9)
save_big(img, "mapa-completo.png", scale=2)

# --- Controle pelo celular (mockup fiel ao gamepad web) ---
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
    d.ellipse([bx, by, bx + 52, by + 52], fill=(52, 40, 66),
              outline=col, width=3)
    text(d, lab, bx + 26, by + 26, size=18)
d.rounded_rectangle([176, 232, 304, 258], 9, fill=(52, 40, 66),
                    outline=FLAME, width=2)
text(d, "START / MAPA", 240, 245, size=11)
text(d, "A pula - B anda - direcional move a Vela", 240, 274, MUTED, size=9)
save_big(img, "controle-celular.png", scale=2)

# --- Divisor elegante (SVG) ---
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

# --- Banner cinematografico (substitui o anterior) ---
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
 fill="#c9bdd6">jogo 2D de historia e exploracao para M5StickS3</text>
<text x="600" y="360" text-anchor="middle" font-family="monospace" font-size="17"
 fill="#8c8096">10 salas - 3 capitulos - 14 almas - controle pelo celular</text>
</svg>
''')
print("assets/banner.svg (cinematografico)")
