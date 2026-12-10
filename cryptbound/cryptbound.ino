// ============================================================
//  CRYPTBOUND - A Cripta das Almas
//  Jogo 2D modo historia, com MAPA exploravel, para o
//  M5StickS3 (ESP32-S3, tela 240x135 landscape, 2 botoes).
//
//  A caveirinha Vela acorda numa cripta onde o Guardiao do
//  Silencio apagou todas as almas. Explore 10 salas ligadas
//  em 3 zonas (capitulos), reacenda as chamas escondidas,
//  ache as chaves, converse com os mortos e chegue ao trono.
//
//  Controles (pensados para 2 botoes):
//    Segurar BtnB ....... andar (na direcao que Vela olha)
//    Toque duplo BtnB ... virar de direcao
//    BtnA ............... pular (2x no ar = pulo duplo)
//    Pular num fantasma . derrota o fantasma e quica
//    Segurar A+B ........ abrir o mapa da cripta
//    Nos dialogos ....... BtnA avanca
//
//  Trilha original em re menor no menu/mapa + efeitos no jogo,
//  sintetizados com M5.Speaker.tone. Arte, historia, mapa e
//  personagens 100% originais, desenhados por codigo.
//  Progresso salvo em NVS: sala, chamas, chaves, salas
//  visitadas, zona liberada e som.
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
  ST_DIALOG, ST_DEAD, ST_CLEAR, ST_ENDING
};

struct Platform { int16_t x, y, w; };
struct Spike    { int16_t x, w; };
struct Flame    { int16_t x, y; uint8_t id; };       // id global p/ save
struct Ghost    { float x, y, x0, x1, speed; int8_t dir; bool alive; };
struct Note     { float freq; uint16_t durMs; uint16_t gapMs; };
struct Particle { float x, y, vx, vy; uint16_t col; uint8_t life; };

struct RoomDef {
  const char* name;
  uint8_t zone;              // 0,1,2 = capitulo
  int8_t gx, gy;             // posicao no minimapa
  int8_t left, right, up, down;  // salas vizinhas (-1 = parede)
  int8_t lockKey;            // chave necessaria p/ ENTRAR (-1 nenhuma)
  uint16_t skyTop, skyBot, groundCol, accentCol;
};

// ---------- Constantes ----------
static const int SCR_W = 240;
static const int SCR_H = 135;
static const int GROUND_Y = 116;
static const int ROOM_W = 480;
static const float GRAVITY = 0.55f;
static const float JUMP_V = -7.6f;
static const float WALK_V = 1.7f;
static const int N_ROOMS = 10;
static const int N_ZONES = 3;
static const int MAX_PLAT = 10;
static const int MAX_SPIKE = 5;
static const int MAX_FLAME = 4;
static const int MAX_GHOST = 4;
static const int MAX_PART = 28;
static const int TOTAL_FLAMES = 14;
static const int FLAMES_FOR_THRONE = 8;

#define RGB565(r, g, b) \
  ((uint16_t)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | ((b) >> 3)))
static const uint16_t C_BLACK  = RGB565(8, 6, 14);
static const uint16_t C_BONE   = RGB565(232, 224, 205);
static const uint16_t C_BONE_D = RGB565(150, 140, 125);
static const uint16_t C_BLOOD  = RGB565(178, 24, 32);
static const uint16_t C_EYE    = RGB565(255, 60, 48);
static const uint16_t C_FLAME  = RGB565(120, 220, 255);
static const uint16_t C_FLAME2 = RGB565(255, 190, 80);
static const uint16_t C_GHOST  = RGB565(170, 200, 230);
static const uint16_t C_MUTED  = RGB565(140, 128, 150);
static const uint16_t C_GOLD   = RGB565(240, 200, 90);
static const uint16_t C_CLOAK  = RGB565(52, 34, 82);

// ---------- O mapa da cripta ----------
//  [2 Tumulo Secreto]   [5 Biblioteca]  [7 Santuario]
//  [0 Entrada][1 Salao][3 Porta][4 Corredor][6 Poco][8 Antecamara][9 Trono]
static const RoomDef ROOMS[N_ROOMS] = {
  // nome              zona gx gy  L   R   U   D  chave  cores
  {"Entrada da Cripta", 0, 0, 1, -1,  1, -1, -1, -1,
   RGB565(16,12,34), RGB565(38,24,54), RGB565(52,40,66), C_FLAME},
  {"Salao das Velas",   0, 1, 1,  0,  3,  2, -1, -1,
   RGB565(18,12,36), RGB565(44,26,56), RGB565(56,42,68), C_FLAME2},
  {"Tumulo Secreto",    0, 1, 0, -1, -1, -1,  1, -1,
   RGB565(10,10,26), RGB565(30,20,44), RGB565(44,34,58), C_GOLD},
  {"Porta de Pedra",    0, 2, 1,  1,  4, -1, -1,  0,
   RGB565(20,12,30), RGB565(46,26,48), RGB565(58,40,60), C_FLAME},
  {"Corredor das Velas",1, 3, 1,  3,  6,  5, -1, -1,
   RGB565(26,10,22), RGB565(58,22,38), RGB565(66,36,44), C_FLAME2},
  {"Biblioteca Morta",  1, 3, 0, -1, -1, -1,  4, -1,
   RGB565(14,16,30), RGB565(34,30,52), RGB565(48,42,62), C_FLAME},
  {"Poco das Almas",    1, 4, 1,  4,  8,  7, -1, -1,
   RGB565(10,14,28), RGB565(28,30,52), RGB565(42,44,64), C_FLAME},
  {"Santuario",         1, 4, 0, -1, -1, -1,  6, -1,
   RGB565(22,14,30), RGB565(52,30,50), RGB565(62,42,60), C_GOLD},
  {"Antecamara",        2, 5, 1,  6,  9, -1, -1,  1,
   RGB565(12,8,24),  RGB565(36,16,40), RGB565(48,34,58), C_EYE},
  {"Trono do Guardiao", 2, 6, 1,  8, -1, -1, -1, -1,
   RGB565(8,8,20),   RGB565(30,14,34), RGB565(40,30,52), C_EYE},
};
static const char* ZONE_TITLE[N_ZONES] = {
  "Capitulo 1 - O Despertar",
  "Capitulo 2 - Corredor das Velas",
  "Capitulo 3 - O Guardiao",
};
static const uint8_t ZONE_START[N_ZONES] = {0, 4, 8};

// Cutscenes de abertura de cada zona (BtnA avanca)
static const char* INTRO[N_ZONES][5] = {
  { "VELA: ...onde estou?",
    "VELA: As almas da cripta",
    "apagaram. Todas elas.",
    "VELA: Vou reacender cada",
    "chama. Uma por uma." },
  { "VELA: O corredor das velas.",
    "VELA: Antes, mil chamas",
    "dancavam aqui.",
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

// NPCs: sala, posicao x, nome e falas
struct NpcDef { int8_t room; int16_t x; const char* name; const char* lines[4]; };
static const NpcDef NPCS[3] = {
  {1, 120, "VELA ANCIA",
   {"VELA ANCIA: Pequena Vela...",
    "A chave de pedra dorme",
    "no tumulo acima do salao.",
    "Suba pelas plataformas!"}},
  {5, 240, "BIBLIOTECARIO",
   {"BIBLIOTECARIO: Shhh...",
    "O Santuario guarda a chave",
    "do silencio, sobre o Poco.",
    "E junte almas, muitas almas."}},
  {8, 150, "FERREIRO DE OSSOS",
   {"FERREIRO: O Guardiao teme",
    "chamas acesas, garota.",
    "Leve 8 almas ao trono",
    "e ele nao te apaga."}},
};

// ---------- Estado ----------
static Preferences prefs;
static GameState state = ST_MENU;
static uint8_t menuSel = 0, chapterSel = 0;
static uint8_t room = 0;
static uint8_t unlockedZone = 0;
static bool finished = false, soundOn = true, wifiOn = true;
static uint32_t flamesMask = 0;    // bit por chama (id global)
static uint8_t keysMask = 0;       // bit por chave
static uint16_t visitedMask = 0;   // bit por sala
static uint8_t cutLine = 0;
static bool cutIsOutro = false;
static int8_t dialogNpc = -1;
static uint8_t dialogLine = 0;
static unsigned long stateMs = 0;
static char toast[40] = "";
static unsigned long toastUntil = 0;

// Jogador
static float px, py, vy;
static int8_t facing = 1;
static uint8_t jumps = 0;
static int8_t lives = 3;
static float camX = 0;
static unsigned long hurtUntil = 0, lastBTapMs = 0, bothHeldSince = 0;
static bool wasGrounded = true;

// Conteudo da sala atual
static Platform plats[MAX_PLAT];  static uint8_t nPlats = 0;
static Spike spikes[MAX_SPIKE];   static uint8_t nSpikes = 0;
static Flame flames[MAX_FLAME];   static uint8_t nFlames = 0;
static Ghost ghosts[MAX_GHOST];   static uint8_t nGhosts = 0;
static int16_t keyX = -1;         // chave nesta sala (-1 nenhuma)
static int8_t keyId = -1;
static Particle parts[MAX_PART];

// ---------- Controle pelo celular (AP + portal cativo) ----------
// O jogo sobe a rede CRYPTBOUND-CTRL e serve um gamepad web.
// Nenhum dado e coletado: a pagina so envia botoes apertados.
// Sem celular/Wi-Fi, os botoes fisicos funcionam igual.
static DNSServer dnsServer;
static WebServer webServer(80);
static bool wifiRunning = false;
// botoes virtuais (celular): estado + borda de subida
static bool vLeft=false, vRight=false, vUp=false, vDown=false;
static bool vA=false, vB=false, vStart=false;
static bool inA=false, inB=false;        // bordas combinadas (fisico+celular)
static bool prevVA=false, prevVB=false, prevVStart=false;
static bool prevVUp=false, prevVDown=false;
static bool inUp=false, inDown=false, inStart=false;

static const char GAMEPAD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>CRYPTBOUND - Controle</title><style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none}
body{margin:0;background:#100c22;color:#e8e0cd;font-family:monospace;
display:flex;flex-direction:column;align-items:center;min-height:100vh;padding:14px}
h1{font-size:26px;letter-spacing:3px;margin:6px 0 0}
p{color:#78dcff;margin:2px 0 14px;font-size:13px}
.pad{display:flex;justify-content:space-between;width:100%;max-width:560px;flex:1;align-items:center}
.dpad{display:grid;grid-template-columns:64px 64px 64px;grid-template-rows:64px 64px 64px;gap:6px}
.btn{background:#342842;border:2px solid #78dcff;border-radius:16px;color:#e8e0cd;
font-size:24px;display:flex;align-items:center;justify-content:center;touch-action:none}
.btn.on{background:#6e1e28;border-color:#ff3c30}
.ab{display:flex;gap:16px;align-items:center}
.round{width:84px;height:84px;border-radius:50%;font-size:30px;font-weight:bold}
#a{border-color:#ffbe50}#b{border-color:#78dcff;margin-top:44px}
#start{margin-top:14px;padding:12px 34px;font-size:16px}
small{color:#8c8096;margin-top:10px}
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
<small>A pula - B anda - direcional move a Vela</small>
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
static void handleRoot() {
  webServer.send_P(200, "text/html", GAMEPAD_HTML);
}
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
// Combina botoes fisicos + celular numa camada so de input.
static void pollInput() {
  inA = M5.BtnA.wasPressed() || (vA && !prevVA) || (vUp && !prevVUp && state != ST_MENU && state != ST_CHAPTERS);
  inB = M5.BtnB.wasPressed() || (vB && !prevVB);
  inUp = (vUp && !prevVUp);
  inDown = (vDown && !prevVDown);
  inStart = (vStart && !prevVStart);
  prevVA = vA; prevVB = vB; prevVStart = vStart;
  prevVUp = vUp; prevVDown = vDown;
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

// ---------- Save ----------
static void saveProgress() {
  prefs.begin("cryptbound", false);
  prefs.putUChar("room", room);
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
  room = prefs.getUChar("room", 0);
  unlockedZone = prefs.getUChar("zone", 0);
  flamesMask = prefs.getUInt("flames", 0);
  keysMask = prefs.getUChar("keys", 0);
  visitedMask = prefs.getUShort("visited", 0);
  finished = prefs.getBool("finished", false);
  soundOn = prefs.getBool("sound", true);
  wifiOn = prefs.getBool("wifi", true);
  prefs.end();
  if (room >= N_ROOMS) room = 0;
  if (unlockedZone >= N_ZONES) unlockedZone = N_ZONES - 1;
}
static int flamesTotal() {
  int n = 0;
  for (int i = 0; i < TOTAL_FLAMES; i++) if (flamesMask & (1u << i)) n++;
  return n;
}
static void showToast(const char* msg) {
  strncpy(toast, msg, sizeof(toast) - 1);
  toast[sizeof(toast) - 1] = 0;
  toastUntil = millis() + 2200;
}

// ---------- Construcao das salas ----------
static void addPlat(int16_t x, int16_t y, int16_t w) {
  if (nPlats < MAX_PLAT) plats[nPlats++] = {x, y, w};
}
static void addSpike(int16_t x, int16_t w) {
  if (nSpikes < MAX_SPIKE) spikes[nSpikes++] = {x, w};
}
static void addFlame(int16_t x, int16_t y, uint8_t id) {
  if (nFlames < MAX_FLAME && !(flamesMask & (1u << id)))
    flames[nFlames++] = {x, y, id};
}
static void addGhost(float x0, float x1, float y, float sp) {
  if (nGhosts < MAX_GHOST) ghosts[nGhosts++] = {x0, y, x0, x1, sp, 1, true};
}

static void buildRoom(uint8_t r) {
  nPlats = nSpikes = nFlames = nGhosts = 0;
  keyX = -1; keyId = -1;
  switch (r) {
    case 0:  // Entrada: tutorial suave
      addPlat(180, 92, 70); addPlat(320, 80, 70);
      addFlame(215, 78, 0); addFlame(430, 96, 1);
      break;
    case 1:  // Salao das Velas (+ NPC, subida secreta)
      addPlat(150, 90, 64); addPlat(260, 70, 64); addPlat(216, 46, 64);
      addPlat(370, 88, 64);
      addSpike(300, 40);
      addFlame(402, 74, 2);
      addGhost(330, 440, 96, 0.45f);
      break;
    case 2:  // Tumulo Secreto: chave de pedra
      addPlat(120, 90, 70); addPlat(300, 90, 70);
      addSpike(215, 50);
      addFlame(155, 76, 3); addFlame(335, 76, 4);
      keyX = 430; keyId = 0;
      break;
    case 3:  // Porta de Pedra
      addPlat(160, 88, 64); addPlat(300, 74, 64);
      addSpike(240, 44); addSpike(390, 44);
      addFlame(332, 60, 5);
      addGhost(180, 300, 96, 0.55f);
      break;
    case 4:  // Corredor das Velas
      addPlat(140, 90, 60); addPlat(270, 70, 60); addPlat(400, 88, 60);
      addSpike(210, 44); addSpike(340, 44);
      addFlame(300, 56, 6); addFlame(430, 74, 7);
      addGhost(240, 370, 96, 0.65f);
      break;
    case 5:  // Biblioteca Morta (+ NPC)
      addPlat(110, 88, 80); addPlat(300, 88, 80);
      addFlame(150, 74, 8); addFlame(340, 74, 9);
      break;
    case 6:  // Poco das Almas
      addPlat(120, 92, 56); addPlat(230, 72, 56); addPlat(216, 46, 64);
      addPlat(350, 88, 56);
      addSpike(180, 120); addSpike(320, 40);
      addFlame(258, 58, 10);
      addGhost(330, 450, 96, 0.75f);
      break;
    case 7:  // Santuario: chave do silencio
      addPlat(140, 90, 64); addPlat(300, 90, 64);
      addSpike(220, 60);
      addFlame(172, 76, 11);
      addGhost(280, 420, 96, 0.8f);
      keyX = 440; keyId = 1;
      break;
    case 8:  // Antecamara (+ NPC)
      addPlat(200, 88, 60); addPlat(330, 72, 60);
      addSpike(270, 44); addSpike(400, 44);
      addFlame(360, 58, 12);
      addGhost(220, 350, 96, 0.9f);
      break;
    case 9:  // Trono do Guardiao
      addPlat(150, 90, 60); addPlat(300, 76, 60);
      addSpike(220, 48);
      addFlame(330, 62, 13);
      addGhost(330, 440, 92, 1.0f);   // o Guardiao
      break;
  }
}

static void enterRoom(uint8_t r, float startX) {
  room = r;
  buildRoom(r);
  visitedMask |= (1u << r);
  px = startX; py = GROUND_Y - 16; vy = 0; jumps = 0;
  camX = px - 90;
  if (camX < 0) camX = 0;
  if (camX > ROOM_W - SCR_W) camX = ROOM_W - SCR_W;
  uint8_t z = ROOMS[r].zone;
  if (z > unlockedZone) unlockedZone = z;
  saveProgress();
  showToast(ROOMS[r].name);
}

static void startZone(uint8_t z, bool withCutscene) {
  lives = 3;
  enterRoom(ZONE_START[z], 40);
  cutLine = 0; cutIsOutro = false;
  state = withCutscene ? ST_CUTSCENE : ST_PLAY;
  stateMs = millis();
}

// ---------- Particulas ----------
static void burst(float x, float y, uint16_t col, int n) {
  int added = 0;
  for (int i = 0; i < MAX_PART && added < n; i++) {
    if (parts[i].life > 0) continue;
    float a = (added * 2.4f);
    parts[i] = {x, y, cosf(a) * 1.1f, sinf(a) * 1.1f - 0.6f, col, 22};
    added++;
  }
}
static void updateParticles() {
  for (int i = 0; i < MAX_PART; i++) {
    if (!parts[i].life) continue;
    parts[i].life--;
    parts[i].x += parts[i].vx;
    parts[i].y += parts[i].vy;
    parts[i].vy += 0.05f;
    int sx = (int)parts[i].x - (int)camX;
    if (sx >= 0 && sx < SCR_W)
      M5.Display.fillCircle(sx, (int)parts[i].y, 1, parts[i].col);
  }
}

// ---------- Personagens (arte por codigo) ----------
static void drawVela(int x, int y, bool walking, bool hurt) {
  int bob = walking ? ((millis() / 110) % 2) : 0;
  uint16_t bone = hurt ? C_BLOOD : C_BONE;
  // manto com balanco
  int sway = walking ? ((millis() / 110) % 2 ? 1 : -1) : 0;
  M5.Display.fillTriangle(x - 7 + sway, y + 16, x + 8, y + 16, x, y + 3, C_CLOAK);
  M5.Display.fillEllipse(x, y + 2 - bob, 7, 7, bone);          // cranio
  M5.Display.fillRect(x - 4, y + 6 - bob, 8, 4, bone);         // mandibula
  for (int i = 0; i < 3; i++)                                  // dentes
    M5.Display.drawFastVLine(x - 2 + i * 2, y + 7 - bob, 3, C_BONE_D);
  int look = facing * 2;
  M5.Display.fillCircle(x - 3 + look, y + 2 - bob, 2, C_BLACK);
  M5.Display.fillCircle(x + 3 + look, y + 2 - bob, 2, C_BLACK);
  M5.Display.fillCircle(x - 3 + look, y + 2 - bob, 1, C_EYE);
  M5.Display.fillCircle(x + 3 + look, y + 2 - bob, 1, C_EYE);
  M5.Display.drawPixel(x + look, y + 5 - bob, C_BLACK);
  int flick = (millis() / 120) % 2;                            // chaminha
  M5.Display.fillTriangle(x - 2, y - 6 - bob, x + 2, y - 6 - bob,
                          x, y - 12 - flick - bob, C_FLAME2);
  M5.Display.fillCircle(x, y - 7 - bob, 1, C_BONE);
}

static void drawGhost(int x, int y, bool guardian) {
  int wave = (int)(sinf(millis() / 240.0f + x * 0.05f) * 2.0f);
  y += wave;
  uint16_t body = guardian ? RGB565(96, 74, 138) : C_GHOST;
  int r = guardian ? 14 : 9;
  M5.Display.fillEllipse(x, y, r, r + 2, body);
  M5.Display.fillRect(x - r, y, r * 2, r, body);
  for (int i = 0; i < 4; i++)
    M5.Display.fillTriangle(x - r + i * (r / 2), y + r,
                            x - r + (i + 1) * (r / 2), y + r,
                            x - r + i * (r / 2) + r / 4, y + r + 5, body);
  M5.Display.fillCircle(x - r / 2, y - 2, 2, C_BLACK);
  M5.Display.fillCircle(x + r / 2, y - 2, 2, C_BLACK);
  if (guardian) {
    M5.Display.fillCircle(x - r / 2, y - 2, 1, C_EYE);
    M5.Display.fillCircle(x + r / 2, y - 2, 1, C_EYE);
  }
  M5.Display.fillEllipse(x, y + 4, 2, 3, C_BLACK);
  if (guardian) {  // coroa do Guardiao do Silencio
    M5.Display.fillTriangle(x - 9, y - r - 2, x - 3, y - r - 2, x - 6, y - r - 10, C_GOLD);
    M5.Display.fillTriangle(x - 3, y - r - 2, x + 3, y - r - 2, x,     y - r - 12, C_GOLD);
    M5.Display.fillTriangle(x + 3, y - r - 2, x + 9, y - r - 2, x + 6, y - r - 10, C_GOLD);
  }
}

static void drawNpc(int x, int y, uint8_t idx) {
  // mortos amigaveis: vela ancia, bibliotecario, ferreiro
  uint16_t robe = idx == 0 ? RGB565(90, 60, 40)
                : idx == 1 ? RGB565(40, 60, 90) : RGB565(70, 44, 34);
  M5.Display.fillTriangle(x - 8, y + 16, x + 8, y + 16, x, y + 2, robe);
  M5.Display.fillEllipse(x, y, 6, 6, C_BONE_D);
  M5.Display.fillCircle(x - 2, y, 1, C_FLAME);
  M5.Display.fillCircle(x + 2, y, 1, C_FLAME);
  if (idx == 0) {        // chale da ancia
    M5.Display.drawArc(x, y - 1, 7, 5, 180, 360, RGB565(150, 90, 60));
  } else if (idx == 1) { // livro do bibliotecario
    M5.Display.fillRect(x + 5, y + 8, 8, 6, RGB565(120, 40, 40));
    M5.Display.drawFastHLine(x + 6, y + 10, 6, C_BONE);
  } else {               // martelo do ferreiro
    M5.Display.drawLine(x + 6, y + 14, x + 12, y + 4, C_BONE_D);
    M5.Display.fillRect(x + 9, y, 7, 5, RGB565(120, 120, 130));
  }
}

static void drawFlameSoul(int x, int y) {
  int bob = (int)(sinf(millis() / 280.0f + x) * 2.0f);
  M5.Display.fillEllipse(x, y + bob, 4, 6, C_FLAME);
  M5.Display.fillEllipse(x, y + 2 + bob, 2, 3, C_BONE);
  if ((millis() / 300 + x) % 3 == 0)
    M5.Display.drawPixel(x + 5, y - 4 + bob, C_FLAME);
}

static void drawKey(int x, int y) {
  int bob = (int)(sinf(millis() / 300.0f) * 2.0f);
  M5.Display.drawCircle(x, y + bob, 4, C_GOLD);
  M5.Display.drawFastHLine(x + 4, y + bob, 9, C_GOLD);
  M5.Display.drawFastVLine(x + 10, y + bob, 4, C_GOLD);
  M5.Display.drawFastVLine(x + 13, y + bob, 5, C_GOLD);
}

static void drawBackground(const RoomDef& c) {
  for (int y = 0; y < GROUND_Y; y += 4) {
    float t = (float)y / GROUND_Y;
    uint16_t col = RGB565(
      (int)(((c.skyTop >> 11) & 0x1F) * 8 * (1 - t) + ((c.skyBot >> 11) & 0x1F) * 8 * t),
      (int)(((c.skyTop >> 5) & 0x3F) * 4 * (1 - t) + ((c.skyBot >> 5) & 0x3F) * 4 * t),
      (int)((c.skyTop & 0x1F) * 8 * (1 - t) + (c.skyBot & 0x1F) * 8 * t));
    M5.Display.fillRect(0, y, SCR_W, 4, col);
  }
  // tijolos da cripta (parallax leve)
  int off = (int)(camX * 0.5f) % 48;
  for (int x = -off; x < SCR_W; x += 48)
    M5.Display.drawFastVLine(x, 18, GROUND_Y - 18, RGB565(0, 0, 0));
  M5.Display.drawFastHLine(0, 44, SCR_W, RGB565(0, 0, 0));
  M5.Display.drawFastHLine(0, 82, SCR_W, RGB565(0, 0, 0));
  // tochas nas paredes
  for (int i = 0; i < 3; i++) {
    int tx = ((i * 160 + 60 - (int)(camX * 0.7f)) % 480 + 480) % 480 - 60;
    if (tx < -10 || tx > SCR_W + 10) continue;
    M5.Display.fillRect(tx - 1, 40, 3, 10, C_BONE_D);
    int fl = (millis() / 110 + i) % 2;
    M5.Display.fillTriangle(tx - 3, 40, tx + 4, 40, tx, 30 - fl * 2, C_FLAME2);
  }
  // tumulos ao fundo
  int toff = (int)(camX * 0.4f) % 90;
  for (int i = -1; i < 4; i++) {
    int tx = i * 90 - toff + 30;
    M5.Display.fillRoundRect(tx, GROUND_Y - 24, 15, 24, 7, RGB565(28, 24, 42));
    M5.Display.drawFastVLine(tx + 7, GROUND_Y - 18, 7, C_MUTED);
    M5.Display.drawFastHLine(tx + 4, GROUND_Y - 15, 7, C_MUTED);
  }
  M5.Display.fillRect(0, GROUND_Y, SCR_W, SCR_H - GROUND_Y, c.groundCol);
  M5.Display.drawFastHLine(0, GROUND_Y, SCR_W, c.accentCol);
}

static void drawDoor(int sx, bool locked, uint16_t accent) {
  M5.Display.fillRoundRect(sx, GROUND_Y - 52, 32, 52, 13, RGB565(22, 16, 36));
  M5.Display.drawRoundRect(sx, GROUND_Y - 52, 32, 52, 13,
                           locked ? C_BLOOD : accent);
  M5.Display.fillCircle(sx + 16, GROUND_Y - 30, 3, locked ? C_BLOOD : C_GOLD);
  if (locked) {
    M5.Display.drawFastHLine(sx + 8, GROUND_Y - 22, 16, C_BLOOD);
    M5.Display.drawFastHLine(sx + 8, GROUND_Y - 38, 16, C_BLOOD);
  }
}

// ---------- Telas ----------
static void drawMenu() {
  camX = (millis() / 70) % 240;
  drawBackground(ROOMS[0]);
  drawVela(46, 88, false, false);
  drawGhost(200, 62, false);
  drawFlameSoul(160, 92); drawFlameSoul(84, 70);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(3);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("CRYPTBOUND", 120, 28);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_MUTED);
  M5.Display.drawString("Souls of the Hollow Crypt", 120, 48);
  const char* items[5] = {"Continuar", "Novo jogo", "Capitulos", "Som", "WiFi controle"};
  for (int i = 0; i < 5; i++) {
    int y = 64 + i * 14;
    bool sel = (menuSel == i);
    if (sel) M5.Display.fillRoundRect(68, y - 7, 104, 14, 4, RGB565(70, 20, 30));
    M5.Display.setTextColor(sel ? C_BONE : C_MUTED);
    char buf[28];
    if (i == 3) snprintf(buf, sizeof(buf), "Som: %s", soundOn ? "ON" : "OFF");
    else if (i == 4) snprintf(buf, sizeof(buf), "WiFi controle: %s", wifiOn ? "ON" : "OFF");
    else snprintf(buf, sizeof(buf), "%s", items[i]);
    M5.Display.drawString(buf, 120, y);
  }
  M5.Display.setTextColor(C_MUTED);
  if (wifiRunning)
    M5.Display.drawString("Celular: rede CRYPTBOUND-CTRL", 120, 130);
  else
    M5.Display.drawString("BtnB troca   BtnA confirma", 120, 130);
}

static void drawChapters() {
  camX = 0;
  drawBackground(ROOMS[0]);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("Capitulos", 120, 22);
  M5.Display.setTextSize(1);
  for (int i = 0; i < N_ZONES; i++) {
    int y = 54 + i * 24;
    bool sel = (chapterSel == i);
    bool locked = i > unlockedZone;
    if (sel) M5.Display.fillRoundRect(24, y - 10, 192, 20, 5, RGB565(70, 20, 30));
    M5.Display.setTextColor(locked ? RGB565(90, 84, 100) : (sel ? C_BONE : C_MUTED));
    char buf[52];
    snprintf(buf, sizeof(buf), "%s%s", ZONE_TITLE[i], locked ? " [trancado]" : "");
    M5.Display.drawString(buf, 120, y);
  }
  M5.Display.setTextColor(C_MUTED);
  M5.Display.drawString("BtnB troca   BtnA joga", 120, 130);
}

static void drawDialogBox(const char* title, const char* line, uint16_t accent) {
  M5.Display.fillRoundRect(12, 94, 216, 36, 6, RGB565(14, 10, 24));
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
  const RoomDef& c = ROOMS[room];
  camX = 0;
  drawBackground(c);
  drawVela(48, 88, false, false);
  if (c.zone == 2 && !cutIsOutro) drawGhost(194, 76, true);
  else drawGhost(194, 70, false);
  drawFlameSoul(120, 84);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_GOLD);
  M5.Display.drawString(cutIsOutro ? "Final" : ZONE_TITLE[c.zone], 120, 16);
  const char* line = cutIsOutro ? OUTRO[cutLine] : INTRO[c.zone][cutLine];
  drawDialogBox(nullptr, line, c.accentCol);
}

static void drawMap() {
  M5.Display.fillScreen(RGB565(12, 9, 22));
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("Mapa da Cripta", 120, 16);
  M5.Display.setTextSize(1);
  // salas: grade gx 0..6, gy 0..1
  for (int i = 0; i < N_ROOMS; i++) {
    int x = 18 + ROOMS[i].gx * 30;
    int y = 40 + ROOMS[i].gy * 34;
    bool visited = visitedMask & (1u << i);
    bool here = (i == room);
    uint16_t fill = here ? RGB565(110, 30, 40)
                  : visited ? RGB565(52, 42, 72) : RGB565(26, 22, 40);
    M5.Display.fillRoundRect(x, y, 26, 26, 4, fill);
    M5.Display.drawRoundRect(x, y, 26, 26, 4,
                             here ? C_EYE : (visited ? C_MUTED : RGB565(50,46,66)));
    if (visited) {
      M5.Display.setTextColor(C_BONE);
      char b[3]; snprintf(b, sizeof(b), "%d", i + 1);
      M5.Display.drawString(b, x + 13, y + 13);
    } else {
      M5.Display.setTextColor(C_MUTED);
      M5.Display.drawString("?", x + 13, y + 13);
    }
    if (here) drawFlameSoul(x + 13, y - 6);
  }
  char buf[56];
  snprintf(buf, sizeof(buf), "Voce esta: %s", ROOMS[room].name);
  M5.Display.setTextColor(C_GOLD);
  M5.Display.drawString(buf, 120, 116);
  snprintf(buf, sizeof(buf), "almas %d/%d   chaves %d/2   BtnA volta",
           flamesTotal(), TOTAL_FLAMES,
           (keysMask & 1 ? 1 : 0) + (keysMask & 2 ? 1 : 0));
  M5.Display.setTextColor(C_MUTED);
  M5.Display.drawString(buf, 120, 128);
}

static void drawPlay() {
  const RoomDef& c = ROOMS[room];
  drawBackground(c);
  // portas laterais
  if (c.left >= 0) {
    bool locked = ROOMS[c.left].lockKey >= 0 &&
                  !(keysMask & (1u << ROOMS[c.left].lockKey));
    drawDoor(2 - (int)camX, locked, c.accentCol);
  }
  if (c.right >= 0) {
    bool locked = ROOMS[c.right].lockKey >= 0 &&
                  !(keysMask & (1u << ROOMS[c.right].lockKey));
    drawDoor(ROOM_W - 34 - (int)camX, locked, c.accentCol);
  }
  // escadas (salas acima/abaixo, no centro)
  if (c.up >= 0 || c.down >= 0) {
    int sx = 240 - (int)camX;
    for (int i = 0; i < 6; i++)
      M5.Display.drawFastHLine(sx - 12, 34 + i * 13, 24, C_BONE_D);
    M5.Display.drawFastVLine(sx - 12, 30, 80, C_BONE_D);
    M5.Display.drawFastVLine(sx + 12, 30, 80, C_BONE_D);
    M5.Display.setTextDatum(middle_center);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(C_GOLD);
    M5.Display.drawString(c.up >= 0 ? "^ sobe" : "v desce", sx, 22);
  }
  // altar do trono
  if (room == 9) {
    int sx = 430 - (int)camX;
    M5.Display.fillRect(sx - 16, GROUND_Y - 26, 32, 26, RGB565(40, 30, 58));
    M5.Display.drawRect(sx - 16, GROUND_Y - 26, 32, 26, C_GOLD);
    drawFlameSoul(sx, GROUND_Y - 40);
    M5.Display.setTextDatum(middle_center);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(C_GOLD);
    char buf[32];
    snprintf(buf, sizeof(buf), "altar: %d/%d almas", flamesTotal(), FLAMES_FOR_THRONE);
    M5.Display.drawString(buf, sx, GROUND_Y - 58);
  }
  for (int i = 0; i < nPlats; i++) {
    int sx = plats[i].x - (int)camX;
    if (sx + plats[i].w < 0 || sx > SCR_W) continue;
    M5.Display.fillRoundRect(sx, plats[i].y, plats[i].w, 6, 3, c.groundCol);
    M5.Display.drawFastHLine(sx, plats[i].y, plats[i].w, c.accentCol);
  }
  for (int i = 0; i < nSpikes; i++) {
    int sx = spikes[i].x - (int)camX;
    if (sx + spikes[i].w < 0 || sx > SCR_W) continue;
    for (int x = 0; x < spikes[i].w; x += 8)
      M5.Display.fillTriangle(sx + x, GROUND_Y, sx + x + 8, GROUND_Y,
                              sx + x + 4, GROUND_Y - 11, C_BONE_D);
  }
  for (int i = 0; i < nFlames; i++) {
    int sx = flames[i].x - (int)camX;
    if (sx < -10 || sx > SCR_W + 10) continue;
    drawFlameSoul(sx, flames[i].y);
  }
  if (keyX >= 0 && !(keysMask & (1u << keyId))) {
    int sx = keyX - (int)camX;
    if (sx > -20 && sx < SCR_W + 20) drawKey(sx, GROUND_Y - 24);
  }
  for (int i = 0; i < 3; i++) {
    if (NPCS[i].room != room) continue;
    int sx = NPCS[i].x - (int)camX;
    if (sx > -20 && sx < SCR_W + 20) drawNpc(sx, GROUND_Y - 16, i);
  }
  for (int i = 0; i < nGhosts; i++) {
    if (!ghosts[i].alive) continue;
    int sx = (int)ghosts[i].x - (int)camX;
    if (sx < -30 || sx > SCR_W + 30) continue;
    drawGhost(sx, (int)ghosts[i].y, room == 9);
  }
  bool hurt = millis() < hurtUntil;
  bool walking = (M5.BtnB.isPressed() || vB || vLeft || vRight) && state == ST_PLAY;
  if (!hurt || (millis() / 90) % 2 == 0)
    drawVela((int)px - (int)camX, (int)py, walking, hurt);
  updateParticles();
  // HUD
  for (int i = 0; i < lives; i++)
    M5.Display.fillCircle(10 + i * 13, 10, 4, C_BLOOD);
  M5.Display.setTextDatum(top_left);
  M5.Display.setTextSize(1);
  char buf[40];
  snprintf(buf, sizeof(buf), "almas %d/%d", flamesTotal(), TOTAL_FLAMES);
  M5.Display.setTextColor(C_FLAME);
  M5.Display.drawString(buf, 54, 6);
  if (keysMask) {
    M5.Display.setTextColor(C_GOLD);
    M5.Display.drawString(keysMask == 3 ? "chaves 2" : "chave 1", 128, 6);
  }
  if (millis() < toastUntil) {
    M5.Display.setTextDatum(middle_center);
    M5.Display.setTextColor(C_GOLD);
    M5.Display.drawString(toast, 120, 22);
  }
}

static void drawMessage(const char* title, const char* sub, uint16_t col) {
  camX = 0;
  drawBackground(ROOMS[room]);
  drawVela(120, 62, false, false);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(col);
  M5.Display.drawString(title, 120, 30);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString(sub, 120, 98);
  M5.Display.setTextColor(C_MUTED);
  M5.Display.drawString("BtnA continua", 120, 118);
}

// ---------- Logica ----------
static bool rectHit(float ax, float ay, float aw, float ah,
                    float bx, float by, float bw, float bh) {
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static void hurtPlayer() {
  if (millis() < hurtUntil) return;
  lives--;
  hurtUntil = millis() + 1200;
  sfx(140, 180);
  burst(px, py + 6, C_BLOOD, 6);
  vy = -4.5f;
  if (lives <= 0) {
    state = ST_DEAD;
    stateMs = millis();
    sfx(196, 320);
  }
}

static bool tryEnter(int8_t target, float startX) {
  if (target < 0) return false;
  int8_t lk = ROOMS[target].lockKey;
  if (lk >= 0 && !(keysMask & (1u << lk))) {
    showToast(lk == 0 ? "Trancada: ache a chave de pedra"
                      : "Trancada: ache a chave do silencio");
    sfx(160, 120);
    return false;
  }
  uint8_t prevZone = ROOMS[room].zone;
  enterRoom((uint8_t)target, startX);
  sfx(392, 90);
  if (ROOMS[target].zone > prevZone) {  // novo capitulo: cutscene
    cutLine = 0; cutIsOutro = false;
    state = ST_CUTSCENE;
    stateMs = millis();
  }
  return true;
}

static void updatePlay() {
  // mapa: segurar A+B ou START no celular
  if (inStart) { state = ST_MAP; sfx(660, 70); return; }
  if (M5.BtnA.isPressed() && M5.BtnB.isPressed()) {
    if (!bothHeldSince) bothHeldSince = millis();
    if (millis() - bothHeldSince > 550) {
      bothHeldSince = 0;
      state = ST_MAP;
      sfx(660, 70);
      return;
    }
  } else bothHeldSince = 0;

  // virar de direcao: toque duplo no BtnB
  if (inB) {
    unsigned long now = millis();
    if (now - lastBTapMs < 280) {
      facing = -facing;
      sfx(500, 40);
      lastBTapMs = 0;
    } else lastBTapMs = now;
  }
  if (vLeft) { facing = -1; px -= WALK_V; }
  else if (vRight) { facing = 1; px += WALK_V; }
  else if (M5.BtnB.isPressed() || vB) px += WALK_V * facing;

  if (inA) {
    if (jumps == 0) { vy = JUMP_V; jumps = 1; sfx(520, 70); }
    else if (jumps == 1) {
      vy = JUMP_V * 0.88f; jumps = 2; sfx(760, 70);
      burst(px, py + 16, C_FLAME, 4);
    }
  }

  float prevBottom = py + 16;
  vy += GRAVITY;
  if (vy > 9) vy = 9;
  py += vy;
  bool grounded = false;
  if (py + 16 >= GROUND_Y) { py = GROUND_Y - 16; vy = 0; grounded = true; }
  if (vy >= 0) {
    for (int i = 0; i < nPlats; i++) {
      if (px + 6 > plats[i].x && px - 6 < plats[i].x + plats[i].w &&
          prevBottom <= plats[i].y + 2 && py + 16 >= plats[i].y) {
        py = plats[i].y - 16; vy = 0; grounded = true;
      }
    }
  }
  if (grounded && !wasGrounded) burst(px, py + 16, C_BONE_D, 3);
  wasGrounded = grounded;
  if (grounded) jumps = 0;

  // limites e portas da sala
  const RoomDef& c = ROOMS[room];
  if (px < 14) {
    if (!tryEnter(c.left, ROOM_W - 40)) px = 14;
    else return;
  }
  if (px > ROOM_W - 14) {
    if (!tryEnter(c.right, 40)) px = ROOM_W - 14;
    else return;
  }
  // escada central: encostar e pular sobe; no topo, cair desce
  if (fabsf(px - 240) < 16 && grounded && inA) {
    if (c.up >= 0 && tryEnter(c.up, 240)) return;
    if (c.down >= 0 && tryEnter(c.down, 240)) return;
  }

  for (int i = 0; i < nSpikes; i++)
    if (rectHit(px - 5, py + 6, 10, 10, spikes[i].x, GROUND_Y - 9, spikes[i].w, 9))
      hurtPlayer();

  for (int i = 0; i < nGhosts; i++) {
    if (!ghosts[i].alive) continue;
    ghosts[i].x += ghosts[i].speed * ghosts[i].dir;
    if (ghosts[i].x > ghosts[i].x1) ghosts[i].dir = -1;
    if (ghosts[i].x < ghosts[i].x0) ghosts[i].dir = 1;
    if (rectHit(px - 5, py, 10, 16, ghosts[i].x - 8, ghosts[i].y - 8, 16, 20)) {
      if (vy > 1.5f && py + 16 < ghosts[i].y + 6) {  // pisao
        ghosts[i].alive = false;
        vy = -6.0f; jumps = 1;
        sfx(980, 90);
        burst(ghosts[i].x, ghosts[i].y, C_GHOST, 8);
        showToast("Fantasma libertado!");
      } else hurtPlayer();
    }
  }

  for (int i = 0; i < nFlames; i++) {
    if (rectHit(px - 7, py - 4, 14, 22, flames[i].x - 6, flames[i].y - 8, 12, 16)) {
      flamesMask |= (1u << flames[i].id);
      burst(flames[i].x, flames[i].y, C_FLAME, 8);
      sfx(880, 100);
      char buf[40];
      snprintf(buf, sizeof(buf), "Alma reacendida! %d/%d",
               flamesTotal(), TOTAL_FLAMES);
      showToast(buf);
      saveProgress();
      buildRoom(room);  // remove a chama coletada
      break;
    }
  }

  if (keyX >= 0 && !(keysMask & (1u << keyId)) &&
      rectHit(px - 7, py, 14, 16, keyX - 6, GROUND_Y - 34, 22, 22)) {
    keysMask |= (1u << keyId);
    sfx(1046, 160);
    burst(keyX, GROUND_Y - 24, C_GOLD, 10);
    showToast(keyId == 0 ? "Chave de pedra!" : "Chave do silencio!");
    saveProgress();
  }

  // NPCs: encostar abre o dialogo
  for (int i = 0; i < 3; i++) {
    if (NPCS[i].room != room) continue;
    if (fabsf(px - NPCS[i].x) < 18 && grounded) {
      dialogNpc = i;
      dialogLine = 0;
      state = ST_DIALOG;
      sfx(587, 80);
      px += (px < NPCS[i].x ? -22 : 22);  // nao re-disparar ao sair
      return;
    }
  }

  // altar final
  if (room == 9 && px > 414) {
    if (flamesTotal() >= FLAMES_FOR_THRONE) {
      finished = true;
      saveProgress();
      cutIsOutro = true; cutLine = 0;
      state = ST_CUTSCENE;
      sfx(784, 200);
      return;
    }
    px = 414;
    showToast("O altar pede mais almas...");
  }

  camX = px - 90;
  if (camX < 0) camX = 0;
  if (camX > ROOM_W - SCR_W) camX = ROOM_W - SCR_W;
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
  buildRoom(room);
  px = 60; py = GROUND_Y - 16;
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
        if (menuSel == 0) {  // continuar de onde parou
          lives = 3;
          enterRoom(room, 60);
          state = ST_PLAY;
        } else if (menuSel == 1) {  // novo jogo zera o save
          flamesMask = 0; keysMask = 0; visitedMask = 0;
          unlockedZone = 0; finished = false;
          saveProgress();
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
      if (dialogNpc >= 0 && dialogLine < 4)
        drawDialogBox(NPCS[dialogNpc].name, NPCS[dialogNpc].lines[dialogLine],
                      ROOMS[room].accentCol);
      break;

    case ST_MAP:
      if (inA) { sfx(660, 60); state = ST_PLAY; }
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
        enterRoom(room, 60);
        state = ST_PLAY;
      }
      break;

    case ST_CLEAR:
    case ST_ENDING:
      state = ST_MENU;
      break;
  }
  delay(16);
}
