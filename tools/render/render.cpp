// ============================================================
//  Renderizador das imagens do README do CRYPTBOUND.
//
//  Compila o PROPRIO cryptbound.ino no PC com a LovyanGFX de verdade
//  (a do M5GFX) desenhando em memoria, monta cada tela mexendo no
//  estado do jogo e grava os quadros 240x135 em PPM. Assim as imagens
//  saem do mesmo codigo de desenho do firmware (tiles, bonecos, HUD,
//  fonte), sem copia a mao. Nao e foto do aparelho.
//
//  Quem chama: scripts/gen_media.py (modo "media") e
//              scripts/gen_video.py (modo "video").
//    render media <pasta>   telas, cartas das fichas e o mundo inteiro
//    render video <pasta>   quadros do loading -> menu a 24 fps
// ============================================================
#define CB_RENDER 1
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "M5Unified.h"
#include "Preferences.h"
#include "WiFi.h"

unsigned long g_fakeMs = 1000;
std::vector<TextOverflow> g_textOverflows;
long g_drawCalls = 0;
std::map<std::string, double> g_nvs;
FakeM5 M5;
FakeWiFi WiFi;

#include "../../cryptbound/cryptbound.ino"

static std::string g_out;

static void dump(lgfx::LGFX_Sprite& sp, const std::string& name) {
  std::string path = g_out + "/" + name + ".ppm";
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) { std::perror(path.c_str()); std::exit(1); }
  int w = sp.width(), h = sp.height();
  std::fprintf(f, "P6\n%d %d\n255\n", w, h);
  std::vector<unsigned char> row((size_t)w * 3);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      uint16_t c = sp.readPixel(x, y);
      int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
      row[x * 3 + 0] = (unsigned char)((r << 3) | (r >> 2));
      row[x * 3 + 1] = (unsigned char)((g << 2) | (g >> 4));
      row[x * 3 + 2] = (unsigned char)((b << 3) | (b >> 2));
    }
    std::fwrite(row.data(), 1, row.size(), f);
  }
  std::fclose(f);
}
static void shot(const std::string& name) { dump(canvas, name); }

static uint32_t firstN(int n) { return n >= 32 ? 0xFFFFFFFFu : ((1u << n) - 1); }

// estado de jogo "limpo" numa posicao, com a camera ja parada nela
static void play(float tx, float ty, Dir dir, int souls, uint8_t keys) {
  resetProgress();
  resetGhosts();
  flamesMask = firstN(souls);
  keysMask = keys;
  unlockedZone = keys == 3 ? 2 : keys;
  maxLives = 3; lives = 3; hasBoot = false;
  px = tx * TILE + 8; py = ty * TILE + 12;
  facing = dir;
  curRegion = regionAt(px, py);
  curZone = zoneAt(px, py);
  visitedMask = curRegion >= 0 ? (1u << curRegion) : 0;
  camX = px - SCR_W / 2; camY = py - SCR_H / 2;
  clampCam();
  walkingNow = false;
  toastUntil = 0; hurtUntil = 0; shakeUntil = 0; swingUntil = 0; novaUntil = 0;
  for (int i = 0; i < MAX_PART; i++) parts[i].life = 0;
  state = ST_PLAY;
  lastInputMs = g_fakeMs;   // ninguem parado: a Vela so danca quando pedimos
  partyMode = false; catPets = 0;
  gfxp = &canvas;
}
static void toastNow(const char* msg) {
  showToast(msg);
  toastUntil = millis() + 100000;
}

// ---- telas ----
struct RegionShot { const char* file; float tx, ty; Dir dir; int souls; uint8_t keys; };
static const RegionShot REGION_SHOTS[] = {
  {"regiao-cemiterio",  6, 24, DIR_RIGHT, 1, 0},
  {"regiao-tumulo",     7, 6,  DIR_UP,    2, 0},
  {"regiao-bosque",    17, 7,  DIR_UP,    3, 0},
  {"regiao-salao",     16, 24, DIR_UP,    3, 0},
  {"regiao-biblioteca", 29, 9, DIR_UP,    6, 1},
  {"regiao-praca",     33, 20, DIR_RIGHT, 6, 1},
  {"regiao-poco",      34, 31, DIR_DOWN,  7, 1},
  {"regiao-santuario", 40, 7,  DIR_UP,    8, 1},
  {"regiao-antecamara", 50, 21, DIR_RIGHT, 9, 3},
  {"regiao-trono",     57, 22, DIR_RIGHT, 10, 3},
  {"regiao-catacumbas", 4, 43, DIR_LEFT,  7, 1},
  {"regiao-ossuario",  45, 43, DIR_RIGHT, 8, 1},
};

static void renderRegions() {
  for (const RegionShot& r : REGION_SHOTS) {
    g_fakeMs = 50000;
    play(r.tx, r.ty, r.dir, r.souls, r.keys);
    toastNow(curRegion >= 0 ? REGIONS[curRegion].name : "Cripta");
    drawPlay();
    shot(r.file);
  }
}

static void renderGameplay() {
  // praca, andando
  g_fakeMs = 61000;
  play(33, 20, DIR_RIGHT, 6, 1);
  walkingNow = true;
  toastNow("Praca das Velas");
  drawPlay();
  shot("gameplay");

  // luta com o Guardiao: aura da investida, 1 fantasma de sangue,
  // barra de vida 2/3 e a vela do trono como ponto de renascer
  g_fakeMs = 72000;
  play(55, 22, DIR_RIGHT, 10, 3);
  maxLives = 4; lives = 3; hasBoot = true; chestsMask = 3;
  Ghost& g = ghosts[GUARDIAN];
  g.x = 58 * TILE + 8; g.y = 21 * TILE + 8;
  g.mode = GM_WINDUP; g.hp = 2;
  Ghost& s = ghosts[GUARDIAN + 1];
  s.alive = true; s.x = 58 * TILE + 8 - 30; s.y = 23 * TILE + 8;
  cpCandleTx = 61; cpCandleTy = 19; cpX = 60 * TILE; cpY = 19 * TILE;
  camX = 57 * TILE + 8 - SCR_W / 2; camY = 21 * TILE + 8 - SCR_H / 2; clampCam();
  toastNow("O Guardiao chama os mortos!");
  drawPlay();
  shot("guardiao");

  // bau aberto no Bosque Secreto
  g_fakeMs = 83000;
  play(20, 9, DIR_UP, 4, 0);
  maxLives = 4; lives = 4; chestsMask = 1;
  camX = 18 * TILE + 8 - SCR_W / 2; camY = 8 * TILE + 8 - SCR_H / 2; clampCam();
  toastNow(CHESTS[0].msg);
  drawPlay();
  shot("bau");

  // memoria do Sineiro: a leitura abre na hora em que a Vela pega
  g_fakeMs = 94000;
  play(12, 33.4f, DIR_DOWN, 5, 0);
  openDialog(PAGES[0].title, PAGES[0].lines, 4, C_BONE_D, -2);
  dialogLine = 1;
  pagesMask = 1;
  drawPlay(); drawCurrentDialog();
  shot("memoria");

  // alavanca das catacumbas puxada: o portao do atalho sobe
  g_fakeMs = 105000;
  play(2, 43, DIR_LEFT, 7, 1);
  gateOpen = true;
  openScriptDialog(SC_LEVER, C_BONE_D);
  drawPlay(); drawCurrentDialog();
  shot("alavanca");

  // Eco no Ossuario
  g_fakeMs = 116000;
  play(46, 43, DIR_RIGHT, 8, 1);
  openDialog(NPCS[4].name, npcLines(4), 4, C_FLAME, 8);
  drawPlay(); drawCurrentDialog();
  shot("eco");
}

// segredos (easter eggs)
static void renderEggs() {
  // Fuligem acordado na Biblioteca
  g_fakeMs = 130000;
  play(32, 3, DIR_RIGHT, 6, 1);
  catPets = 4;
  toastNow("Fuligem ronrona... 4/9");
  camX = 31 * TILE - SCR_W / 2; camY = 4 * TILE - SCR_H / 2; clampCam();
  drawPlay();
  shot("segredo-gato");
  // patinho no Poco, Vela na ponte
  g_fakeMs = 141000;
  play(30, 31.6f, DIR_UP, 7, 1);
  eggsMask = 1u << EGG_CAT;
  toastNow("Segredo 2/7: QUACK. Ele te julga.");
  drawPlay();
  shot("segredo-patinho");
  // lapide falante no Cemiterio
  g_fakeMs = 152000;
  play(5.4f, 22.1f, DIR_LEFT, 2, 0);
  camY -= 10; clampCam();
  openDialog(TOMBS[0].title, TOMBS[0].lines, 4, C_BONE_D, -4);
  dialogLine = 0;
  drawPlay(); drawCurrentDialog();
  shot("segredo-lapide");
  // modo festa: no menu e na praca
  resetProgress();
  partyMode = true;
  g_fakeMs = 163000;
  state = ST_MENU; stateMs = g_fakeMs - 3600; menuSel = 0;
  drawMenu();
  shot("segredo-festa-menu");
  g_fakeMs = 174000;
  play(33, 20, DIR_RIGHT, 6, 1);
  partyMode = true;
  ghosts[2].x = 31 * TILE; ghosts[2].y = 21 * TILE;
  ghosts[3].x = 37 * TILE; ghosts[3].y = 19 * TILE + 4;
  drawPlay();
  shot("segredo-festa");
  partyMode = false;
  // a Vela dancando sozinha no Salao das Velas
  g_fakeMs = 185000;
  play(16, 19, DIR_DOWN, 3, 0);
  lastInputMs = g_fakeMs - DANCE_AFTER_MS - 5000;
  drawPlay();
  shot("segredo-danca");
}

static void renderGif() {
  // Vela atravessando a praca (leste, depois norte)
  int f = 0;
  char name[32];
  for (int i = 0; i < 34; i++, f++) {
    float tx = i < 20 ? 26 + i * 0.45f : 35;
    float ty = i < 20 ? 20 : 20 - (i - 19) * 0.45f;
    g_fakeMs = 200000 + f * 110;
    play(tx, ty, i < 20 ? DIR_RIGHT : DIR_UP, 6, 1);
    walkingNow = true;
    drawPlay();
    std::snprintf(name, sizeof(name), "gif_%03d", f);
    shot(name);
  }
}

static void renderMenus() {
  resetProgress();
  g_fakeMs = 300000;
  state = ST_MENU; stateMs = g_fakeMs - 3600; menuSel = 0;
  drawMenu();
  shot("menu");
  drawHelp();
  shot("ajuda");
  unlockedZone = 1; chapterSel = 0;
  g_fakeMs = 310000;
  drawChapters();
  shot("capitulos");
  // loading de boot
  unsigned long t0 = 400000;
  g_fakeMs = t0;
  beginLoading(true, ST_MENU, "CRYPTBOUND");
  g_fakeMs = t0 + 5600; drawLoading(); shot("loading");
  char name[32];
  for (int t = 0, f = 0; t <= 7200; t += 300, f++) {
    g_fakeMs = t0 + t; drawLoading();
    std::snprintf(name, sizeof(name), "loading_%03d", f);
    shot(name);
  }
}

static void renderCutscenes() {
  struct C { const char* file; const Script* sc; uint8_t line; uint8_t zone; bool outro; };
  const C list[] = {
    {"prologo",            &SC_PROLOGUE,   2, 0, false},
    {"prologo-sino",       &SC_PROLOGUE,   4, 0, false},
    {"dialogo",            &INTRO[0],      0, 0, false},
    {"cutscene-cap2",      &INTRO[1],      0, 1, false},
    {"cutscene-cap3",      &INTRO[2],      0, 2, false},
    {"final",              &SC_OUTRO,      0, 2, true},
    {"final-verdadeiro",   &SC_OUTRO_TRUE, 0, 2, true},
    {"epilogo",            &SC_EPILOGUE,   3, 2, true},
  };
  for (const C& c : list) {
    resetProgress();
    g_fakeMs = 500000;
    curZone = c.zone;
    finishedTrue = c.sc != &SC_OUTRO;
    startCutscene(c.sc, c.outro);
    cutPrologue = c.sc == &SC_PROLOGUE;
    cutLine = c.line;
    stateMs = g_fakeMs - 2000;
    gfxp = &canvas;
    drawCutscene();
    shot(c.file);
  }
}

static void renderMapDiary() {
  // meio do jogo: capitulo 2, 6 regioes vistas, Vela na praca
  g_fakeMs = 600000;
  play(33, 20, DIR_RIGHT, 0, 1);
  flamesMask = 0;
  const int got[] = {0, 1, 3, 5, 7};
  for (int i : got) flamesMask |= 1u << i;
  const char* seen[] = {"Cemiterio", "Tumulo Secreto", "Salao das Velas",
                        "Praca das Velas", "Biblioteca Morta", "Poco das Almas"};
  visitedMask = 0;
  for (const char* n : seen)
    for (int r = 0; r < N_REGIONS; r++)
      if (!std::strcmp(REGIONS[r].name, n)) visitedMask |= 1u << r;
  chestsMask = 1; maxLives = 4; lives = 4;
  pagesMask = 0x3;
  cpCandleTx = 13; cpCandleTy = 16; cpX = 13 * TILE + 8; cpY = 17 * TILE + 8;
  deaths = 2; playSeconds = 23 * 60 + 41;
  curZone = 1;
  drawMap();
  shot("mapa");
  // mapa la embaixo, nas catacumbas (rolou sozinho)
  px = 6 * TILE + 8; py = 43 * TILE + 8;
  curRegion = regionAt(px, py);
  visitedMask |= 1u << curRegion;
  drawMap();
  shot("mapa-catacumbas");
  px = 33 * TILE + 8; py = 20 * TILE + 12; curRegion = regionAt(px, py);
  drawDiary();
  shot("diario");
  pagesMask = 0x0B;  // 3 memorias lidas
  pageView = 3;
  drawPages();
  shot("memorias");
}

// mundo inteiro com os tiles de verdade (64x48 tiles = 1024x768)
static void renderWorld() {
  lgfx::LGFX_Sprite big;
  big.setColorDepth(16);
  if (!big.createSprite(MAP_W * TILE, MAP_H * TILE)) { std::puts("sem RAM"); std::exit(1); }
  resetProgress();
  resetGhosts();
  g_fakeMs = 700000;
  gfxp = &big;
  for (int ty = 0; ty < MAP_H; ty++)
    for (int tx = 0; tx < MAP_W; tx++) drawTile(tx, ty, tx * TILE, ty * TILE);
  for (int i = 0; i < TOTAL_FLAMES; i++)
    drawFlameSoul(FLAMES[i].tx * TILE + 8, FLAMES[i].ty * TILE + 10, i * 1.7f);
  for (int k = 0; k < 2; k++) drawKeyItem(KEY_TILE[k][0] * TILE + 8, KEY_TILE[k][1] * TILE + 10, k);
  for (int i = 0; i < N_CHESTS; i++) drawChest(CHESTS[i].tx * TILE + 8, CHESTS[i].ty * TILE + 13, false);
  for (int i = 0; i < N_PAGES; i++) drawPageItem(PAGES[i].tx * TILE + 8, PAGES[i].ty * TILE + 10, (float)i);
  for (int i = 0; i < N_SIGNS; i++) drawSignPost(SIGNS[i].tx * TILE + 8, SIGNS[i].ty * TILE + 14);
  for (int i = 0; i < N_NPCS; i++) drawNpcTop(NPCS[i].tx * TILE + 8, NPCS[i].ty * TILE + 14, (uint8_t)i);
  for (int i = 0; i <= GUARDIAN; i++)
    drawGhostTop((int)ghosts[i].x, (int)ghosts[i].y, ghosts[i].guardian, i * 2.1f);
  drawVela(ZONE_SPAWN[0][0] * TILE + 8, ZONE_SPAWN[0][1] * TILE + 12, DIR_RIGHT, false, false);
  // nome das regioes, no canto de cada uma
  big.setTextSize(1);
  big.setTextDatum(top_left);
  for (int r = 0; r < N_REGIONS; r++) {
    int x = REGIONS[r].x0 * TILE + 3, y = REGIONS[r].y0 * TILE + 3;
    if (r == 3) y = 31 * TILE + 3;              // Cemiterio: embaixo
    if (r == 7) y = 13 * TILE + 3;              // Praca: no gramado
    if (r == 9) y = 13 * TILE + 3;              // Antecamara
    if (r == 6) { x = 22 * TILE + 3; y = 37 * TILE + 3; }
    int w = big.textWidth(REGIONS[r].name);
    big.fillRoundRect(x - 2, y - 2, w + 5, 12, 3, RGB565(6, 7, 8));
    big.setTextColor(C_GOLD);
    big.drawString(REGIONS[r].name, x, y);
  }
  dump(big, "mundo-completo");
  gfxp = &canvas;
}

// cartas das fichas: 56x56 com fundo do cartao
static lgfx::LGFX_Sprite* g_card = nullptr;
static void cardBegin() {
  g_card->fillScreen(RGB565(16, 18, 18));
  gfxp = g_card;
}
static void cardTiles(int tx, int ty) {  // tile + vizinhos em volta
  for (int dy = -1; dy <= 1; dy++)
    for (int dx = -1; dx <= 1; dx++)
      drawTile(tx + dx, ty + dy, 4 + (dx + 1) * 16, 4 + (dy + 1) * 16);
}
static void renderCards() {
  lgfx::LGFX_Sprite card;
  card.setColorDepth(16);
  card.createSprite(56, 56);
  g_card = &card;
  resetProgress();
  resetGhosts();
  g_fakeMs = 800000;
  struct K { const char* name; void (*fn)(); };
  const K cards[] = {
    {"vela", [] { drawVela(12, 46, DIR_DOWN, false, false); drawVela(28, 46, DIR_UP, false, false);
                  drawVela(44, 46, DIR_RIGHT, false, false); }},
    {"vela-andando", [] { g_fakeMs = 800110; drawVela(18, 46, DIR_RIGHT, true, false);
                          g_fakeMs = 800330; drawVela(38, 46, DIR_LEFT, true, false); g_fakeMs = 800000; }},
    {"fantasma", [] { drawGhostTop(28, 42, false, 0.0f, 0, 1); }},
    {"guardiao", [] { drawGhostTop(28, 44, true, 0.0f); }},
    {"investida", [] { drawGhostTop(28, 44, true, 0.0f, 1); }},
    {"atordoado", [] { drawGhostTop(28, 46, true, 0.0f, 2); }},
    {"sangue", [] { drawGhostTop(28, 42, false, 1.0f, 3, -1); }},
    {"ancia", [] { drawNpcTop(26, 48, 0); }},
    {"bibliotecario", [] { drawNpcTop(28, 48, 1); }},
    {"ferreiro", [] { drawNpcTop(24, 48, 2); }},
    {"coveiro", [] { drawNpcTop(30, 48, 3); }},
    {"eco", [] { drawNpcTop(26, 46, 4); }},
    {"alma", [] { drawFlameSoul(28, 38, 0.0f); }},
    {"chave-pedra", [] { drawKeyItem(26, 36, 0); }},
    {"chave-silencio", [] { drawKeyItem(26, 36, 1); }},
    {"memoria", [] { drawPageItem(28, 36, 0.0f); }},
    {"gato", [] { drawCat(30, 38, true); }},
    {"patinho", [] { gfx.fillRect(4, 20, 48, 28, C_WATER); drawDuck(28, 34); }},
    {"porta", [] { keysMask = 0; cardTiles(21, 20); }},
    {"altar", [] { cardTiles(60, 20); }},
    {"espinhos", [] { cardTiles(8, 19); }},
    {"bau", [] { drawChest(28, 40, false); }},
    {"coracao", [] { drawHeart(22, 30, true); drawHeart(34, 30, false); }},
    {"vela-acesa", [] { cardTiles(13, 16); gfx.drawCircle(28, 25, 10, RGB565(120, 82, 30)); }},
    {"alavanca", [] { gateOpen = false; cardTiles(1, 43); }},
    {"portao", [] { gateOpen = false; cardTiles(10, 39); }},
    {"tumulos", [] { cardTiles(6, 32); }},
    {"catacumba", [] { cardTiles(2, 41); }},
    {"estatua", [] { cardTiles(44, 42); }},
  };
  for (const K& k : cards) {
    cardBegin();
    k.fn();
    dump(card, std::string("card_") + k.name);
  }
  gfxp = &canvas;
  g_card = nullptr;
}

// ---- video: loading de boot (7,2 s) -> menu (11 s), 24 fps ----
static void renderVideo() {
  const int FPS = 24;
  const float LOAD_S = 7.2f, MENU_S = 11.0f;
  const struct { float t; uint8_t sel; } NAV[] = {{2, 1}, {4, 2}, {6, 3}, {8, 2}};
  int n = (int)((LOAD_S + MENU_S) * FPS);
  unsigned long t0 = 1000000;
  resetProgress();
  gfxp = &canvas;
  g_fakeMs = t0;
  beginLoading(true, ST_MENU, "CRYPTBOUND");
  char name[32];
  for (int i = 0; i < n; i++) {
    float t = (float)i / FPS;
    g_fakeMs = t0 + (unsigned long)(t * 1000);
    if (t < LOAD_S) {
      drawLoading();
    } else {
      float mt = t - LOAD_S;
      if (state != ST_MENU) { state = ST_MENU; stateMs = g_fakeMs; }
      menuSel = 0;
      for (auto& nv : NAV) if (mt >= nv.t) menuSel = nv.sel;
      drawMenu();
    }
    std::snprintf(name, sizeof(name), "v_%04d", i);
    shot(name);
  }
}

int main(int argc, char** argv) {
  if (argc < 3) { std::fprintf(stderr, "uso: render media|video <pasta>\n"); return 2; }
  g_out = argv[2];
  setup();   // cria o framebuffer como no aparelho
  gfxp = &canvas;
  std::string mode = argv[1];
  if (mode == "video") {
    renderVideo();
  } else {
    renderRegions();
    renderGameplay();
    renderEggs();
    renderGif();
    renderMenus();
    renderCutscenes();
    renderMapDiary();
    renderWorld();
    renderCards();
  }
  return 0;
}
