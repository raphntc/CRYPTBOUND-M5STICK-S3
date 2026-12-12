// ============================================================
//  Testes de logica do CRYPTBOUND fora do hardware.
//  Compila o proprio cryptbound.ino com stubs das bibliotecas
//  (tests/stubs) e verifica mapa, alcancabilidade, save, trilha,
//  combate, Guardiao, baus, checkpoints, controle web e textos
//  que vazariam da tela. Nao substitui teste no aparelho.
//
//    g++ -std=c++17 -I tests/stubs tests/test_logic.cpp -o t && ./t
// ============================================================
#include <cstdio>
#include <map>
#include <queue>
#include <set>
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

#include "../cryptbound/cryptbound.ino"

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...)                                              \
  do {                                                                \
    if (cond) { g_pass++; }                                           \
    else { g_fail++; std::printf("  FALHOU %s:%d: ", __FILE__, __LINE__); \
           std::printf(__VA_ARGS__); std::printf("\n"); }             \
  } while (0)

static bool walkable(int tx, int ty, uint8_t keys, bool gate = false) {
  uint8_t saved = keysMask;
  bool savedGate = gateOpen;
  keysMask = keys;
  gateOpen = gate;
  bool ok = !tileSolid(tileAt(tx, ty));
  keysMask = saved;
  gateOpen = savedGate;
  return ok;
}

// BFS por tiles a partir de um ponto, com um conjunto de chaves; com
// portal = true, pisar numa fenda 'Q' leva a outra (v0.7.0)
static std::set<std::pair<int, int>> reach(int sx, int sy, uint8_t keys,
                                           bool gate = false, bool portal = true) {
  std::set<std::pair<int, int>> seen;
  std::queue<std::pair<int, int>> q;
  q.push({sx, sy});
  seen.insert({sx, sy});
  const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!q.empty()) {
    auto [x, y] = q.front();
    q.pop();
    for (auto& d : D) {
      int nx = x + d[0], ny = y + d[1];
      if (!walkable(nx, ny, keys, gate) || seen.count({nx, ny})) continue;
      seen.insert({nx, ny});
      q.push({nx, ny});
      if (portal && tileAt(nx, ny) == 'Q')
        for (auto& pt : PORTAL_TILE)
          if (!seen.count({pt[0], pt[1]})) {
            seen.insert({pt[0], pt[1]});
            q.push({pt[0], pt[1]});
          }
    }
  }
  return seen;
}

// tile andavel vizinho (o item pode ficar num tile andavel ou colado)
static bool touchable(const std::set<std::pair<int, int>>& r, int tx, int ty) {
  if (r.count({tx, ty})) return true;
  return r.count({tx + 1, ty}) || r.count({tx - 1, ty}) ||
         r.count({tx, ty + 1}) || r.count({tx, ty - 1});
}

static void resetAll() {
  g_nvs.clear();
  resetProgress();
  volumeLvl = 2;
  applyVolume();
  lives = maxLives;
  resetGhosts();
  state = ST_PLAY;
  hurtUntil = 0;
  toastUntil = 0;
  lastInputMs = g_fakeMs;   // ninguem "parado" (senao a Vela danca)
}

static void testMap() {
  std::printf("[mapa]\n");
  const std::string valid = "#.,+AtBCP^~=ofDE@bwxkSTLGQ";
  for (int y = 0; y < MAP_H; y++) {
    CHECK((int)std::strlen(WORLD[y]) == MAP_W, "linha %d tem %zu colunas", y,
          std::strlen(WORLD[y]));
    for (int x = 0; x < MAP_W; x++) {
      char c = WORLD[y][x];
      CHECK(valid.find(c) != std::string::npos, "char invalido '%c' em %d,%d", c, x, y);
      if (x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1)
        CHECK(c == '#' || c == 'T', "borda aberta em %d,%d", x, y);
    }
  }
  // todo tile andavel pertence a uma regiao (curRegion/nevoa do mapa)
  int orphan = 0;
  for (int y = 0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++)
      if (walkable(x, y, 3, true) && regionAt(x * TILE + 8, y * TILE + 8) < 0 &&
          !std::strchr("DEGo", WORLD[y][x]))  // portas e arcos ficam na divisa
        orphan++;
  CHECK(orphan == 0, "%d tiles andaveis fora de qualquer regiao", orphan);
}

static void testPlacement() {
  std::printf("[posicoes]\n");
  for (int i = 0; i < TOTAL_FLAMES; i++)
    CHECK(walkable(FLAMES[i].tx, FLAMES[i].ty, 3), "chama %d em tile solido", i);
  for (int k = 0; k < 2; k++)
    CHECK(walkable(KEY_TILE[k][0], KEY_TILE[k][1], 3), "chave %d em tile solido", k);
  for (int i = 0; i < N_CHESTS; i++)
    CHECK(walkable(CHESTS[i].tx, CHESTS[i].ty, 3), "bau %d em tile solido", i);
  for (int i = 0; i <= GUARDIAN; i++)
    CHECK(boxFree(GHOST_HOME[i][0] * TILE + 8, GHOST_HOME[i][1] * TILE + 8),
          "fantasma %d nasce dentro de parede", i);
  for (int z = 0; z < N_ZONES; z++) {
    CHECK(boxFree(ZONE_SPAWN[z][0] * TILE + 8, ZONE_SPAWN[z][1] * TILE + 8),
          "spawn do capitulo %d bloqueado", z);
    CHECK(zoneAt(ZONE_SPAWN[z][0] * TILE + 8, ZONE_SPAWN[z][1] * TILE + 8) == z,
          "spawn %d fora do capitulo", z);
  }
  for (int i = 0; i < N_NPCS; i++)
    CHECK(walkable(NPCS[i].tx, NPCS[i].ty, 3), "NPC %d em tile solido", i);
  for (int i = 0; i < N_SIGNS; i++)
    CHECK(walkable(SIGNS[i].tx, SIGNS[i].ty, 3), "placa %d em tile solido", i);
  for (int i = 0; i < N_PAGES; i++) {
    CHECK(walkable(PAGES[i].tx, PAGES[i].ty, 3), "memoria %d em tile solido", i);
    CHECK(tileAt(PAGES[i].tx, PAGES[i].ty) != '^', "memoria %d sobre espinho", i);
  }
  CHECK(tileAt(LEVER_TX, LEVER_TY) == 'L', "alavanca fora do tile L");
  // portao: fechado bloqueia, aberto deixa passar; vizinhos de cima e
  // de baixo andaveis (senao o atalho nao liga nada)
  int gx = -1, gy = -1;
  for (int y = 0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++)
      if (WORLD[y][x] == 'G') { gx = x; gy = y; }
  CHECK(gx >= 0, "mapa sem portao G");
  CHECK(!walkable(gx, gy, 3, false) && walkable(gx, gy, 3, true), "portao nao abre");
  CHECK(walkable(gx, gy - 1, 0) && walkable(gx, gy + 1, 0), "portao nao liga nada");
  // nenhum espinho no tile de uma chama/bau (seria armadilha injusta)
  for (int i = 0; i < TOTAL_FLAMES; i++)
    CHECK(tileAt(FLAMES[i].tx, FLAMES[i].ty) != '^', "chama %d sobre espinho", i);
}

static void testReachability() {
  std::printf("[alcancabilidade com progressao de chaves]\n");
  int sx = ZONE_SPAWN[0][0], sy = ZONE_SPAWN[0][1];
  auto r0 = reach(sx, sy, 0);
  CHECK(touchable(r0, KEY_TILE[0][0], KEY_TILE[0][1]),
        "chave de pedra inalcancavel sem chaves");
  CHECK(!r0.count({ZONE_SPAWN[1][0], ZONE_SPAWN[1][1]}),
        "capitulo 2 acessivel sem a chave de pedra");
  auto r1 = reach(sx, sy, 1);
  CHECK(touchable(r1, KEY_TILE[1][0], KEY_TILE[1][1]),
        "chave do silencio inalcancavel com a chave de pedra");
  CHECK(!r1.count({ZONE_SPAWN[2][0], ZONE_SPAWN[2][1]}),
        "capitulo 3 acessivel sem a chave do silencio");
  auto r2 = reach(sx, sy, 3);
  for (int i = 0; i < TOTAL_FLAMES; i++)
    CHECK(touchable(r2, FLAMES[i].tx, FLAMES[i].ty), "chama %d inalcancavel", i);
  for (int i = 0; i < N_CHESTS; i++)
    CHECK(touchable(r2, CHESTS[i].tx, CHESTS[i].ty), "bau %d inalcancavel", i);
  CHECK(touchable(r2, 60, 20), "altar inalcancavel");
  for (int i = 0; i < N_NPCS; i++)
    CHECK(touchable(r2, NPCS[i].tx, NPCS[i].ty), "NPC %d inalcancavel", i);
  for (int i = 0; i < N_SIGNS; i++)
    CHECK(touchable(r2, SIGNS[i].tx, SIGNS[i].ty), "placa %d inalcancavel", i);
  for (int i = 0; i < N_PAGES; i++)
    CHECK(touchable(r2, PAGES[i].tx, PAGES[i].ty), "memoria %d inalcancavel", i);
  // Catacumbas: so com a chave de pedra (desce pelo Poco); a alavanca
  // e alcancavel e o portao aberto liga as Catacumbas ao Cemiterio
  int cat = -1;
  for (int g = 0; g < N_REGIONS; g++)
    if (std::string(REGIONS[g].name) == "Catacumbas") cat = g;
  CHECK(cat >= 0, "regiao Catacumbas sumiu");
  auto inRegion = [&](const std::set<std::pair<int, int>>& r, int g) {
    for (auto& t : r)
      if (regionAt(t.first * TILE + 8, t.second * TILE + 8) == g) return true;
    return false;
  };
  CHECK(!inRegion(r0, cat), "Catacumbas acessiveis sem chave");
  CHECK(inRegion(r1, cat), "Catacumbas inacessiveis com a chave de pedra");
  CHECK(touchable(r1, LEVER_TX, LEVER_TY), "alavanca inalcancavel");
  auto rg = reach(sx, sy, 0, true);
  CHECK(inRegion(rg, cat), "portao aberto nao liga o Cemiterio as Catacumbas");
  for (int g = 0; g < N_REGIONS; g++) {
    bool any = false;
    for (auto& t : r2)
      if (regionAt(t.first * TILE + 8, t.second * TILE + 8) == g) { any = true; break; }
    CHECK(any, "regiao %s inalcancavel", REGIONS[g].name);
  }
  // pelo menos 8 almas alcancaveis antes da porta do silencio? (nao exigido)
  int before = 0;
  for (int i = 0; i < TOTAL_FLAMES; i++)
    if (touchable(r1, FLAMES[i].tx, FLAMES[i].ty)) before++;
  CHECK(before >= FLAMES_FOR_THRONE, "so %d almas antes do capitulo 3", before);
}

static void testSave() {
  std::printf("[save v3 e migracao]\n");
  resetAll();
  px = 300.5f; py = 200.25f; facing = DIR_UP;
  flamesMask = 0x1A5; keysMask = 3; visitedMask = 0x2F3; unlockedZone = 2;
  finished = true; finishedTrue = false; volumeLvl = 3; chestsMask = 5;
  hasBoot = true; maxLives = 5; deaths = 7; playSeconds = 4321;
  cpX = 410; cpY = 330; wifiOn = false; pagesMask = 0x2D; gateOpen = true;
  saveProgress();
  resetProgress(); px = py = 0; facing = DIR_DOWN; volumeLvl = 0; wifiOn = true;
  CHECK(pagesMask == 0 && !gateOpen, "resetProgress nao zerou memorias/portao");
  loadProgress();
  CHECK(px == 300.5f && py == 200.25f, "posicao nao voltou (%f,%f)", px, py);
  CHECK(facing == DIR_UP, "direcao nao voltou");
  CHECK(flamesMask == 0x1A5 && keysMask == 3 && visitedMask == 0x2F3, "progresso");
  CHECK(unlockedZone == 2 && finished && !finishedTrue, "capitulo/final");
  CHECK(volumeLvl == 3 && chestsMask == 5 && hasBoot && maxLives == 5, "v0.4 itens");
  CHECK(deaths == 7 && playSeconds == 4321, "estatisticas");
  CHECK(cpX == 410 && cpY == 330, "checkpoint");
  CHECK(!wifiOn, "wifi");
  CHECK(pagesMask == 0x2D && gateOpen, "memorias/portao (v0.5) nao voltaram");

  // save da v0.3 (ver 2): som OFF vira volume mudo; itens novos zerados
  g_nvs.clear();
  Preferences p;
  p.begin("cryptbound", false);
  p.putUChar("ver", 2); p.putFloat("posx", 100); p.putFloat("posy", 120);
  p.putUInt("flames", 3); p.putUChar("keys", 1); p.putBool("sound", false);
  p.end();
  maxLives = 5; hasBoot = true;
  loadProgress();
  CHECK(volumeLvl == 0 && !soundOn, "v0.3 som OFF -> volume mudo");
  CHECK(maxLives == 3 && !hasBoot && chestsMask == 0, "v0.3 sem itens novos");
  CHECK(flamesMask == 3 && keysMask == 1 && px == 100, "v0.3 progresso mantido");
  CHECK(pagesMask == 0 && !gateOpen, "v0.3 sem memorias/portao");

  // save corrompido: valores fora da faixa sao saneados
  g_nvs.clear();
  p.begin("cryptbound", false);
  p.putUChar("ver", 3); p.putFloat("posx", -50); p.putUChar("vol", 9);
  p.putChar("maxlives", 42); p.putUChar("facing", 7); p.putUInt("flames", 0xFFFFFFFF);
  p.putUChar("pages", 0xFF);
  p.end();
  loadProgress();
  CHECK(px > 0 && volumeLvl <= 3 && maxLives == 3 && (uint8_t)facing <= 3,
        "save corrompido nao foi saneado");
  CHECK(flamesTotal() == TOTAL_FLAMES, "mascara de almas nao limitada");
  CHECK(pagesTotal() == N_PAGES && pagesMask < (1u << N_PAGES), "mascara de memorias");
}

static void testMusicTables() {
  std::printf("[trilha]\n");
  for (int s = 0; s < SONG_COUNT; s++) {
    const SongDef& d = SONGS[s];
    for (int i = 0; i < d.count; i++) {
      CHECK(d.ev[i].voice < 6, "tema %d evento %d voz %d", s, i, d.ev[i].voice);
      CHECK(d.ev[i].step < d.loopSteps, "tema %d evento %d fora do loop", s, i);
      if (i) CHECK(d.ev[i].step >= d.ev[i - 1].step, "tema %d fora de ordem", s);
    }
  }
  for (int s = 0; s < SFX_COUNT; s++) {
    const SfxDef& d = SFXS[s];
    for (int i = 0; i < d.count; i++) {
      CHECK(d.notes[i].atMs + d.notes[i].durMs <= d.totalMs, "sfx %d nota %d", s, i);
      CHECK(d.notes[i].chan < 8, "sfx %d canal", s);
      if (i) CHECK(d.notes[i].atMs >= d.notes[i - 1].atMs, "sfx %d fora de ordem", s);
    }
  }
}

static void testCombat() {
  std::printf("[combate, mira automatica e ataque carregado]\n");
  resetAll();
  // fantasma 0 colado a ESQUERDA, Vela olhando para a DIREITA
  Ghost& g = ghosts[0];
  px = g.x + 16; py = g.y; facing = DIR_RIGHT;
  interactOrAttack();
  CHECK(!g.alive, "mira automatica nao acertou o fantasma ao lado");
  CHECK(facing == DIR_LEFT, "nao virou para o alvo");

  // ataque carregado: dois fantasmas em volta
  resetAll();
  ghosts[1].x = 200; ghosts[1].y = 200;
  ghosts[2].x = 230; ghosts[2].y = 200;
  px = 215; py = 215;
  releaseNova();
  CHECK(!ghosts[1].alive && !ghosts[2].alive, "explosao nao libertou os 2");

  // dano, empurrao e morte
  resetAll();
  px = ZONE_SPAWN[0][0] * TILE + 8; py = ZONE_SPAWN[0][1] * TILE + 8;
  int before = lives;
  hurtPlayer(px + 5, py);
  CHECK(lives == before - 1, "dano nao tirou vida");
  hurtPlayer(px + 5, py);
  CHECK(lives == before - 1, "invencibilidade pos-dano falhou");
  for (int i = 0; i < 10 && state != ST_DEAD; i++) { g_fakeMs += 1400; hurtPlayer(px, py + 5); }
  CHECK(state == ST_DEAD && deaths == 1, "morte nao registrada");
}

static void testGuardian() {
  std::printf("[Guardiao]\n");
  resetAll();
  Ghost& g = ghosts[GUARDIAN];
  curRegion = 8;
  // sem 8 almas: imune
  flamesMask = 0x7F;  // 7 almas
  for (int i = 0; i < 3; i++) { g_fakeMs += 800; damageGhost(GUARDIAN, false); }
  CHECK(g.alive && g.hp == GUARDIAN_HP, "Guardiao levou dano com 7 almas");
  // com 8 almas: 3 golpes, invoca 2 fantasmas e cai
  flamesMask = 0xFF;
  g_fakeMs += 800; damageGhost(GUARDIAN, false);
  CHECK(g.hp == 2 && ghosts[GUARDIAN + 1].alive, "1o golpe/invocacao");
  damageGhost(GUARDIAN, false);  // ainda invulneravel
  CHECK(g.hp == 2, "invulnerabilidade do Guardiao falhou");
  g_fakeMs += 800; damageGhost(GUARDIAN, false);
  CHECK(g.hp == 1 && ghosts[GUARDIAN + 2].alive, "2o golpe/invocacao");
  for (int k = GUARDIAN + 1; k < MAX_GHOST; k++)
    CHECK(boxFree(ghosts[k].x, ghosts[k].y), "invocado %d dentro de parede", k);
  g_fakeMs += 800; damageGhost(GUARDIAN, false);
  CHECK(!g.alive && !ghosts[GUARDIAN + 1].alive, "Guardiao nao caiu");

  // investida: aviso -> avanco -> cansado, sem sair do trono
  resetAll();
  curRegion = 8;
  px = g.x - 60; py = g.y;
  g.modeUntil = 0;
  bool sawWindup = false, sawDash = false, sawStun = false;
  for (int f = 0; f < 600; f++) {
    g_fakeMs += 16;
    updateGuardian(g);
    hurtUntil = g_fakeMs + 100000;  // Vela imortal no teste
    sawWindup |= g.mode == GM_WINDUP;
    sawDash |= g.mode == GM_DASH;
    sawStun |= g.mode == GM_STUN;
    CHECK(g.x >= 55 * TILE + 8 - 0.01f && g.x <= 62 * TILE + 8 + 0.01f,
          "Guardiao saiu do trono (x=%f)", g.x);
    CHECK(boxFree(g.x, g.y), "Guardiao dentro de parede");
  }
  CHECK(sawWindup && sawDash && sawStun, "padrao de investida incompleto");

  // altar: bloqueado com o Guardiao vivo, final com ele derrotado
  resetAll();
  flamesMask = 0xFF;
  px = 59 * TILE + 8; py = 21 * TILE + 8;  // perto do altar
  ghosts[GUARDIAN].x = 56 * TILE + 8; ghosts[GUARDIAN].y = 30 * TILE + 8;
  interactOrAttack();
  CHECK(state == ST_PLAY && !finished, "altar abriu com Guardiao vivo");
  ghosts[GUARDIAN].alive = false;
  interactOrAttack();
  CHECK(state == ST_CUTSCENE && finished && !finishedTrue, "final normal");
  resetAll();
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 59 * TILE + 8; py = 21 * TILE + 8;
  interactOrAttack();
  CHECK(finishedTrue && cutScript == &SC_OUTRO_TRUE, "final verdadeiro com 14 almas");
  resetAll();
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  pagesMask = (1u << N_PAGES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 59 * TILE + 8; py = 21 * TILE + 8;
  interactOrAttack();
  CHECK(cutScript == &SC_EPILOGUE, "epilogo com as 6 memorias");
}

static void testChestsCheckpointsPickups() {
  std::printf("[baus, checkpoints e coracoes]\n");
  resetAll();
  for (int i = 0; i < N_CHESTS; i++) {
    px = CHESTS[i].tx * TILE + 8; py = CHESTS[i].ty * TILE + 8 + 14;
    if (!boxFree(px, py)) { py = CHESTS[i].ty * TILE + 8 - 14; }
    if (!boxFree(px, py)) { px = CHESTS[i].tx * TILE + 8 - 14; py = CHESTS[i].ty * TILE + 8; }
    state = ST_PLAY;
    interactOrAttack();
    CHECK(chestsMask & (1u << i), "bau %d nao abriu", i);
  }
  CHECK(maxLives == 5 && lives == 5 && hasBoot, "recompensas dos baus");

  // checkpoint: vela do Salao das Velas (13,16)
  resetAll();
  px = 13 * TILE + 8; py = 17 * TILE + 8;
  CHECK(boxFree(px, py), "posicao de teste do checkpoint bloqueada");
  checkCandles();
  CHECK(cpX == px && cpY == py && cpCandleTx == 13, "checkpoint nao marcou");
  float cx = cpX, cy = cpY;
  px = 3 * TILE + 8; py = 35 * TILE + 8;
  lives = 1; g_fakeMs += 5000; hurtPlayer(px + 3, py);
  CHECK(state == ST_DEAD, "nao morreu");
  respawn();
  CHECK(px == cx && py == cy && lives == maxLives, "nao renasceu no checkpoint");

  // coracao: cai e cura
  resetAll();
  lives = 1;
  px = 100; py = 100;
  spawnHeart(px, py);
  updatePlay();
  CHECK(lives == 2, "coracao nao curou");
}

static void testWebController() {
  std::printf("[controle web]\n");
  resetAll();
  wifiStart();
  g_fakeMs += 10;
  webServer.request("/s", {{"m", "41"}, {"n", "5000"}});  // up + right + b
  CHECK(vUp && vRight && vB && !vDown && !vA, "bitmask do estado");
  webServer.request("/s", {{"m", "0"}, {"n", "4990"}});    // pacote atrasado
  CHECK(vUp, "pacote atrasado nao foi descartado");
  webServer.request("/s", {{"m", "16"}, {"n", "5010"}});
  CHECK(vA && !vUp, "pacote novo");
  g_fakeMs += 900;
  wifiTick();
  CHECK(!vA && !vUp && !vB, "batimento: nao soltou depois de 800ms");
  webServer.request("/s", {{"m", "1"}, {"n", "1"}});   // celular recarregou?
  CHECK(!vUp, "relogio que voltou pouco foi aceito");
  webServer.request("/s", {{"m", "0"}, {"n", "900000"}});
  webServer.request("/s", {{"m", "1"}, {"n", "100"}}); // virada (>60s para tras)
  CHECK(vUp, "virada do relogio nao aceita");
  webServer.request("/input", {{"b", "left"}, {"s", "1"}});
  CHECK(vLeft, "protocolo antigo /input");
  wifiStop();
  CHECK(!vLeft && !vUp, "wifiStop nao soltou");
}

// roda o loop() inteiro com entradas pseudo-aleatorias: nada pode
// travar, a Vela nunca entra em parede e todo texto cabe na tela
static void testSimulation() {
  std::printf("[simulacao do loop inteiro]\n");
  resetAll();
  g_textOverflows.clear();
  setup();
  uint32_t rng = 12345;
  auto rnd = [&]() { rng = rng * 1103515245u + 12345u; return (rng >> 16) & 0x7FFF; };
  int states[16] = {0};
  for (int f = 0; f < 60000; f++) {
    if (f % 9 == 0) {
      int r = rnd() % 100;
      M5.BtnA.pressed = r < 22;
      M5.BtnB.pressed = r > 45;
      vUp = rnd() % 5 == 0; vDown = rnd() % 5 == 0;
      vLeft = rnd() % 5 == 0; vRight = rnd() % 5 == 0;
      vStart = rnd() % 97 == 0;
      vLastMs = g_fakeMs;
    }
    if (f == 30000) {  // segunda metade: tudo liberado, capitulo 3
      flamesMask = 0xFFF; keysMask = 3; unlockedZone = 2;
      px = ZONE_SPAWN[2][0] * TILE + 8; py = ZONE_SPAWN[2][1] * TILE + 8;
    }
    loop();
    states[state]++;
    if (state == ST_PLAY) {
      CHECK(boxFree(px, py), "Vela dentro de parede em %f,%f (quadro %d)", px, py, f);
      if (!boxFree(px, py)) break;
    }
  }
  int visited = 0;
  for (int s : states) if (s) visited++;
  CHECK(states[ST_PLAY] > 1000, "simulacao quase nao jogou (%d)", states[ST_PLAY]);
  std::printf("  estados visitados: %d; quadros jogando: %d\n", visited, states[ST_PLAY]);
  // desenha cada tela uma vez para medir os textos
  state = ST_PLAY; drawPlay(); drawMenu(); drawHelp(); drawChapters(); drawMap();
  drawDiary(); cutLine = 0; cutIsOutro = false; drawCutscene(); cutIsOutro = true; drawCutscene();
  finishedTrue = true; drawCutscene(); drawDiary();
  for (int i = 0; i < N_NPCS; i++)
    for (int l = 0; l < 4; l++) {
      drawDialogBox(NPCS[i].name, NPCS[i].lines[l], C_FLAME);
      drawDialogBox(NPCS[i].name, NPC_AFTER[i][l], C_FLAME);
    }
  for (int i = 0; i < N_SIGNS; i++)
    for (int l = 0; l < 4; l++) drawDialogBox(SIGNS[i].title, SIGNS[i].lines[l], C_GOLD);
  for (int i = 0; i < 3; i++)
    for (int l = 0; l < 4; l++) drawDialogBox(TOMBS[i].title, TOMBS[i].lines[l], C_BONE_D);
  // avisos dos segredos (o mais longo: "Segredo 7/7: ...") e a 13a morte
  const char* eggMsgs[] = {"Fuligem gostou de voce!", "QUACK. Ele te julga.",
                           "Lapide falante", "A Vela danca sozinha",
                           "Fuligem ronrona alto", "Fuligem ronrona... 8/9"};
  for (const char* m : eggMsgs) {
    char b[44];
    snprintf(b, sizeof(b), "Segredo 7/7: %s", m);
    showToast(b); drawPlay();
    CHECK(std::strlen(b) < 43, "aviso de segredo cortado: %s", b);
  }
  deaths = 13; state = ST_DEAD; drawMessage("A chama apagou...", deathSub(), C_BLOOD);
  partyMode = true; drawMenu(); drawPlay(); partyMode = false;
  lastInputMs = 0; state = ST_PLAY; drawPlay();  // Vela dancando
  for (int i = 0; i < N_PAGES; i++) {
    for (int l = 0; l < 4; l++) drawDialogBox(PAGES[i].title, PAGES[i].lines[l], C_BONE_D);
    pagesMask = (1u << (i + 1)) - 1; pageView = i; drawPages();
  }
  pagesMask = 0; drawPages(); drawMap();
  const Script* all[] = {&SC_PROLOGUE, &INTRO[0], &INTRO[1], &INTRO[2], &SC_OUTRO,
                         &SC_OUTRO_TRUE, &SC_EPILOGUE, &SC_KEY0, &SC_KEY1,
                         &SC_GUARDIAN, &SC_LEVER};
  for (const Script* sc : all) {
    CHECK(sc->n > 0 && sc->lines, "cena vazia: %s", sc->title);
    for (int l = 0; l < sc->n; l++) {
      CHECK(sc->lines[l] != nullptr, "linha nula em %s", sc->title);
      cutScript = sc; cutLine = l; drawCutscene();
      drawDialogBox(sc->title, sc->lines[l], C_GOLD);
    }
  }
  // mapa rolando: Vela no topo e no fundo do mundo
  py = 2 * TILE; drawMap();
  py = (MAP_H - 2) * TILE; drawMap();
  for (int i = 0; i < N_CHESTS; i++) { showToast(CHESTS[i].msg); drawPlay(); }
  std::set<std::string> uniq;
  for (auto& o : g_textOverflows) uniq.insert(o.text);
  for (auto& t : uniq) std::printf("  texto vaza da tela: \"%s\"\n", t.c_str());
  CHECK(uniq.empty(), "%zu textos vazam da tela", uniq.size());
  CHECK(canvas.pushes > 1000, "framebuffer nao foi usado (%ld)", canvas.pushes);
}

static void testEggs() {
  std::printf("[segredos: gato, patinho, lapides, modo festa, danca]\n");
  auto r = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true);
  // o gato fica num tile andavel e alcancavel; lapides sao 't' alcancaveis
  CHECK(walkable(CAT_TX, CAT_TY, 3) && touchable(r, CAT_TX, CAT_TY), "gato inalcancavel");
  for (int i = 0; i < 3; i++) {
    CHECK(tileAt(TOMBS[i].tx, TOMBS[i].ty) == 't', "lapide %d fora de um tumulo", i);
    CHECK(touchable(r, TOMBS[i].tx, TOMBS[i].ty), "lapide %d inalcancavel", i);
  }
  // o patinho nunca sai da agua, em nenhum momento da deriva
  bool dry = false;
  for (unsigned long t = 0; t < 20000; t += 37) {
    g_fakeMs = 100000 + t;
    float dx, dy;
    duckPos(dx, dy);
    for (int ox = -6; ox <= 6; ox += 12)
      for (int oy = -4; oy <= 4; oy += 8)
        if (tileAt((int)((dx + ox) / TILE), (int)((dy + oy) / TILE)) != '~') dry = true;
  }
  CHECK(!dry, "patinho saiu da agua");

  // gato: 9 carinhos enchem a vida e contam o segredo
  resetAll();
  lives = 1;
  px = CAT_TX * TILE + 8; py = (CAT_TY + 1) * TILE + 10; facing = DIR_UP;
  CHECK(boxFree(px, py), "posicao de teste do gato bloqueada");
  for (int k = 0; k < CAT_PETS - 1; k++) { state = ST_PLAY; interactOrAttack(); }
  CHECK(!(eggsMask & (1u << EGG_CAT)) && lives == 1, "gato contou antes dos 9");
  interactOrAttack();
  CHECK((eggsMask & (1u << EGG_CAT)) && lives == maxLives, "9 carinhos falharam");
  CHECK(eggsTotal() == 1 && g_nvs["cryptbound/eggs"] == 1, "segredo do gato nao salvou");

  // patinho: da ponte do Poco, olhando para cima
  resetAll();
  bool quack = false;
  for (int k = 0; k < 40 && !quack; k++) {
    g_fakeMs += 500;
    float dx, dy;
    duckPos(dx, dy);
    px = dx; py = 32 * TILE + 8; facing = DIR_UP;
    if (!boxFree(px, py)) continue;
    state = ST_PLAY;
    interactOrAttack();
    quack = eggsMask & (1u << EGG_DUCK);
  }
  CHECK(quack, "patinho nao respondeu da ponte");

  // lapides: dialogo e um segredo cada
  resetAll();
  for (int i = 0; i < 3; i++) {
    px = TOMBS[i].tx * TILE + 8; py = (TOMBS[i].ty + 1) * TILE + 10; facing = DIR_UP;
    CHECK(boxFree(px, py), "posicao de teste da lapide %d bloqueada", i);
    state = ST_PLAY;
    interactOrAttack();
    CHECK(state == ST_DIALOG && dlgLines == TOMBS[i].lines, "lapide %d nao falou", i);
    CHECK(eggsMask & (1u << (EGG_TOMB0 + i)), "lapide %d nao contou", i);
  }

  // modo festa: segurar B 3s no menu liga, de novo desliga; menu nao anda
  resetAll();
  setup();
  state = ST_MENU; menuSel = 2;
  M5.BtnB.pressed = true;
  for (int f = 0; f < 240; f++) { g_fakeMs += 16; loop(); }
  M5.BtnB.pressed = false;
  g_fakeMs += 16; loop();
  CHECK(partyMode && (eggsMask & (1u << EGG_PARTY)), "modo festa nao ligou");
  CHECK(menuSel == 2, "segurar B mudou a opcao do menu (%d)", menuSel);
  CHECK(g_nvs["cryptbound/party"] == 1, "modo festa nao salvou");
  M5.BtnB.pressed = true;
  for (int f = 0; f < 240; f++) { g_fakeMs += 16; loop(); }
  M5.BtnB.pressed = false;
  g_fakeMs += 16; loop();
  CHECK(!partyMode, "modo festa nao desligou");
  resetProgress();
  CHECK(eggsMask == 0, "novo jogo nao zerou os segredos");

  // danca: 12s parada no jogo
  resetAll();
  placeAtZone(0);
  state = ST_PLAY;
  lastInputMs = g_fakeMs;
  updatePlay();
  CHECK(!velaDancing(), "danca cedo demais");
  g_fakeMs += DANCE_AFTER_MS + 10;
  updatePlay();
  CHECK(velaDancing() && (eggsMask & (1u << EGG_DANCE)), "a Vela nao dancou");

  // 13a morte
  deaths = 13;
  CHECK(std::strstr(deathSub(), "nome") != nullptr, "mensagem da 13a morte");
  deaths = 2;
  CHECK(std::strstr(deathSub(), "nome") == nullptr, "mensagem de morte normal");
}

static void pressA() {
  g_fakeMs += 300; M5.BtnA.pressed = true; loop();
  g_fakeMs += 20; M5.BtnA.pressed = false; loop();
}

// v0.7.0: o portal para o Avesso, os Reflexos, os dobres e o badalo
static void testAvesso() {
  std::printf("[o Avesso: portal, reflexos, dobres, badalo]\n");
  int av = REGION_AVESSO;
  CHECK(std::string(REGIONS[av].name) == "O Avesso", "REGION_AVESSO aponta errado");
  // portais: tile Q nos dois lados, chegada livre, um em cada dimensao
  for (int k = 0; k < 2; k++) {
    int tx = PORTAL_TILE[k][0], ty = PORTAL_TILE[k][1];
    CHECK(tileAt(tx, ty) == 'Q', "portal %d fora do tile Q", k);
    CHECK(boxFree((tx + 1) * TILE + 8, ty * TILE + 10), "chegada do portal %d bloqueada", k);
    CHECK((ty >= AV_Y0) == (k == 1), "portal %d na dimensao errada", k);
  }
  int nq = 0;
  for (int y = 0; y < MAP_H; y++)
    for (int x = 0; x < MAP_W; x++) if (WORLD[y][x] == 'Q') nq++;
  CHECK(nq == 2, "%d tiles Q no mapa (esperado 2)", nq);
  CHECK(regionAt(PORTAL_TILE[0][0] * TILE + 8, PORTAL_TILE[0][1] * TILE + 8) == 11,
        "a fenda nao fica no Ossuario");
  // a cripta e o Avesso nao se tocam a pe: so pelo portal
  for (int x = 0; x < MAP_W; x++)
    CHECK(tileAt(x, CRYPT_H - 1) == '#' || tileAt(x, CRYPT_H - 1) == 'T',
          "cripta aberta para o Avesso em %d", x);
  auto noPortal = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true, false);
  bool leak = false;
  for (auto& t : noPortal) if (t.second >= AV_Y0) leak = true;
  CHECK(!leak, "o Avesso e alcancavel sem o portal");
  auto r = reach(ZONE_SPAWN[0][0], ZONE_SPAWN[0][1], 3, true);
  for (int i = 0; i < N_DOBRES; i++) {
    int tx = DOBRE_TILE[i][0], ty = DOBRE_TILE[i][1];
    CHECK(walkable(tx, ty, 3) && touchable(r, tx, ty), "dobre %d inalcancavel", i);
    CHECK(tileAt(tx, ty) != '^', "dobre %d sobre espinho", i);
    CHECK(regionAt(tx * TILE + 8, ty * TILE + 8) == av, "dobre %d fora do Avesso", i);
  }
  for (int i = 0; i < N_ECOS; i++)
    CHECK(boxFree(ECO_HOME[i][0] * TILE + 8, ECO_HOME[i][1] * TILE + 8) &&
          regionAt(ECO_HOME[i][0] * TILE + 8, ECO_HOME[i][1] * TILE + 8) == av,
          "Reflexo %d nasce fora do Avesso/na parede", i);
  const NpcDef& sb = NPCS[N_NPCS - 1];
  CHECK(regionAt(sb.tx * TILE + 8, sb.ty * TILE + 8) == av, "Sombra fora do Avesso");

  // fenda dormindo: sem a memoria 6 a Vela fica na cripta
  resetAll();
  setup();
  resetAll();
  float ax = (PORTAL_TILE[0][0] - 1) * TILE + 8, ay = PORTAL_TILE[0][1] * TILE + 10;
  auto walkRight = [&](int frames) {
    for (int f = 0; f < frames && state == ST_PLAY; f++) {
      vRight = true; vLastMs = g_fakeMs;
      updatePlay();
      g_fakeMs += 16;
    }
    vRight = false;
  };
  px = ax; py = ay; prevTileChar = '.';
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  visitedMask = 0xFFF;   // tudo da cripta ja visto
  walkRight(30);
  CHECK(!inAvesso(), "a fenda abriu sem a memoria 6");
  CHECK(std::string(toast).find("fenda dorme") != std::string::npos,
        "fenda fechada sem aviso: '%s'", toast);
  // com a memoria 6: atravessa, cena do portal, tema do Avesso, camera presa
  resetAll();
  pagesMask = 1u << PORTAL_PAGE;
  px = ax; py = ay; prevTileChar = '.';
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  visitedMask = 0xFFF;
  walkRight(30);
  CHECK(inAvesso(), "o portal nao levou ao Avesso");
  CHECK(state == ST_DIALOG && dlgLines == SC_PORTAL.lines, "sem a cena do portal");
  CHECK(visitedMask & (1u << av), "Avesso nao marcado como visitado");
  CHECK(desiredSong() == SONG_AVESSO, "tema do Avesso nao toca");
  CHECK(cpX > 0 && cpY >= AV_Y0 * TILE, "ponto de renascer ficou na cripta");
  CHECK(g_nvs["cryptbound/posy"] >= AV_Y0 * TILE, "posicao no Avesso nao salvou");
  for (int f = 0; f < 120; f++) followCam();
  CHECK(camY >= AV_Y0 * TILE && camX + SCR_W <= AV_W * TILE,
        "camera do Avesso mostra a cripta (%.0f,%.0f)", camX, camY);
  drawPlay();   // tinta do Avesso no framebuffer (ASan confere os limites)
  state = ST_MAP; drawMap(); drawDiary(); state = ST_PLAY;

  // Reflexo: anda espelhado (x ao contrario, y igual) e so no Avesso
  Ghost& e = ghosts[ECO_FIRST];
  CHECK(e.alive, "Reflexo nao nasceu");
  float ex = e.x, ey = e.y;
  stepDx = 1.0f; stepDy = 1.0f;
  for (int k = 0; k < 5; k++) updateEco(e);
  CHECK(e.x < ex && e.y > ey, "Reflexo nao espelhou (%.1f,%.1f)", e.x - ex, e.y - ey);
  stepDx = stepDy = 0;
  float sx0 = e.x;
  py = 20 * TILE;   // de volta a cripta: o Reflexo congela
  stepDx = 2.0f;
  updateEco(e);
  CHECK(e.x == sx0, "Reflexo se mexeu fora do Avesso");
  stepDx = 0;

  // dobres + Sombra: sem os 3, so conversa; com os 3, badalo
  resetAll();
  for (int i = 0; i < MAX_GHOST; i++) ghosts[i].alive = false;
  px = sb.tx * TILE + 8 - 18; py = sb.ty * TILE + 12; facing = DIR_RIGHT;
  CHECK(boxFree(px, py), "posicao de teste da Sombra bloqueada");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(state == ST_DIALOG && dlgLines == NPCS[N_NPCS - 1].lines && !hasBadalo,
        "Sombra sem dobres nao falou ou deu o badalo");
  CHECK(chargeMs() == CHARGE_MS, "carga mudou sem o badalo");
  for (int i = 0; i < N_DOBRES; i++) {
    float sx = px, sy = py;
    state = ST_PLAY;
    px = DOBRE_TILE[i][0] * TILE + 8; py = DOBRE_TILE[i][1] * TILE + 10;
    prevTileChar = tileAt((int)(px / TILE), (int)(py / TILE));
    curRegion = regionAt(px, py); curZone = zoneAt(px, py);
    visitedMask |= 1u << av;
    updatePlay();
    CHECK(dobresMask & (1u << i), "dobre %d nao foi pego", i);
    px = sx; py = sy;
  }
  CHECK(dobresTotal() == N_DOBRES && g_nvs["cryptbound/dobres"] == 7, "dobres nao salvaram");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(hasBadalo && state == ST_DIALOG && dlgLines == SC_BADALO.lines, "badalo nao veio");
  CHECK(g_nvs["cryptbound/badalo"] == 1, "badalo nao salvou");
  CHECK(chargeMs() == CHARGE_BADALO_MS && chargeMs() < CHARGE_MS, "badalo nao acelera a carga");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(dlgLines == NPC_AFTER[N_NPCS - 1], "Sombra nao reage ao badalo");
  // carregado de volta
  uint8_t dm = dobresMask;
  dobresMask = 0; hasBadalo = false;
  loadProgress();
  CHECK(dobresMask == dm && hasBadalo, "load perdeu dobres/badalo");
  // portal de volta: Avesso -> Ossuario
  state = ST_PLAY;
  px = (PORTAL_TILE[1][0] - 1) * TILE + 8; py = PORTAL_TILE[1][1] * TILE + 10;
  prevTileChar = '.';
  curRegion = regionAt(px, py); curZone = zoneAt(px, py);
  walkRight(30);
  CHECK(!inAvesso() && regionAt(px, py) == 11, "portal de volta nao levou ao Ossuario");
  // final: com o badalo, o sino toca inteiro
  flamesMask = (1u << TOTAL_FLAMES) - 1;
  ghosts[GUARDIAN].alive = false;
  px = 60 * TILE + 8; py = 21 * TILE + 8; facing = DIR_UP;
  state = ST_PLAY;
  interactOrAttack();
  CHECK(state == ST_CUTSCENE && cutScript == &SC_OUTRO_BELL, "final do sino nao veio");
  resetProgress();
  CHECK(dobresMask == 0 && !hasBadalo, "novo jogo nao zerou o Avesso");
}

static void testStory() {
  std::printf("[historia: prologo, memorias, alavanca e conversas]\n");
  resetAll();
  // novo jogo: prologo -> abertura do capitulo 1 -> jogando
  newGame();
  for (int f = 0; f < 400 && state == ST_LOADING; f++) { g_fakeMs += 16; loop(); }
  CHECK(state == ST_CUTSCENE && cutScript == &SC_PROLOGUE, "novo jogo sem prologo");
  int guard = 0;
  while (state == ST_CUTSCENE && cutScript == &SC_PROLOGUE && guard++ < 50) {
    pressA();
  }
  CHECK(state == ST_CUTSCENE && cutScript == &INTRO[0], "prologo nao levou ao capitulo 1");
  guard = 0;
  while (state == ST_CUTSCENE && guard++ < 50) { pressA(); }
  CHECK(state == ST_PLAY, "abertura do capitulo 1 nao terminou");

  // memoria: andar por cima pega, salva e abre a leitura
  for (int i = 0; i < N_PAGES; i++) {
    resetAll();
    pagesMask = 0;
    px = PAGES[i].tx * TILE + 8; py = PAGES[i].ty * TILE + 10;
    updatePlay();
    CHECK(pagesMask == (1u << i), "memoria %d nao foi pega", i);
    CHECK(state == ST_DIALOG && dlgLines == PAGES[i].lines, "memoria %d nao abriu", i);
    CHECK(g_nvs.count("cryptbound/pages"), "memoria %d nao salvou", i);
  }

  // alavanca: abre o portao, salva e conta a cena; 2a vez so avisa
  resetAll();
  px = (LEVER_TX + 1) * TILE + 8; py = LEVER_TY * TILE + 8; facing = DIR_LEFT;
  CHECK(boxFree(px, py), "posicao de teste da alavanca bloqueada");
  interactOrAttack();
  CHECK(gateOpen && state == ST_DIALOG && dlgLines == SC_LEVER.lines, "alavanca falhou");
  state = ST_PLAY;
  interactOrAttack();
  CHECK(gateOpen && state == ST_PLAY, "alavanca puxada de novo abriu dialogo");

  // conversa avanca linha a linha e volta ao jogo
  resetAll();
  placeAtZone(0);
  openScriptDialog(SC_KEY0, C_GOLD);
  CHECK(state == ST_DIALOG && dlgCount == SC_KEY0.n, "dialogo da chave");
  guard = 0;
  while (state == ST_DIALOG && guard++ < 50) { pressA(); }
  CHECK(state == ST_PLAY, "dialogo nao fechou (estado %d, linha %d/%d)", state,
        dialogLine, dlgCount);

  // falas "depois": Coveiro com portao aberto, Eco com as 6 memorias
  for (int i = 0; i < N_NPCS; i++) {
    const char* const* l = npcLines(i);
    CHECK(l != nullptr, "NPC %d sem falas", i);
  }
}

int main() {
  testMap();
  testPlacement();
  testReachability();
  testSave();
  testMusicTables();
  testCombat();
  testGuardian();
  testChestsCheckpointsPickups();
  testWebController();
  testStory();
  testEggs();
  testAvesso();
  testSimulation();
  std::printf("\n%d verificacoes ok, %d falhas\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
