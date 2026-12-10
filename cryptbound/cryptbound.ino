// ============================================================
//  CRYPTBOUND - Souls of the Hollow Crypt  (v0.2.1)
//  Jogo 2D modo historia, VISAO DE CIMA (top-down) e MUNDO
//  ABERTO exploravel, para o M5StickS3 (240x135, 2 botoes).
//
//  A caveirinha Vela acorda num cemiterio onde o Guardiao do
//  Silencio apagou todas as almas. Explore um mapa continuo
//  de 64x40 tiles (1024x640 px) com camera que segue a Vela:
//  cemiterio, tumulo secreto, bosque, salao das velas,
//  biblioteca morta, praca das velas, poco das almas,
//  santuario, antecamara e o trono. Sem telas de fase: anda
//  para onde quiser, fuca segredos, conversa com os mortos,
//  acha as 2 chaves e reacende as 14 chamas das almas.
//
//  Controles fisicos (2 botoes):
//    Toque no BtnB ...... virar 90 graus (sentido horario)
//    Segurar BtnB ....... andar na direcao que a Vela olha
//    BtnA ............... interagir (NPC/placa/altar) ou
//                         atacar com a chama (fantasma)
//    Segurar A+B ........ abrir o mapa do mundo
//    Nos dialogos ....... BtnA avanca
//  Controle pelo celular (AP CRYPTBOUND-CTRL, portal cativo):
//    direcional move em 8 direcoes, A interage/ataca,
//    B anda na direcao que olha, START abre o mapa.
//    Sem celular/Wi-Fi, os botoes fisicos fazem tudo.
//
//  Trilha original em re menor no menu/mapa/cutscenes + SFX
//  sintetizados (M5.Speaker.tone). Arte, historia, mundo e
//  personagens 100% originais, desenhados por codigo.
//  Save em NVS: posicao, direcao, almas, chaves, regioes
//  visitadas, zona liberada, som e Wi-Fi.
// ============================================================

#include <M5Unified.h>
#include <Preferences.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <math.h>
#include <string.h>

// ---------- Tipos (antes de qualquer funcao: licao do .ino) ----------
enum GameState {
  ST_MENU, ST_CHAPTERS, ST_CUTSCENE, ST_PLAY, ST_MAP,
  ST_DIALOG, ST_DEAD
};
enum Dir { DIR_DOWN = 0, DIR_LEFT = 1, DIR_UP = 2, DIR_RIGHT = 3 };

struct Note     { float freq; uint16_t durMs; uint16_t gapMs; };
struct Particle { float x, y, vx, vy; uint16_t col; uint8_t life; };
struct FlameDef { int8_t tx, ty; };
struct NpcDef   { int8_t tx, ty; const char* name; const char* lines[4]; };
struct SignDef  { int8_t tx, ty; const char* title; const char* lines[4]; };
struct Ghost    { float x, y, hx, hy; int8_t dir; bool alive, guardian;
                  unsigned long nextTurnMs; };
struct Region   { const char* name; int8_t x0, y0, x1, y1; uint8_t zone; };

// ---------- Constantes ----------
static const int SCR_W = 240;
static const int SCR_H = 135;
static const int TILE = 16;
static const int MAP_W = 64;
static const int MAP_H = 40;
static const int WORLD_W = MAP_W * TILE;   // 1024
static const int WORLD_H = MAP_H * TILE;   // 640
static const int N_ZONES = 3;
static const int N_REGIONS = 10;
static const int TOTAL_FLAMES = 14;
static const int FLAMES_FOR_THRONE = 8;
static const int MAX_GHOST = 9;
static const int MAX_PART = 32;
static const float WALK_V = 1.55f;

#define RGB565(r, g, b) \
  ((uint16_t)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | ((b) >> 3)))
static const uint16_t C_BLACK  = RGB565(5, 6, 7);
static const uint16_t C_BONE   = RGB565(226, 218, 196);
static const uint16_t C_BONE_D = RGB565(132, 128, 116);
static const uint16_t C_BLOOD  = RGB565(128, 18, 24);
static const uint16_t C_EYE    = RGB565(230, 42, 36);
static const uint16_t C_FLAME  = RGB565(105, 168, 176);
static const uint16_t C_FLAME2 = RGB565(242, 166, 62);
static const uint16_t C_GHOST  = RGB565(128, 146, 152);
static const uint16_t C_MUTED  = RGB565(126, 126, 118);
static const uint16_t C_GOLD   = RGB565(198, 154, 66);
static const uint16_t C_CLOAK  = RGB565(23, 28, 27);
static const uint16_t C_GRASS  = RGB565(24, 37, 29);
static const uint16_t C_GRASS2 = RGB565(21, 34, 27);
static const uint16_t C_FLOOR  = RGB565(31, 32, 35);
static const uint16_t C_FLOOR2 = RGB565(28, 29, 32);
static const uint16_t C_PATH   = RGB565(54, 46, 39);
static const uint16_t C_WALL   = RGB565(49, 51, 55);
static const uint16_t C_WALL_D = RGB565(18, 19, 22);
static const uint16_t C_WATER  = RGB565(10, 25, 35);
static const uint16_t C_WATER2 = RGB565(24, 52, 62);
static const uint16_t C_TREE   = RGB565(17, 33, 26);
static const uint16_t C_TREE2  = RGB565(27, 47, 35);
static const uint16_t C_TRUNK  = RGB565(46, 35, 28);

// ---------- O mundo (64x40 tiles, continuo, sem fases) ----------
//  # parede   . piso da cripta   , grama do cemiterio   + caminho
//  A arvore   t tumulo   B estante   C vela   P pilar   ^ espinhos
//  ~ agua     = ponte    o arco aberto   f parede falsa (segredo)
//  D porta da chave de pedra   E porta da chave do silencio   @ altar
static const char* WORLD[MAP_H] = {
  "################################################################",
  "#,,,,,,,,,,,,,#,,,,,,#..............#........#........#........#",
  "#,............#,,,,,,#..............#........#........#........#",
  "#,............#,A,,,,#..............#........#........#........#",
  "#,............#,A,,,,#..BBBB.BBB.BB.#.C....C.#........#........#",
  "#,##f##.......#,,,,,,#..............#........#........#........#",
  "#,............#,,,,A,#..............#.C....C.#........#...A....#",
  "#,............#,,,,,,#..............#........#........#........#",
  "#,............#,,,,,,#..BBBB.BBB.BB.#.C....C.#..A.....#........#",
  "#,............#,A,,,,#..............#........#........#........#",
  "#,............#,,,,A,#..............#.C....C.#..P...P.#..P.....#",
  "#,............#,,,,,,#..............#........#........#........#",
  "#######o#######......########o##########o#####........#........#",
  "#,,,,,,+,,,#######o###,,,,,,,+,,,,,,,,,,+,,,,#........#........#",
  "#,,,,,,+,,,#.........#,,,,,,,+,,,,,,,,,,+,,,,#........#........#",
  "#,,A,,,+,,,#.........#,,,,,,,+,,,,,,,,,,+,,,,#...t....#........#",
  "#,,,,,,+,A,#.C.....C.#,,A,,,,+,,,,,,,,,,+,A,,#........#........#",
  "#,,,,A,+,,,#......t..#,,,,,,,+,,,,,,,,,,+,,,,#........#........#",
  "#,,,,,,+,,,#.........#,,,t,,,+,,,,,,,,,,+,,,,#........#........#",
  "#,,,,,,+^^,#.C.....C.#,,,,,,,+,,,,,,,,,,+,,,,#........o.....C..#",
  "#,+++++++++++++++++++D+++++++++++++++++++++++E++++++++++++++@++#",
  "#,,,,,,,,,,#.........#,,,,,,,,,,,,+,,,,,,,,,,#........o.....C..#",
  "#,,,t,,,,,,o.........#,,,,,,,,,,,,+,,,,,,,,,,#........#........#",
  "#,,,,,,,,,,#.........#,,,,,,,,,,,,+,,,,,,t,,,#........#........#",
  "#,,,,,,,,,,#.........#,,,,A,,,,,,,+,,,,,,,,,,#....^^..#........#",
  "#,,,,,,,,,,#.C.....C.#,,,,,,,,^^,,+,,,,,,,,A,#........#........#",
  "#,,A,,,,,,,#.........#,,,,,,,,,,,,+,,,,^,,,,,#........#........#",
  "#,,,,,,,t,,#.........#............+..........#......t.#........#",
  "#,,,,,,,,,,#.C.t...C.#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,,,,,,,#.........#.....~~~~~~.=.~~~~~~...#........#........#",
  "#,,,,,A,,,,#.........#.....~~~~~~.=.~~~~~~...#..P...P.#..P.....#",
  "#,,,,,,,,,,,,,,,,,,,,#.....~~~~~~.=.~~~~~~...#........#........#",
  "#,,,,,,,,,,,,,,,,,,,,#.....===============...#....A...#........#",
  "#,,,,,,,,,t,,,,,,,,,,#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,t,,,,,,,,,,,A,,,#..A..~~~~~~~=~~~~~~~...#........#.....A..#",
  "#,,,,,,,,,,,,,,,,,,,,#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,,,,,,,,,,,,,,,,,#.....~~~~~~~=~~~~~~~...#........#........#",
  "#,,,,,,,,,,,,,,,,,,,,#.......................#........#........#",
  "#,,,,,,,,,,,,,,,,,,,,#.......................#........#........#",
  "################################################################",
};

static const Region REGIONS[N_REGIONS] = {
  // nome                x0  y0  x1  y1 zona   (ordem = prioridade)
  {"Tumulo Secreto",      1,  1, 13, 11, 0},
  {"Bosque Secreto",     15,  1, 20, 12, 0},
  {"Salao das Velas",    11, 13, 20, 30, 0},
  {"Cemiterio",           1,  1, 20, 38, 0},
  {"Biblioteca Morta",   22,  1, 35, 11, 1},
  {"Santuario",          37,  1, 44, 11, 1},
  {"Poco das Almas",     22, 27, 44, 38, 1},
  {"Praca das Velas",    22,  1, 44, 38, 1},
  {"Trono do Guardiao",  55,  1, 62, 38, 2},
  {"Antecamara",         46,  1, 62, 38, 2},
};
static const char* ZONE_TITLE[N_ZONES] = {
  "Capitulo 1 - O Despertar",
  "Capitulo 2 - Alem da Porta de Pedra",
  "Capitulo 3 - O Guardiao",
};
// ponto de entrada de cada capitulo (tile)
static const int8_t ZONE_SPAWN[N_ZONES][2] = {{3, 20}, {23, 20}, {47, 20}};

static const char* INTRO[N_ZONES][5] = {
  { "VELA: ...onde estou?",
    "VELA: As almas da cripta",
    "apagaram. Todas elas.",
    "VELA: Vou reacender cada",
    "chama. Uma por uma." },
  { "VELA: Alem da porta de pedra...",
    "VELA: A praca das velas.",
    "Antes, mil chamas dancavam aqui.",
    "VELA: Agora so restam",
    "fantasmas famintos..." },
  { "GUARDIAO: Quem ousa acender",
    "luz na minha cripta?",
    "VELA: Eu. E nao vou apagar.",
    "GUARDIAO: Entao atravesse",
    "o meu silencio, caveirinha." },
};
static const char* OUTRO[5] = {
  "VELA: A ultima chama...",
  "VELA: ...acendeu.",
  "As almas voltam a dancar",
  "pela cripta inteira.",
  "VELA: Boa noite, Guardiao.",
};

// 14 chamas das almas (id = indice, p/ save)
static const FlameDef FLAMES[TOTAL_FLAMES] = {
  {3, 35}, {9, 14}, {18, 3}, {3, 2}, {17, 36},          // capitulo 1
  {24, 14}, {34, 30}, {29, 6}, {42, 35}, {40, 10}, {43, 14},  // capitulo 2
  {49, 35}, {58, 4}, {61, 36},                          // capitulo 3
};
// chaves: 0 = pedra (tumulo), 1 = silencio (santuario)
static const int8_t KEY_TILE[2][2] = {{10, 3}, {40, 3}};

static const NpcDef NPCS[3] = {
  {16, 22, "VELA ANCIA",
   {"VELA ANCIA: Pequena Vela...",
    "A chave de pedra dorme no",
    "tumulo, a noroeste daqui.",
    "E dizem que ha um bosque ao norte..."}},
  {31, 10, "BIBLIOTECARIO",
   {"BIBLIOTECARIO: Shhh...",
    "O Santuario, a nordeste, guarda",
    "a chave do silencio.",
    "E junte almas. Muitas almas."}},
  {50, 18, "FERREIRO DE OSSOS",
   {"FERREIRO: O Guardiao teme",
    "chamas acesas, garota.",
    "Leve 8 almas ao altar do trono,",
    "a leste, e ele nao te apaga."}},
};
static const SignDef SIGNS[3] = {
  {5, 19, "PLACA DO CEMITERIO",
   {"\"Aqui dormem os que",
    "ainda esperam uma chama.\"",
    "BtnB gira, segurar anda.",
    "BtnA conversa e ataca."}},
  {23, 19, "PLACA DA PRACA",
   {"\"Praca das Velas.",
    "Biblioteca ao norte,",
    "Poco das Almas ao sul,",
    "Santuario a nordeste.\""}},
  {47, 19, "PLACA DA ANTECAMARA",
   {"\"Silencio alem desta porta.",
    "O Guardiao nao dorme.",
    "Traga almas ao altar,",
    "ou nao traga nada.\""}},
};
// fantasmas: tile de origem (o ultimo e o Guardiao, no trono)
static const int8_t GHOST_HOME[MAX_GHOST][2] = {
  {17, 25}, {7, 31}, {26, 22}, {39, 18}, {34, 35},
  {41, 6}, {50, 28}, {58, 28}, {58, 20},
};

// ---------- Estado ----------
static Preferences prefs;
static GameState state = ST_MENU;
static uint8_t menuSel = 0, chapterSel = 0;
static uint8_t unlockedZone = 0;
static bool finished = false, soundOn = true, wifiOn = true;
static uint32_t flamesMask = 0;
static uint8_t keysMask = 0;
static uint16_t visitedMask = 0;   // bit por regiao
static uint8_t cutLine = 0;
static bool cutIsOutro = false;
static int8_t dialogKind = -1;     // 0 = NPC, 1 = placa
static int8_t dialogIdx = -1;
static uint8_t dialogLine = 0;
static unsigned long stateMs = 0;
static char toast[44] = "";
static unsigned long toastUntil = 0;

// Jogador (posicao em px do mundo, centro do boneco)
static float px, py;
static Dir facing = DIR_RIGHT;
static int8_t lives = 3;
static float camX = 0, camY = 0;
static bool walkingNow = false;
static unsigned long hurtUntil = 0, swingUntil = 0, bothHeldSince = 0;
static unsigned long bDownMs = 0;
static bool bWasHeld = false;
static int8_t curRegion = -1;
static uint8_t curZone = 0;
static Ghost ghosts[MAX_GHOST];
static Particle parts[MAX_PART];

// ---------- Controle pelo celular (AP + portal cativo) ----------
// O jogo sobe a rede CRYPTBOUND-CTRL e serve um gamepad web.
// Nenhum dado e coletado: a pagina so envia botoes apertados.
// Sem celular/Wi-Fi, os botoes fisicos funcionam igual.
static DNSServer dnsServer;
static WebServer webServer(80);
static bool wifiRunning = false;
static bool vLeft=false, vRight=false, vUp=false, vDown=false;
static bool vA=false, vB=false, vStart=false;
static bool heldA=false, heldB=false;          // fisico + celular
static bool inA=false, inB=false;              // bordas de subida
static bool prevHeldA=false, prevHeldB=false;
static bool prevVUp=false, prevVDown=false, prevVStart=false;
static bool inUp=false, inDown=false, inStart=false;

static const char GAMEPAD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>CRYPTBOUND - Controle</title><style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none}
body{margin:0;background:#070808;color:#e2dac4;font-family:monospace;
display:flex;flex-direction:column;align-items:center;min-height:100vh;padding:14px}
h1{font-size:26px;letter-spacing:3px;margin:6px 0 0}
p{color:#69a8b0;margin:2px 0 14px;font-size:13px}
.pad{display:flex;justify-content:space-between;width:100%;max-width:560px;flex:1;align-items:center}
.dpad{display:grid;grid-template-columns:64px 64px 64px;grid-template-rows:64px 64px 64px;gap:6px}
.btn{background:#1c1e1e;border:2px solid #69a8b0;border-radius:16px;color:#e2dac4;
font-size:24px;display:flex;align-items:center;justify-content:center;touch-action:none}
.btn.on{background:#5c1218;border-color:#e62a24}
.ab{display:flex;gap:16px;align-items:center}
.round{width:84px;height:84px;border-radius:50%;font-size:30px;font-weight:bold}
#a{border-color:#f2a63e}#b{border-color:#69a8b0;margin-top:44px}
#start{margin-top:14px;padding:12px 34px;font-size:16px}
small{color:#7e7e76;margin-top:10px}
</style></head><body>
<h1>CRYPTBOUND</h1><p>Souls of the Hollow Crypt - controle</p>
<div class="pad">
<div class="dpad">
<div></div><div class="btn" data-b="up">&#9650;</div><div></div>
<div class="btn" data-b="left">&#9664;</div><div></div><div class="btn" data-b="right">&#9654;</div>
<div></div><div class="btn" data-b="down">&#9660;</div><div></div>
</div>
<div class="ab"><div class="btn round" id="b" data-b="b">B</div>
<div class="btn round" id="a" data-b="a">A</div></div>
</div>
<div class="btn" id="start" data-b="start">START / MAPA</div>
<small>direcional explora - A interage/ataca - B anda</small>
<script>
function send(b,s){fetch('/input?b='+b+'&s='+s).catch(function(){});}
document.querySelectorAll('.btn').forEach(function(el){
 var b=el.dataset.b;
 function on(e){e.preventDefault();el.classList.add('on');send(b,1);}
 function off(e){e.preventDefault();el.classList.remove('on');send(b,0);}
 el.addEventListener('touchstart',on,{passive:false});
 el.addEventListener('touchend',off);el.addEventListener('touchcancel',off);
 el.addEventListener('mousedown',on);el.addEventListener('mouseup',off);
 el.addEventListener('mouseleave',off);
});
</script></body></html>)HTML";

static void handleInput() {
  String b = webServer.arg("b");
  bool s = webServer.arg("s") == "1";
  if (b == "left") vLeft = s;
  else if (b == "right") vRight = s;
  else if (b == "up") vUp = s;
  else if (b == "down") vDown = s;
  else if (b == "a") vA = s;
  else if (b == "b") vB = s;
  else if (b == "start") vStart = s;
  webServer.send(200, "text/plain", "ok");
}
static void handleRoot() { webServer.send_P(200, "text/html", GAMEPAD_HTML); }
static void handleNotFound() {  // portal cativo: tudo cai no controle
  webServer.sendHeader("Location", "http://192.168.4.1/", true);
  webServer.send(302, "text/plain", "");
}
static void wifiStart() {
  if (wifiRunning) return;
  WiFi.mode(WIFI_AP);
  WiFi.softAP("CRYPTBOUND-CTRL");
  dnsServer.start(53, "*", WiFi.softAPIP());
  webServer.on("/", handleRoot);
  webServer.on("/input", handleInput);
  webServer.onNotFound(handleNotFound);
  webServer.begin();
  wifiRunning = true;
}
static void wifiStop() {
  if (!wifiRunning) return;
  webServer.stop();
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiRunning = false;
  vLeft = vRight = vUp = vDown = vA = vB = vStart = false;
}
static void wifiTick() {
  if (!wifiRunning) return;
  dnsServer.processNextRequest();
  webServer.handleClient();
}
static void pollInput() {
  heldA = M5.BtnA.isPressed() || vA;
  heldB = M5.BtnB.isPressed() || vB;
  inA = heldA && !prevHeldA;
  inB = heldB && !prevHeldB;
  inUp = vUp && !prevVUp;
  inDown = vDown && !prevVDown;
  inStart = vStart && !prevVStart;
  prevHeldA = heldA; prevHeldB = heldB;
  prevVUp = vUp; prevVDown = vDown; prevVStart = vStart;
}

// ---------- Audio ----------
static const Note MENU_SONG[] = {
  {146.83f, 420, 120}, {174.61f, 420, 120}, {220.00f, 640, 260},
  {196.00f, 420, 120}, {174.61f, 420, 120}, {164.81f, 640, 420},
  {146.83f, 420, 120}, {130.81f, 420, 120}, {138.59f, 760, 520},
  {146.83f, 900, 900},
};
static uint8_t songStep = 0;
static unsigned long songNextMs = 0;
static const int CH_MUSIC = 0, CH_SUB = 2, CH_SFX = 1;

static void sfx(float f, uint16_t d) {
  if (soundOn) M5.Speaker.tone(f, d, CH_SFX, true);
}
static void musicTick() {
  if (!soundOn) return;
  if (state != ST_MENU && state != ST_CHAPTERS &&
      state != ST_CUTSCENE && state != ST_MAP) return;
  unsigned long now = millis();
  if (songNextMs && (long)(now - songNextMs) < 0) return;
  const Note& n = MENU_SONG[songStep];
  songStep = (songStep + 1) % (sizeof(MENU_SONG) / sizeof(MENU_SONG[0]));
  M5.Speaker.tone(n.freq, n.durMs, CH_MUSIC, true);
  M5.Speaker.tone(n.freq / 2.0f, n.durMs, CH_SUB, true);
  songNextMs = now + n.durMs + n.gapMs;
}

// ---------- Save (v0.2: posicao no mundo aberto) ----------
static void saveProgress() {
  prefs.begin("cryptbound", false);
  prefs.putUChar("ver", 2);
  prefs.putFloat("posx", px);
  prefs.putFloat("posy", py);
  prefs.putUChar("facing", (uint8_t)facing);
  prefs.putUChar("zone", unlockedZone);
  prefs.putUInt("flames", flamesMask);
  prefs.putUChar("keys", keysMask);
  prefs.putUShort("visited", visitedMask);
  prefs.putBool("finished", finished);
  prefs.putBool("sound", soundOn);
  prefs.putBool("wifi", wifiOn);
  prefs.end();
}
static void loadProgress() {
  prefs.begin("cryptbound", true);
  uint8_t ver = prefs.getUChar("ver", 0);
  unlockedZone = prefs.getUChar("zone", 0);
  flamesMask = prefs.getUInt("flames", 0);
  keysMask = prefs.getUChar("keys", 0);
  finished = prefs.getBool("finished", false);
  soundOn = prefs.getBool("sound", true);
  wifiOn = prefs.getBool("wifi", true);
  if (ver >= 2) {
    px = prefs.getFloat("posx", 0);
    py = prefs.getFloat("posy", 0);
    facing = (Dir)prefs.getUChar("facing", DIR_RIGHT);
    visitedMask = prefs.getUShort("visited", 0);
  } else {  // save da v0.1 (salas): mantem almas/chaves, nasce no cemiterio
    px = py = 0;
    facing = DIR_RIGHT;
    visitedMask = 0;
  }
  prefs.end();
  if (unlockedZone >= N_ZONES) unlockedZone = N_ZONES - 1;
  if (px < TILE || px > WORLD_W - TILE || py < TILE || py > WORLD_H - TILE) {
    px = ZONE_SPAWN[0][0] * TILE + TILE / 2;
    py = ZONE_SPAWN[0][1] * TILE + TILE / 2;
  }
}
static int flamesTotal() {
  int n = 0;
  for (int i = 0; i < TOTAL_FLAMES; i++) if (flamesMask & (1u << i)) n++;
  return n;
}
static void showToast(const char* msg) {
  strncpy(toast, msg, sizeof(toast) - 1);
  toast[sizeof(toast) - 1] = 0;
  toastUntil = millis() + 2400;
}

// ---------- Mundo: tiles, colisao, regioes ----------
static char tileAt(int tx, int ty) {
  if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return '#';
  return WORLD[ty][tx];
}
static bool tileSolid(char c) {
  switch (c) {
    case '#': case 'A': case 't': case 'B': case 'C':
    case 'P': case '~': case '@':
      return true;
    case 'D': return !(keysMask & 1);   // porta da chave de pedra
    case 'E': return !(keysMask & 2);   // porta da chave do silencio
    default: return false;              // . , + = o f ^ andam
  }
}
// caixa de colisao do boneco: 10x8 px nos "pes" (visao de cima)
static bool boxFree(float cx, float cy) {
  const float hw = 5.0f, hh = 4.0f;
  int tx0 = (int)((cx - hw) / TILE), tx1 = (int)((cx + hw - 0.01f) / TILE);
  int ty0 = (int)((cy - hh) / TILE), ty1 = (int)((cy + hh - 0.01f) / TILE);
  for (int ty = ty0; ty <= ty1; ty++)
    for (int tx = tx0; tx <= tx1; tx++)
      if (tileSolid(tileAt(tx, ty))) return false;
  return true;
}
static int8_t regionAt(float wx, float wy) {
  int tx = (int)(wx / TILE), ty = (int)(wy / TILE);
  for (int i = 0; i < N_REGIONS; i++)
    if (tx >= REGIONS[i].x0 && tx <= REGIONS[i].x1 &&
        ty >= REGIONS[i].y0 && ty <= REGIONS[i].y1)
      return (int8_t)i;
  return -1;
}
static uint8_t zoneAt(float wx) {
  int tx = (int)(wx / TILE);
  return tx < 21 ? 0 : (tx < 45 ? 1 : 2);
}
static void resetGhosts() {
  for (int i = 0; i < MAX_GHOST; i++) {
    ghosts[i].hx = ghosts[i].x = GHOST_HOME[i][0] * TILE + TILE / 2;
    ghosts[i].hy = ghosts[i].y = GHOST_HOME[i][1] * TILE + TILE / 2;
    ghosts[i].dir = DIR_DOWN;
    ghosts[i].alive = true;
    ghosts[i].guardian = (i == MAX_GHOST - 1);
    ghosts[i].nextTurnMs = millis() + 600 + i * 370;
  }
}
static void placeAtZone(uint8_t z) {
  px = ZONE_SPAWN[z][0] * TILE + TILE / 2;
  py = ZONE_SPAWN[z][1] * TILE + TILE / 2;
  facing = DIR_RIGHT;
  curZone = z;
  curRegion = regionAt(px, py);
  if (curRegion >= 0) visitedMask |= (1u << curRegion);
  camX = px - SCR_W / 2;
  camY = py - SCR_H / 2;
}
static void startZone(uint8_t z, bool withCutscene) {
  lives = 3;
  resetGhosts();
  placeAtZone(z);
  if (z > unlockedZone) unlockedZone = z;
  saveProgress();
  cutLine = 0; cutIsOutro = false;
  state = withCutscene ? ST_CUTSCENE : ST_PLAY;
  stateMs = millis();
}

// ---------- Particulas (coordenadas do mundo) ----------
static void burst(float x, float y, uint16_t col, int n) {
  int added = 0;
  for (int i = 0; i < MAX_PART && added < n; i++) {
    if (parts[i].life > 0) continue;
    float a = added * 2.4f;
    parts[i] = {x, y, cosf(a) * 1.1f, sinf(a) * 1.1f - 0.5f, col, 22};
    added++;
  }
}
static void updateParticles() {
  for (int i = 0; i < MAX_PART; i++) {
    if (!parts[i].life) continue;
    parts[i].life--;
    parts[i].x += parts[i].vx;
    parts[i].y += parts[i].vy;
    int sx = (int)parts[i].x - (int)camX;
    int sy = (int)parts[i].y - (int)camY;
    if (sx >= 0 && sx < SCR_W && sy >= 0 && sy < SCR_H)
      M5.Display.fillCircle(sx, sy, 1, parts[i].col);
  }
}

// ---------- Arte por codigo: tiles top-down ----------
static uint16_t hash2(int x, int y) {
  uint16_t h = (uint16_t)(x * 374761393u + y * 668265263u);
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}

static void drawTile(int tx, int ty, int sx, int sy) {
  char c = tileAt(tx, ty);
  uint16_t h = hash2(tx, ty);
  bool alt = ((tx + ty) & 1) != 0;
  // chao base: pedra carvao / musgo morto, quase sem cor
  uint16_t base = (c == ',' || c == 'A' || c == 't')
      ? (alt ? C_GRASS : C_GRASS2)
      : (alt ? C_FLOOR : C_FLOOR2);
  if (c == '+') base = C_PATH;
  if (c == '~') base = alt ? C_WATER : RGB565(8, 20, 30);
  M5.Display.fillRect(sx, sy, TILE, TILE, base);
  // textura do chao: rejunte de pedra, manchas e graos (hash = estavel)
  if (c == '.' || c == 'C' || c == 'P' || c == 'B' || c == '^' ||
      c == 'o' || c == '@') {
    M5.Display.drawFastHLine(sx, sy + 15, TILE, RGB565(14, 15, 17));
    M5.Display.drawFastVLine(sx + (alt ? 7 : 15), sy, TILE,
                             RGB565(20, 21, 24));
    if (h % 4 == 0)
      M5.Display.fillRect(sx + 2 + (h >> 3) % 10, sy + 3 + (h >> 6) % 9,
                          3, 2, RGB565(38, 39, 42));
    if (h % 7 == 0)  // musgo morto entre as pedras
      M5.Display.drawFastHLine(sx + 2 + (h >> 5) % 9, sy + 13, 4,
                               RGB565(24, 38, 29));
  }
  if (c == ',' || c == 'A' || c == 't') {
    if (h % 3 == 0)  // terra revirada
      M5.Display.fillEllipse(sx + 4 + (h >> 3) % 8, sy + 5 + (h >> 6) % 8,
                             3, 1, RGB565(34, 28, 22));
    if (h % 9 == 0)  // pedrinha / osso esquecido
      M5.Display.drawFastHLine(sx + 3 + (h >> 4) % 9, sy + 11, 3, C_BONE_D);
  }
  switch (c) {
    case ',':  // tufos secos e galhos caidos
      if (h % 3 == 0) {
        int gx = sx + 3 + (h % 9), gy = sy + 5 + (h >> 4) % 8;
        M5.Display.drawFastVLine(gx, gy, 4, C_TREE2);
        M5.Display.drawFastVLine(gx + 3, gy + 1, 3, C_TREE2);
        M5.Display.drawPixel(gx + 1, gy - 1, RGB565(52, 58, 40));
      }
      if (h % 11 == 0)
        M5.Display.drawLine(sx + 2, sy + 13, sx + 9, sy + 10, C_TRUNK);
      break;
    case '.':  // rachaduras na pedra
      if (h % 5 == 0) {
        M5.Display.drawLine(sx + 3, sy + 11, sx + 8, sy + 7, C_WALL_D);
        M5.Display.drawLine(sx + 8, sy + 7, sx + 11, sy + 9, C_WALL_D);
      }
      break;
    case '+':  // caminho de terra escura com pedrinhas
      M5.Display.drawFastHLine(sx, sy, TILE, RGB565(44, 38, 32));
      M5.Display.drawFastHLine(sx, sy + 15, TILE, RGB565(44, 38, 32));
      M5.Display.fillCircle(sx + 4 + (h % 8), sy + 4 + (h >> 3) % 8, 1,
                            RGB565(88, 78, 66));
      if (h % 4 == 0)
        M5.Display.fillCircle(sx + 3 + (h >> 5) % 10, sy + 10, 1,
                              RGB565(40, 34, 28));
      break;
    case '=':  // ponte de madeira apodrecida sobre o poco
      M5.Display.fillRect(sx, sy, TILE, TILE, RGB565(72, 54, 38));
      M5.Display.drawFastHLine(sx, sy + 3, TILE, RGB565(45, 34, 26));
      M5.Display.drawFastHLine(sx, sy + 11, TILE, RGB565(45, 34, 26));
      M5.Display.drawFastVLine(sx + (alt ? 5 : 11), sy, TILE,
                               RGB565(52, 40, 30));
      M5.Display.drawPixel(sx + 2 + (h % 11), sy + 7, RGB565(30, 38, 28));
      break;
    case '~': {  // agua negra, reflexo frio e lento
      int ph = (millis() / 420 + tx + ty) % 2;
      M5.Display.drawFastHLine(sx + 2 + ph * 3, sy + 5, 6, C_WATER2);
      M5.Display.drawFastHLine(sx + 7 - ph * 3, sy + 11, 6, C_WATER2);
      if (h % 6 == 0)
        M5.Display.drawPixel(sx + 4 + (h >> 3) % 8, sy + 8,
                             RGB565(70, 96, 102));
      break;
    }
    case '#': case 'f':  // parede de pedra (a falsa parece igual: segredo!)
      M5.Display.fillRect(sx, sy, TILE, TILE, C_WALL_D);
      M5.Display.fillRect(sx, sy, TILE, 11, C_WALL);
      M5.Display.drawFastHLine(sx, sy + 5, TILE, C_WALL_D);
      M5.Display.drawFastVLine(sx + (alt ? 4 : 11), sy, 5, C_WALL_D);
      M5.Display.drawFastVLine(sx + (alt ? 11 : 4), sy + 6, 5, C_WALL_D);
      M5.Display.drawFastHLine(sx, sy, TILE, RGB565(84, 88, 90));
      M5.Display.drawFastHLine(sx, sy + 14, TILE, RGB565(10, 11, 12));
      if (h % 4 == 0)  // musgo escorrendo / rachadura
        M5.Display.drawFastVLine(sx + 2 + (h >> 3) % 11, sy + 2, 6,
                                 RGB565(24, 38, 29));
      if (h % 8 == 0)
        M5.Display.drawLine(sx + 3, sy + 9, sx + 7, sy + 5, RGB565(24, 25, 28));
      break;
    case 'A':  // arvore morta: copa negra e galhos secos
      M5.Display.fillEllipse(sx + 8, sy + 14, 7, 2, RGB565(8, 13, 10));
      M5.Display.fillRect(sx + 7, sy + 9, 3, 7, C_TRUNK);
      M5.Display.drawLine(sx + 8, sy + 13, sx + 3, sy + 15, C_TRUNK);
      M5.Display.drawLine(sx + 9, sy + 13, sx + 14, sy + 15, C_TRUNK);
      M5.Display.fillCircle(sx + 8, sy + 7, 7, C_TREE);
      M5.Display.fillCircle(sx + 5, sy + 5, 4, C_TREE2);
      M5.Display.fillCircle(sx + 11, sy + 9, 4, C_TREE2);
      M5.Display.drawLine(sx + 8, sy + 8, sx + 2, sy + 1, RGB565(30, 24, 20));
      M5.Display.drawLine(sx + 8, sy + 7, sx + 14, sy + 2, RGB565(30, 24, 20));
      M5.Display.drawLine(sx + 8, sy + 6, sx + 9, sy, RGB565(30, 24, 20));
      if (h % 4 == 0) M5.Display.drawPixel(sx + 10, sy + 4, C_BLOOD);
      break;
    case 't':  // tumulo de pedra gasta, com musgo e rachadura
      M5.Display.fillEllipse(sx + 8, sy + 13, 6, 2, RGB565(10, 17, 14));
      M5.Display.fillRoundRect(sx + 3, sy + 2, 10, 12, 4,
                               RGB565(94, 98, 96));
      M5.Display.fillRect(sx + 10, sy + 3, 3, 10, RGB565(66, 70, 68));
      M5.Display.drawFastVLine(sx + 8, sy + 5, 6, C_WALL_D);
      M5.Display.drawFastHLine(sx + 6, sy + 7, 5, C_WALL_D);
      M5.Display.drawLine(sx + 4, sy + 12, sx + 7, sy + 9, RGB565(52, 56, 54));
      M5.Display.drawFastHLine(sx + 3, sy + 13, 5, RGB565(24, 38, 29));
      break;
    case 'B':  // estante escura da biblioteca
      M5.Display.fillRect(sx + 1, sy + 1, 14, 14, RGB565(48, 36, 28));
      M5.Display.drawFastHLine(sx + 1, sy + 8, 14, RGB565(28, 21, 17));
      for (int i = 0; i < 4; i++) {
        static const uint16_t bookCol[4] = {
          RGB565(96, 34, 34), RGB565(38, 58, 72),
          RGB565(42, 78, 54), RGB565(128, 98, 52)};
        M5.Display.fillRect(sx + 3 + i * 3, sy + 3, 2, 5, bookCol[(h + i) % 4]);
        M5.Display.fillRect(sx + 3 + i * 3, sy + 9, 2, 5,
                            bookCol[(h + i + 2) % 4]);
      }
      break;
    case 'C': {  // vela: halo ambar e o unico calor do cenario
      int fl = (millis() / 130 + tx * 3 + ty) % 2;
      M5.Display.fillEllipse(sx + 8, sy + 9, 7 + fl, 5, RGB565(52, 38, 18));
      M5.Display.fillEllipse(sx + 8, sy + 9, 4, 3, RGB565(84, 58, 24));
      M5.Display.fillRect(sx + 6, sy + 7, 4, 6, C_BONE);
      M5.Display.fillRect(sx + 9, sy + 8, 1, 5, C_BONE_D);
      M5.Display.fillTriangle(sx + 6, sy + 7, sx + 10, sy + 7,
                              sx + 8, sy + 1 - fl, C_FLAME2);
      M5.Display.fillCircle(sx + 8, sy + 5, 1, C_BONE);
      break;
    }
    case 'P':  // pilar de pedra rachado
      M5.Display.fillEllipse(sx + 8, sy + 14, 6, 2, C_WALL_D);
      M5.Display.fillRect(sx + 4, sy + 2, 8, 12, RGB565(72, 76, 74));
      M5.Display.fillRect(sx + 9, sy + 2, 3, 12, RGB565(48, 51, 50));
      M5.Display.fillRect(sx + 3, sy + 1, 10, 3, C_BONE_D);
      M5.Display.fillRect(sx + 3, sy + 12, 10, 3, C_BONE_D);
      M5.Display.drawLine(sx + 6, sy + 5, sx + 8, sy + 9, RGB565(40, 43, 42));
      break;
    case '^':  // espinhos de osso
      M5.Display.fillEllipse(sx + 8, sy + 14, 7, 2, RGB565(12, 13, 14));
      for (int i = 0; i < 3; i++)
        M5.Display.fillTriangle(sx + 1 + i * 5, sy + 14, sx + 6 + i * 5,
                                sy + 14, sx + 3 + i * 5, sy + 4, C_BONE_D);
      break;
    case 'o':  // arco aberto de pedra
      M5.Display.fillRect(sx, sy, 3, TILE, C_WALL);
      M5.Display.fillRect(sx + 13, sy, 3, TILE, C_WALL);
      M5.Display.fillRect(sx, sy, TILE, 3, C_WALL);
      M5.Display.drawFastHLine(sx, sy, TILE, RGB565(84, 88, 90));
      M5.Display.drawFastVLine(sx + 2, sy + 4, 8, RGB565(24, 38, 29));
      break;
    case 'D': case 'E': {  // portas trancadas (abrem com a chave)
      bool open = !tileSolid(c);
      M5.Display.fillRect(sx, sy, TILE, TILE, C_WALL_D);
      if (open) {
        M5.Display.fillRect(sx + 3, sy, 10, TILE, C_FLOOR2);
      } else {
        M5.Display.fillRect(sx + 2, sy + 1, 12, 15, RGB565(34, 35, 37));
        M5.Display.drawFastVLine(sx + 5, sy + 1, 15, RGB565(20, 21, 23));
        M5.Display.drawFastVLine(sx + 11, sy + 1, 15, RGB565(20, 21, 23));
        M5.Display.drawRect(sx + 2, sy + 1, 12, 15,
                            c == 'D' ? C_BONE_D : C_GOLD);
        M5.Display.fillCircle(sx + 8, sy + 8, 2, C_BLOOD);
        M5.Display.drawFastVLine(sx + 8, sy + 9, 3, C_BLOOD);
      }
      break;
    }
    case '@':  // altar do trono
      M5.Display.fillRect(sx, sy, TILE, TILE, RGB565(29, 29, 31));
      M5.Display.drawRect(sx, sy, TILE, TILE, C_GOLD);
      M5.Display.fillEllipse(sx + 8, sy + 9, 6, 5, RGB565(42, 34, 20));
      M5.Display.fillEllipse(sx + 8, sy + 8, 4, 5, C_FLAME);
      M5.Display.fillEllipse(sx + 8, sy + 10, 2, 3, C_BONE);
      break;
  }
}

// Vinheta + nevoa baixa nas bordas: a cripta engole as beiradas da
// tela, mas o centro (onde a Vela anda) continua legivel.
static void drawAtmosphere() {
  const uint16_t ink = RGB565(3, 4, 4);
  M5.Display.fillRect(0, 0, SCR_W, 3, ink);
  M5.Display.fillRect(0, SCR_H - 3, SCR_W, 3, ink);
  M5.Display.fillRect(0, 0, 3, SCR_H, ink);
  M5.Display.fillRect(SCR_W - 3, 0, 3, SCR_H, ink);
  M5.Display.fillTriangle(0, 0, 26, 0, 0, 18, ink);
  M5.Display.fillTriangle(SCR_W, 0, SCR_W - 26, 0, SCR_W, 18, ink);
  M5.Display.fillTriangle(0, SCR_H, 26, SCR_H, 0, SCR_H - 18, ink);
  M5.Display.fillTriangle(SCR_W, SCR_H, SCR_W - 26, SCR_H,
                          SCR_W, SCR_H - 18, ink);
  // pontilhado de escuridao avancando das bordas (dither barato)
  for (int x = 0; x < SCR_W; x += 2) {
    if ((x / 2) % 2 == 0) {
      M5.Display.drawPixel(x, 4, ink);
      M5.Display.drawPixel(x + 1, SCR_H - 5, ink);
    }
    if ((x / 2) % 3 == 0) {
      M5.Display.drawPixel(x, 6, ink);
      M5.Display.drawPixel(x + 1, SCR_H - 7, ink);
    }
  }
  for (int y = 0; y < SCR_H; y += 2) {
    if ((y / 2) % 2 == 0) {
      M5.Display.drawPixel(4, y, ink);
      M5.Display.drawPixel(SCR_W - 5, y + 1, ink);
    }
    if ((y / 2) % 3 == 0) {
      M5.Display.drawPixel(6, y, ink);
      M5.Display.drawPixel(SCR_W - 7, y + 1, ink);
    }
  }
  // nevoa rasteira derivando devagar junto ao chao das bordas
  int drift = (millis() / 160) % 48;
  for (int i = 0; i < 5; i++) {
    int fx = (i * 53 + drift) % (SCR_W + 40) - 20;
    int fy = (i % 2 == 0) ? SCR_H - 10 - (i * 3) % 8 : 8 + (i * 5) % 8;
    M5.Display.fillEllipse(fx, fy, 14, 2, RGB565(38, 42, 42));
    M5.Display.fillEllipse(fx + 8, fy + 2, 9, 1, RGB565(30, 34, 34));
  }
}

static void drawWorld() {
  int tx0 = (int)(camX / TILE) - 1, ty0 = (int)(camY / TILE) - 1;
  int tx1 = tx0 + SCR_W / TILE + 3, ty1 = ty0 + SCR_H / TILE + 3;
  for (int ty = ty0; ty <= ty1; ty++)
    for (int tx = tx0; tx <= tx1; tx++)
      drawTile(tx, ty, tx * TILE - (int)camX, ty * TILE - (int)camY);
  drawAtmosphere();
}

// ---------- Bonecos top-down (4 direcoes, arte por codigo) ----------
// (x, y) = centro dos pes na tela.
static void drawSkullHead(int x, int y, Dir dir, uint16_t bone,
                          uint16_t eyeCol, bool flameTop) {
  M5.Display.fillEllipse(x, y, 6, 6, bone);
  if (dir == DIR_DOWN) {
    M5.Display.fillRect(x - 4, y + 4, 8, 3, bone);
    for (int i = 0; i < 3; i++)
      M5.Display.drawFastVLine(x - 2 + i * 2, y + 5, 2, C_BONE_D);
    M5.Display.fillCircle(x - 3, y + 1, 2, C_BLACK);
    M5.Display.fillCircle(x + 3, y + 1, 2, C_BLACK);
    M5.Display.fillCircle(x - 3, y + 1, 1, eyeCol);
    M5.Display.fillCircle(x + 3, y + 1, 1, eyeCol);
    M5.Display.drawPixel(x, y + 4, C_BLACK);
  } else if (dir == DIR_UP) {
    M5.Display.drawArc(x, y, 4, 3, 200, 340, C_BONE_D);  // rachadura
    M5.Display.drawPixel(x + 2, y - 3, C_BONE_D);
  } else {  // perfil
    int s = (dir == DIR_RIGHT) ? 1 : -1;
    M5.Display.fillRect(x + (s > 0 ? 0 : -4), y + 4, 5, 3, bone);
    M5.Display.fillCircle(x + s * 3, y + 1, 2, C_BLACK);
    M5.Display.fillCircle(x + s * 3, y + 1, 1, eyeCol);
  }
  if (flameTop) {
    int flick = (millis() / 120) % 2;
    M5.Display.fillTriangle(x - 2, y - 6, x + 2, y - 6,
                            x, y - 11 - flick, C_FLAME2);
    M5.Display.fillCircle(x, y - 7, 1, C_BONE);
  }
}

static void drawVela(int x, int y, Dir dir, bool walking, bool hurt) {
  int bob = walking ? ((millis() / 130) % 2) : 0;
  int sway = walking ? ((millis() / 130) % 2 ? 1 : -1) : 0;
  uint16_t bone = hurt ? C_BLOOD : C_BONE;
  M5.Display.fillEllipse(x, y + 1, 6, 2, RGB565(6, 7, 8));  // sombra
  // manto (corpo visto de cima)
  M5.Display.fillTriangle(x - 7 + sway, y + 1, x + 7 - sway, y + 1,
                          x, y - 9 - bob, C_CLOAK);
  M5.Display.fillEllipse(x, y - 6 - bob, 6, 4, C_CLOAK);
  M5.Display.drawLine(x - 7 + sway, y + 1, x, y - 9 - bob,
                      RGB565(62, 70, 64));  // borda do manto
  M5.Display.drawLine(x + 7 - sway, y + 1, x, y - 9 - bob,
                      RGB565(62, 70, 64));
  if (dir == DIR_UP)  // capuz cobre a nuca
    M5.Display.fillEllipse(x, y - 11 - bob, 7, 5, RGB565(36, 43, 41));
  drawSkullHead(x, y - 12 - bob, dir, bone, C_EYE, true);
  if (walking) {  // pezinhos alternando
    int step = (millis() / 130) % 2;
    M5.Display.fillRect(x - 5, y + (step ? 0 : 2), 3, 2, C_BLACK);
    M5.Display.fillRect(x + 3, y + (step ? 2 : 0), 3, 2, C_BLACK);
  }
  // setinha da direcao (ajuda no controle de 2 botoes)
  int ax = x, ay = y;
  if (dir == DIR_DOWN) ay += 6;
  else if (dir == DIR_UP) ay -= 22;
  else if (dir == DIR_LEFT) ax -= 11;
  else ax += 11;
  M5.Display.fillCircle(ax, ay, 1, C_FLAME2);
}

static void drawGhostTop(int x, int y, bool guardian, float seed) {
  int wave = (int)(sinf(millis() / 260.0f + seed) * 2.0f);
  y += wave - 6;
  uint16_t body = guardian ? RGB565(49, 53, 58) : C_GHOST;
  int r = guardian ? 11 : 8;
  M5.Display.fillEllipse(x, y + r + 4, r - 2, 2, RGB565(6, 7, 8));
  M5.Display.fillEllipse(x, y, r, r + 1, body);
  M5.Display.fillRect(x - r, y, r * 2, r - 2, body);
  for (int i = 0; i < 4; i++)
    M5.Display.fillTriangle(x - r + i * (r / 2), y + r - 2,
                            x - r + (i + 1) * (r / 2), y + r - 2,
                            x - r + i * (r / 2) + r / 4, y + r + 3, body);
  M5.Display.fillCircle(x - r / 2, y - 1, 2, C_BLACK);
  M5.Display.fillCircle(x + r / 2, y - 1, 2, C_BLACK);
  if (guardian) {
    M5.Display.fillCircle(x - r / 2, y - 1, 1, C_EYE);
    M5.Display.fillCircle(x + r / 2, y - 1, 1, C_EYE);
    M5.Display.fillTriangle(x - 8, y - r - 1, x - 3, y - r - 1, x - 5, y - r - 8, C_GOLD);
    M5.Display.fillTriangle(x - 3, y - r - 1, x + 3, y - r - 1, x,     y - r - 10, C_GOLD);
    M5.Display.fillTriangle(x + 3, y - r - 1, x + 8, y - r - 1, x + 5, y - r - 8, C_GOLD);
  }
  M5.Display.fillEllipse(x, y + 4, 2, 3, C_BLACK);
}

static void drawNpcTop(int x, int y, uint8_t idx) {
  uint16_t robe = idx == 0 ? RGB565(62, 44, 32)
                : idx == 1 ? RGB565(34, 48, 56) : RGB565(50, 36, 30);
  M5.Display.fillEllipse(x, y + 1, 6, 2, RGB565(6, 7, 8));
  M5.Display.fillTriangle(x - 7, y + 1, x + 7, y + 1, x, y - 8, robe);
  M5.Display.fillEllipse(x, y - 5, 6, 4, robe);
  drawSkullHead(x, y - 11, DIR_DOWN, C_BONE_D, C_FLAME, false);
  if (idx == 0) M5.Display.drawArc(x, y - 12, 7, 5, 180, 360, RGB565(110, 72, 48));
  else if (idx == 1) {
    M5.Display.fillRect(x + 5, y - 4, 7, 5, RGB565(92, 32, 32));
    M5.Display.drawFastHLine(x + 6, y - 2, 5, C_BONE);
  } else {
    M5.Display.drawLine(x + 6, y + 1, x + 11, y - 8, C_BONE_D);
    M5.Display.fillRect(x + 8, y - 11, 6, 4, RGB565(92, 96, 94));
  }
}

static void drawFlameSoul(int x, int y, float seed) {
  int bob = (int)(sinf(millis() / 280.0f + seed) * 2.0f);
  M5.Display.fillEllipse(x, y + 6, 4, 1, RGB565(6, 7, 8));
  M5.Display.fillEllipse(x, y - 4 + bob, 4, 6, C_FLAME);
  M5.Display.fillEllipse(x, y - 2 + bob, 2, 3, C_BONE);
  if ((millis() / 300 + (int)seed) % 3 == 0)
    M5.Display.drawPixel(x + 5, y - 9 + bob, C_FLAME);
}

static void drawKeyItem(int x, int y) {
  int bob = (int)(sinf(millis() / 300.0f) * 2.0f);
  M5.Display.fillEllipse(x, y + 5, 5, 1, RGB565(6, 7, 8));
  M5.Display.drawCircle(x - 4, y - 4 + bob, 4, C_GOLD);
  M5.Display.drawFastHLine(x, y - 4 + bob, 9, C_GOLD);
  M5.Display.drawFastVLine(x + 6, y - 4 + bob, 4, C_GOLD);
  M5.Display.drawFastVLine(x + 9, y - 4 + bob, 5, C_GOLD);
}

static void drawSignPost(int x, int y) {
  M5.Display.fillRect(x - 1, y - 8, 3, 9, C_TRUNK);
  M5.Display.fillRoundRect(x - 7, y - 15, 14, 8, 2, RGB565(72, 54, 38));
  M5.Display.drawFastHLine(x - 5, y - 12, 10, C_BONE);
  M5.Display.drawFastHLine(x - 5, y - 9, 7, C_BONE_D);
}

// ---------- Telas ----------
static void clampCam() {
  if (camX < 0) camX = 0;
  if (camY < 0) camY = 0;
  if (camX > WORLD_W - SCR_W) camX = WORLD_W - SCR_W;
  if (camY > WORLD_H - SCR_H) camY = WORLD_H - SCR_H;
}
static void followCam() {
  float tx = px - SCR_W / 2, ty = py - SCR_H / 2;
  camX += (tx - camX) * 0.18f;   // scroll suave
  camY += (ty - camY) * 0.18f;
  clampCam();
}

static void drawMenu() {
  // fundo: o cemiterio visto de cima, camera passeando devagar
  camX = 20 + (millis() / 90) % 120;
  camY = 250;
  clampCam();
  drawWorld();
  drawVela(52, 96, DIR_RIGHT, false, false);
  drawGhostTop(204, 66, false, 1.0f);
  drawFlameSoul(168, 104, 3.0f);
  drawFlameSoul(88, 66, 5.0f);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(3);
  M5.Display.setTextColor(C_BLACK);
  M5.Display.drawString("CRYPTBOUND", 121, 25);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("CRYPTBOUND", 120, 24);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_FLAME);
  M5.Display.drawString("Souls of the Hollow Crypt", 120, 42);
  M5.Display.fillRoundRect(62, 52, 116, 76, 7, RGB565(6, 7, 8));
  M5.Display.drawRoundRect(62, 52, 116, 76, 7, RGB565(58, 60, 58));
  const char* items[5] = {"Continuar", "Novo jogo", "Capitulos", "Som", "WiFi controle"};
  for (int i = 0; i < 5; i++) {
    int y = 62 + i * 14;
    bool sel = (menuSel == i);
    if (sel) M5.Display.fillRoundRect(68, y - 7, 104, 14, 4, RGB565(62, 17, 21));
    M5.Display.setTextColor(sel ? C_BONE : C_MUTED);
    char buf[28];
    if (i == 3) snprintf(buf, sizeof(buf), "Som: %s", soundOn ? "ON" : "OFF");
    else if (i == 4) snprintf(buf, sizeof(buf), "WiFi controle: %s", wifiOn ? "ON" : "OFF");
    else snprintf(buf, sizeof(buf), "%s", items[i]);
    M5.Display.drawString(buf, 120, y);
  }
  M5.Display.setTextColor(C_BONE);
  if (wifiRunning)
    M5.Display.drawString("Celular: rede CRYPTBOUND-CTRL", 120, 130);
  else
    M5.Display.drawString("BtnB troca   BtnA confirma", 120, 130);
}

static void drawChapters() {
  camX = 20; camY = 250; clampCam();
  drawWorld();
  M5.Display.fillRoundRect(16, 12, 208, 104, 8, RGB565(6, 7, 8));
  M5.Display.drawRoundRect(16, 12, 208, 104, 8, RGB565(58, 60, 58));
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("Capitulos", 120, 28);
  M5.Display.setTextSize(1);
  for (int i = 0; i < N_ZONES; i++) {
    int y = 56 + i * 22;
    bool sel = (chapterSel == i);
    bool locked = i > unlockedZone;
    if (sel) M5.Display.fillRoundRect(24, y - 9, 192, 18, 5, RGB565(62, 17, 21));
    M5.Display.setTextColor(locked ? RGB565(82, 82, 78) : (sel ? C_BONE : C_MUTED));
    char buf[52];
    snprintf(buf, sizeof(buf), "%s%s", ZONE_TITLE[i], locked ? " [trancado]" : "");
    M5.Display.drawString(buf, 120, y);
  }
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("BtnB troca   BtnA joga", 120, 128);
}

static void drawDialogBox(const char* title, const char* line, uint16_t accent) {
  M5.Display.fillRoundRect(12, 94, 216, 36, 6, RGB565(6, 7, 8));
  M5.Display.drawRoundRect(12, 94, 216, 36, 6, accent);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(1);
  if (title) {
    M5.Display.setTextColor(C_GOLD);
    M5.Display.drawString(title, 120, 102);
  }
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString(line, 120, title ? 114 : 108);
  M5.Display.setTextColor(C_MUTED);
  M5.Display.drawString("BtnA >", 216, 124);
}

static void drawCutscene() {
  uint8_t z = cutIsOutro ? 2 : curZone;
  camX = ZONE_SPAWN[z][0] * TILE - 60;
  camY = ZONE_SPAWN[z][1] * TILE - 70;
  clampCam();
  drawWorld();
  drawVela(48, 88, DIR_RIGHT, false, false);
  if (z == 2 && !cutIsOutro) drawGhostTop(194, 76, true, 0.0f);
  else drawGhostTop(194, 70, false, 2.0f);
  drawFlameSoul(120, 88, 1.0f);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_GOLD);
  M5.Display.drawString(cutIsOutro ? "Final" : ZONE_TITLE[z], 120, 14);
  const char* line = cutIsOutro ? OUTRO[cutLine] : INTRO[z][cutLine];
  drawDialogBox(nullptr, line, C_FLAME);
}

static uint16_t minimapCol(char c) {
  switch (c) {
    case '#': case 'f': return C_WALL;
    case ',': return C_GRASS;
    case '+': return C_PATH;
    case '~': return C_WATER;
    case '=': return RGB565(72, 54, 38);
    case 'A': return C_TREE;
    case 'D': case 'E': return tileSolid(c) ? C_BLOOD : C_GOLD;
    case '@': return C_GOLD;
    default: return C_FLOOR;
  }
}
static void drawMap() {
  M5.Display.fillScreen(RGB565(7, 8, 9));
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("Mapa do Mundo - Cripta", 120, 8);
  const int s = 3;  // 64x40 tiles -> 192x120 px
  const int ox = (SCR_W - MAP_W * s) / 2, oy = 14;
  for (int ty = 0; ty < MAP_H; ty++)
    for (int tx = 0; tx < MAP_W; tx++)
      M5.Display.fillRect(ox + tx * s, oy + ty * s, s, s,
                          minimapCol(tileAt(tx, ty)));
  // chamas restantes e chaves (so onde ja explorou a regiao)
  for (int i = 0; i < TOTAL_FLAMES; i++) {
    if (flamesMask & (1u << i)) continue;
    int8_t r = regionAt(FLAMES[i].tx * TILE + 8, FLAMES[i].ty * TILE + 8);
    if (r < 0 || !(visitedMask & (1u << r))) continue;
    M5.Display.fillCircle(ox + FLAMES[i].tx * s + 1, oy + FLAMES[i].ty * s + 1,
                          1, C_FLAME);
  }
  for (int k = 0; k < 2; k++) {
    if (keysMask & (1u << k)) continue;
    M5.Display.fillCircle(ox + KEY_TILE[k][0] * s + 1,
                          oy + KEY_TILE[k][1] * s + 1, 2, C_GOLD);
  }
  // Vela piscando
  if ((millis() / 300) % 2 == 0)
    M5.Display.fillCircle(ox + (int)(px / TILE) * s + 1,
                          oy + (int)(py / TILE) * s + 1, 2, C_EYE);
  char buf[64];
  snprintf(buf, sizeof(buf), "%s - almas %d/%d - BtnA volta",
           curRegion >= 0 ? REGIONS[curRegion].name : "Cripta",
           flamesTotal(), TOTAL_FLAMES);
  M5.Display.setTextColor(C_GOLD);
  M5.Display.drawString(buf, 120, 130);
}

static void drawPlay() {
  followCam();
  drawWorld();
  // itens no chao
  for (int i = 0; i < TOTAL_FLAMES; i++) {
    if (flamesMask & (1u << i)) continue;
    int sx = FLAMES[i].tx * TILE + 8 - (int)camX;
    int sy = FLAMES[i].ty * TILE + 10 - (int)camY;
    if (sx > -12 && sx < SCR_W + 12 && sy > -16 && sy < SCR_H + 12)
      drawFlameSoul(sx, sy, (float)i * 1.7f);
  }
  for (int k = 0; k < 2; k++) {
    if (keysMask & (1u << k)) continue;
    int sx = KEY_TILE[k][0] * TILE + 8 - (int)camX;
    int sy = KEY_TILE[k][1] * TILE + 10 - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -16 && sy < SCR_H + 16)
      drawKeyItem(sx, sy);
  }
  for (int i = 0; i < 3; i++) {
    int sx = SIGNS[i].tx * TILE + 8 - (int)camX;
    int sy = SIGNS[i].ty * TILE + 14 - (int)camY;
    if (sx > -16 && sx < SCR_W + 16 && sy > -20 && sy < SCR_H + 16)
      drawSignPost(sx, sy);
  }
  // entidades ordenadas por Y (quem esta mais ao sul desenha por cima)
  struct Ent { uint8_t kind; int8_t idx; float y; };
  Ent ents[1 + 3 + MAX_GHOST];
  int n = 0;
  ents[n++] = {0, 0, py};
  for (int i = 0; i < 3; i++)
    ents[n++] = {1, (int8_t)i, (float)(NPCS[i].ty * TILE + 14)};
  for (int i = 0; i < MAX_GHOST; i++)
    if (ghosts[i].alive) ents[n++] = {2, (int8_t)i, ghosts[i].y};
  for (int i = 1; i < n; i++) {
    Ent e = ents[i];
    int j = i - 1;
    while (j >= 0 && ents[j].y > e.y) { ents[j + 1] = ents[j]; j--; }
    ents[j + 1] = e;
  }
  bool hurt = millis() < hurtUntil;
  for (int i = 0; i < n; i++) {
    if (ents[i].kind == 0) {
      if (!hurt || (millis() / 90) % 2 == 0)
        drawVela((int)px - (int)camX, (int)py - (int)camY,
                 facing, walkingNow, hurt);
    } else if (ents[i].kind == 1) {
      int sx = NPCS[ents[i].idx].tx * TILE + 8 - (int)camX;
      int sy = NPCS[ents[i].idx].ty * TILE + 14 - (int)camY;
      if (sx > -20 && sx < SCR_W + 20 && sy > -24 && sy < SCR_H + 20)
        drawNpcTop(sx, sy, (uint8_t)ents[i].idx);
    } else {
      Ghost& g = ghosts[ents[i].idx];
      int sx = (int)g.x - (int)camX, sy = (int)g.y - (int)camY;
      if (sx > -24 && sx < SCR_W + 24 && sy > -28 && sy < SCR_H + 24)
        drawGhostTop(sx, sy, g.guardian, (float)ents[i].idx * 2.1f);
    }
  }
  // arco do ataque com a chama
  if (millis() < swingUntil) {
    int sx = (int)px - (int)camX, sy = (int)py - (int)camY - 8;
    int dx = facing == DIR_LEFT ? -14 : facing == DIR_RIGHT ? 14 : 0;
    int dy = facing == DIR_UP ? -14 : facing == DIR_DOWN ? 12 : 0;
    M5.Display.fillCircle(sx + dx, sy + dy, 5, C_FLAME2);
    M5.Display.fillCircle(sx + dx, sy + dy, 2, C_BONE);
  }
  updateParticles();
  // HUD
  M5.Display.fillRoundRect(2, 2, 162, 14, 4, RGB565(6, 7, 8));
  for (int i = 0; i < lives; i++)
    M5.Display.fillCircle(10 + i * 12, 9, 4, C_BLOOD);
  M5.Display.setTextDatum(middle_left);
  M5.Display.setTextSize(1);
  char buf[40];
  snprintf(buf, sizeof(buf), "almas %d/%d", flamesTotal(), TOTAL_FLAMES);
  M5.Display.setTextColor(C_FLAME);
  M5.Display.drawString(buf, 48, 9);
  if (keysMask) {
    M5.Display.setTextColor(C_GOLD);
    M5.Display.drawString(keysMask == 3 ? "chaves 2" : "chave 1", 108, 9);
  }
  if (millis() < toastUntil) {
    M5.Display.setTextDatum(middle_center);
    M5.Display.fillRoundRect(40, 18, 160, 14, 4, RGB565(6, 7, 8));
    M5.Display.setTextColor(C_GOLD);
    M5.Display.drawString(toast, 120, 25);
  }
}

static void drawMessage(const char* title, const char* sub, uint16_t col) {
  camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  drawWorld();
  drawVela(120, 78, DIR_DOWN, false, false);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(C_BLACK);
  M5.Display.drawString(title, 121, 31);
  M5.Display.setTextColor(col);
  M5.Display.drawString(title, 120, 30);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString(sub, 120, 98);
  M5.Display.drawString("BtnA continua", 120, 118);
}

// ---------- Logica ----------
static float dist2(float ax, float ay, float bx, float by) {
  float dx = ax - bx, dy = ay - by;
  return dx * dx + dy * dy;
}
static void facingVec(float& dx, float& dy) {
  dx = facing == DIR_LEFT ? -1 : facing == DIR_RIGHT ? 1 : 0;
  dy = facing == DIR_UP ? -1 : facing == DIR_DOWN ? 1 : 0;
}

static void hurtPlayer(float fromX, float fromY) {
  if (millis() < hurtUntil) return;
  lives--;
  hurtUntil = millis() + 1300;
  sfx(140, 180);
  burst(px, py - 8, C_BLOOD, 6);
  // empurrao para longe do perigo
  float dx = px - fromX, dy = py - fromY;
  float len = sqrtf(dx * dx + dy * dy);
  if (len < 0.1f) { dx = 0; dy = 1; len = 1; }
  float nx = px + dx / len * 14, ny = py + dy / len * 14;
  if (boxFree(nx, py)) px = nx;
  if (boxFree(px, ny)) py = ny;
  if (lives <= 0) {
    state = ST_DEAD;
    stateMs = millis();
    sfx(196, 320);
  }
}

// BtnA: interagir se houver algo na frente; senao, atacar.
static void interactOrAttack() {
  float fx, fy;
  facingVec(fx, fy);
  float frontX = px + fx * 14, frontY = py + fy * 14;
  // NPCs
  for (int i = 0; i < 3; i++) {
    float nx = NPCS[i].tx * TILE + 8, ny = NPCS[i].ty * TILE + 12;
    if (dist2(frontX, frontY, nx, ny) < 20 * 20 ||
        dist2(px, py, nx, ny) < 16 * 16) {
      dialogKind = 0; dialogIdx = i; dialogLine = 0;
      state = ST_DIALOG;
      sfx(587, 80);
      return;
    }
  }
  // placas
  for (int i = 0; i < 3; i++) {
    float nx = SIGNS[i].tx * TILE + 8, ny = SIGNS[i].ty * TILE + 12;
    if (dist2(frontX, frontY, nx, ny) < 20 * 20) {
      dialogKind = 1; dialogIdx = i; dialogLine = 0;
      state = ST_DIALOG;
      sfx(494, 70);
      return;
    }
  }
  // altar do trono
  float ax = 60 * TILE + 8, ay = 20 * TILE + 8;
  if (dist2(px, py, ax, ay) < 30 * 30) {
    if (flamesTotal() >= FLAMES_FOR_THRONE) {
      finished = true;
      saveProgress();
      cutIsOutro = true; cutLine = 0;
      state = ST_CUTSCENE;
      sfx(784, 220);
    } else {
      char buf[44];
      snprintf(buf, sizeof(buf), "O altar pede %d almas (voce: %d)",
               FLAMES_FOR_THRONE, flamesTotal());
      showToast(buf);
      sfx(220, 140);
    }
    return;
  }
  // ataque com a chama
  swingUntil = millis() + 180;
  sfx(720, 60);
  for (int i = 0; i < MAX_GHOST; i++) {
    if (!ghosts[i].alive) continue;
    float gx = ghosts[i].x, gy = ghosts[i].y;
    float reach = ghosts[i].guardian ? 30 : 26;
    if (dist2(frontX, frontY - 6, gx, gy - 6) < reach * reach) {
      if (ghosts[i].guardian && flamesTotal() < FLAMES_FOR_THRONE) {
        showToast("O Guardiao nao apaga assim...");
        sfx(180, 160);
        burst(gx, gy - 8, C_GHOST, 5);
      } else {
        ghosts[i].alive = false;
        sfx(980, 100);
        burst(gx, gy - 8, C_GHOST, 10);
        showToast(ghosts[i].guardian ? "O Guardiao recuou!"
                                    : "Fantasma libertado!");
      }
    }
  }
}

static void updateGhosts() {
  unsigned long now = millis();
  for (int i = 0; i < MAX_GHOST; i++) {
    Ghost& g = ghosts[i];
    if (!g.alive) continue;
    float d2 = dist2(px, py, g.x, g.y);
    float vx = 0, vy = 0;
    float speed = g.guardian ? 0.55f : 0.42f;
    if (d2 < 62 * 62 && d2 > 4) {  // persegue devagar quando perto
      float len = sqrtf(d2);
      vx = (px - g.x) / len * speed;
      vy = (py - g.y) / len * speed;
    } else {  // vagueia em volta de casa
      if (now >= g.nextTurnMs) {
        g.dir = (int8_t)((g.dir + 1 + (now / 700 + i) % 3) % 4);
        g.nextTurnMs = now + 1100 + ((now + i * 613) % 900);
      }
      if (dist2(g.x, g.y, g.hx, g.hy) > 52 * 52) {  // volta pra casa
        float len = sqrtf(dist2(g.x, g.y, g.hx, g.hy));
        vx = (g.hx - g.x) / len * speed;
        vy = (g.hy - g.y) / len * speed;
      } else {
        vx = g.dir == DIR_LEFT ? -speed : g.dir == DIR_RIGHT ? speed : 0;
        vy = g.dir == DIR_UP ? -speed : g.dir == DIR_DOWN ? speed : 0;
      }
    }
    if (boxFree(g.x + vx, g.y)) g.x += vx;
    else g.nextTurnMs = 0;
    if (boxFree(g.x, g.y + vy)) g.y += vy;
    else g.nextTurnMs = 0;
    if (d2 < 13 * 13) hurtPlayer(g.x, g.y);
  }
}

static void updatePlay() {
  // mapa: START no celular ou segurar A+B
  if (inStart) { state = ST_MAP; sfx(660, 70); return; }
  if (heldA && heldB) {
    if (!bothHeldSince) bothHeldSince = millis();
    if (millis() - bothHeldSince > 550) {
      bothHeldSince = 0;
      state = ST_MAP;
      sfx(660, 70);
      return;
    }
  } else bothHeldSince = 0;

  // BtnB: toque gira 90 graus; segurar anda na direcao que olha
  if (inB) { bDownMs = millis(); bWasHeld = true; }
  if (bWasHeld && !heldB) {
    if (millis() - bDownMs < 220) {
      facing = (Dir)((facing + 3) % 4);  // DOWN->RIGHT->UP->LEFT (horario)
      sfx(500, 40);
    }
    bWasHeld = false;
  }

  float mx = 0, my = 0;
  if (vLeft || vRight || vUp || vDown) {  // direcional do celular
    mx = (vRight ? 1 : 0) - (vLeft ? 1 : 0);
    my = (vDown ? 1 : 0) - (vUp ? 1 : 0);
    if (mx && my) { mx *= 0.7071f; my *= 0.7071f; }
    if (fabsf(mx) > fabsf(my)) facing = mx > 0 ? DIR_RIGHT : DIR_LEFT;
    else if (my) facing = my > 0 ? DIR_DOWN : DIR_UP;
  } else if (heldB && millis() - bDownMs >= 160) {
    facingVec(mx, my);
  }
  walkingNow = (mx != 0 || my != 0);
  if (walkingNow) {
    float nx = px + mx * WALK_V, ny = py + my * WALK_V;
    bool moved = false;
    if (boxFree(nx, py)) { px = nx; moved = true; }
    if (boxFree(px, ny)) { py = ny; moved = true; }
    if (!moved) {  // bateu: porta trancada merece aviso
      int tx = (int)((px + mx * 12) / TILE);
      int ty = (int)((py + my * 12) / TILE);
      char c = tileAt(tx, ty);
      if (c == 'D' && millis() > toastUntil)
        showToast("Trancada: ache a chave de pedra");
      else if (c == 'E' && millis() > toastUntil)
        showToast("Trancada: ache a chave do silencio");
    }
  }

  if (inA && !(heldB && millis() - bDownMs > 300)) interactOrAttack();
  if (state != ST_PLAY) return;

  // espinhos
  if (tileAt((int)(px / TILE), (int)(py / TILE)) == '^')
    hurtPlayer(px, py + 10);

  // chamas das almas
  for (int i = 0; i < TOTAL_FLAMES; i++) {
    if (flamesMask & (1u << i)) continue;
    float fx = FLAMES[i].tx * TILE + 8, fy = FLAMES[i].ty * TILE + 10;
    if (dist2(px, py, fx, fy) < 13 * 13) {
      flamesMask |= (1u << i);
      burst(fx, fy - 6, C_FLAME, 9);
      sfx(880, 110);
      char buf[44];
      snprintf(buf, sizeof(buf), "Alma reacendida! %d/%d",
               flamesTotal(), TOTAL_FLAMES);
      showToast(buf);
      saveProgress();
    }
  }
  // chaves
  for (int k = 0; k < 2; k++) {
    if (keysMask & (1u << k)) continue;
    float kx = KEY_TILE[k][0] * TILE + 8, ky = KEY_TILE[k][1] * TILE + 10;
    if (dist2(px, py, kx, ky) < 14 * 14) {
      keysMask |= (1u << k);
      sfx(1046, 170);
      burst(kx, ky - 6, C_GOLD, 11);
      showToast(k == 0 ? "Chave de pedra! A porta a leste abre"
                       : "Chave do silencio! O trono espera");
      saveProgress();
    }
  }

  updateGhosts();

  // regiao / capitulo novos
  int8_t r = regionAt(px, py);
  if (r >= 0 && r != curRegion) {
    curRegion = r;
    if (!(visitedMask & (1u << r))) {
      visitedMask |= (1u << r);
      saveProgress();
    }
    showToast(REGIONS[r].name);
  }
  uint8_t z = zoneAt(px);
  if (z != curZone) {
    bool novo = z > curZone && z > unlockedZone;
    curZone = z;
    if (z > unlockedZone) unlockedZone = z;
    saveProgress();
    if (novo) {  // entrou num capitulo novo: cutscene
      cutLine = 0; cutIsOutro = false;
      state = ST_CUTSCENE;
      stateMs = millis();
      sfx(392, 120);
    }
  }
}

// ---------- Setup / loop ----------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Speaker.begin();
  M5.Speaker.setVolume(150);
  memset(parts, 0, sizeof(parts));
  loadProgress();
  resetGhosts();
  curZone = zoneAt(px);
  curRegion = regionAt(px, py);
  camX = px - SCR_W / 2;
  camY = py - SCR_H / 2;
  clampCam();
  chapterSel = unlockedZone;
  if (wifiOn) wifiStart();
  state = ST_MENU;
  stateMs = millis();
}

void loop() {
  M5.update();
  wifiTick();
  pollInput();
  musicTick();

  switch (state) {
    case ST_MENU:
      if (inB || inDown) { menuSel = (menuSel + 1) % 5; sfx(440, 40); }
      if (inUp) { menuSel = (menuSel + 4) % 5; sfx(440, 40); }
      if (inA) {
        sfx(660, 60);
        if (menuSel == 0) {  // continuar de onde parou (posicao salva)
          lives = 3;
          resetGhosts();
          curZone = zoneAt(px);
          curRegion = regionAt(px, py);
          camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
          showToast(curRegion >= 0 ? REGIONS[curRegion].name : "Cripta");
          state = ST_PLAY;
        } else if (menuSel == 1) {  // novo jogo zera o save
          flamesMask = 0; keysMask = 0; visitedMask = 0;
          unlockedZone = 0; finished = false;
          startZone(0, true);
        } else if (menuSel == 2) {
          chapterSel = unlockedZone;
          state = ST_CHAPTERS;
        } else if (menuSel == 3) {
          soundOn = !soundOn;
          saveProgress();
          if (!soundOn) M5.Speaker.stop();
        } else {
          wifiOn = !wifiOn;
          saveProgress();
          if (wifiOn) wifiStart(); else wifiStop();
        }
      }
      drawMenu();
      break;

    case ST_CHAPTERS:
      if (inB || inDown) { chapterSel = (chapterSel + 1) % N_ZONES; sfx(440, 40); }
      if (inUp) { chapterSel = (chapterSel + N_ZONES - 1) % N_ZONES; sfx(440, 40); }
      if (inA) {
        if (chapterSel <= unlockedZone) { sfx(660, 60); startZone(chapterSel, true); }
        else sfx(160, 120);
      }
      drawChapters();
      break;

    case ST_CUTSCENE:
      if (inA) {
        sfx(440, 40);
        if (++cutLine >= 5) {
          state = cutIsOutro ? ST_MENU : ST_PLAY;
          stateMs = millis();
        }
      }
      drawCutscene();
      break;

    case ST_DIALOG:
      if (inA) {
        sfx(440, 40);
        if (++dialogLine >= 4) state = ST_PLAY;
      }
      drawPlay();
      if (dialogLine < 4 && dialogIdx >= 0) {
        if (dialogKind == 0)
          drawDialogBox(NPCS[dialogIdx].name,
                        NPCS[dialogIdx].lines[dialogLine], C_FLAME);
        else
          drawDialogBox(SIGNS[dialogIdx].title,
                        SIGNS[dialogIdx].lines[dialogLine], C_GOLD);
      }
      break;

    case ST_MAP:
      if (inA || inStart) { sfx(660, 60); state = ST_PLAY; }
      drawMap();
      break;

    case ST_PLAY:
      updatePlay();
      if (state == ST_PLAY || state == ST_DIALOG) drawPlay();
      break;

    case ST_DEAD:
      drawMessage("A chama apagou...", "Mas a cripta espera voce.", C_BLOOD);
      if (inA && millis() - stateMs > 400) {
        lives = 3;
        resetGhosts();
        placeAtZone(curZone);
        state = ST_PLAY;
      }
      break;
  }
  delay(16);
}
