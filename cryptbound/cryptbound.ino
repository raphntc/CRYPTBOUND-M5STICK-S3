// ============================================================
//  CRYPTBOUND - Souls of the Hollow Crypt  (v0.3.2)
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
//    pagina em formato de controle retro personalizado
//    (carcaca de portatil antigo, LCD com caveirinha, cruz
//    classica, A/B redondos, SELECT/START em pilula);
//    direcional move em 8 direcoes (diagonais nos cantos),
//    A interage/ataca, B anda, START abre o mapa,
//    SELECT liga/desliga a vibracao do toque.
//    Sem celular/Wi-Fi, os botoes fisicos fazem tudo.
//    No menu, "Como jogar" mostra o passo a passo na tela
//    (e ligar o WiFi controle abre essa ajuda automaticamente).
//
//  Trilha original de respeito (v0.3.0): sequenciador proprio
//  nao-bloqueante com orgao/baixo/arpejo/sino/pad — tema do
//  menu (~62s), exploracao por capitulo, tensao do Guardiao,
//  cutscene, final, fanfarras e SFX em sequencias. Loading
//  cinematografico sincronizado com a intro. Arte, historia,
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
  ST_LOADING, ST_MENU, ST_HELP, ST_CHAPTERS, ST_CUTSCENE, ST_PLAY, ST_MAP,
  ST_DIALOG, ST_DEAD
};
enum Dir { DIR_DOWN = 0, DIR_LEFT = 1, DIR_UP = 2, DIR_RIGHT = 3 };

struct MEvent   { uint16_t step; uint8_t midi; uint8_t dur; uint8_t voice; };
struct SongDef  { const MEvent* ev; uint16_t count; uint16_t stepMs;
                  uint16_t loopSteps; bool loop; };
struct SfxNote  { uint16_t atMs; uint16_t freq; uint16_t durMs; uint8_t chan; };
struct SfxDef   { const SfxNote* notes; uint8_t count; uint16_t totalMs; };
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
// loading cinematografico (boot longo / transicoes curtas)
static bool loadingBoot = true;
static unsigned long loadingStartMs = 0;
static uint8_t loadingStage = 0;
static GameState loadingDest = ST_MENU;
static const char* loadingTitle = "CRYPTBOUND";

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
// O jogo sobe a rede CRYPTBOUND-CTRL e serve um gamepad web retro personalizado
// (carcaca de portatil antigo da cripta, tela LCD decorativa).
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
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>CRYPTBOUND - Controle Retro</title><style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none;-webkit-user-select:none}
html,body{height:100%}
body{margin:0;padding:10px;display:flex;align-items:center;justify-content:center;
background:radial-gradient(600px 300px at 50% -60px,#2a2118,#070808 60%),#070808;
color:#e2dac4;font-family:"Courier New",ui-monospace,monospace;overflow:hidden;touch-action:none}
/* ===== carcaca do portatil antigo (pedra/osso da cripta) ===== */
.console{position:relative;width:min(940px,100%);max-height:100%;overflow:auto;scrollbar-width:none;
background:linear-gradient(160deg,#3a3c38,#242622 55%,#191b19);
border:3px solid #0c0d0c;border-radius:26px 26px 64px 26px;padding:16px 22px 14px;
box-shadow:inset 0 2px 0 #5a5c54,inset 0 -6px 14px #000c,0 18px 44px #000d}
.console::-webkit-scrollbar{display:none}
.screw{position:absolute;width:13px;height:13px;border-radius:50%;
background:radial-gradient(circle at 35% 30%,#9a9c92,#3c3e3a 70%);box-shadow:inset 0 0 3px #000}
.screw:after{content:"";position:absolute;left:1px;right:1px;top:5px;height:2px;background:#141514;transform:rotate(38deg)}
.s1{top:9px;left:10px}.s2{top:9px;right:10px}.s3{bottom:9px;left:10px}.s4{bottom:22px;right:12px}
.top{display:flex;align-items:center;gap:10px;margin:2px 14px 10px}
.led{width:10px;height:10px;border-radius:50%;background:#e62a24;box-shadow:0 0 9px #e62a24}
.led.amber{background:#f2a63e;box-shadow:0 0 9px #f2a63e;animation:blink 2.2s steps(2) infinite}
@keyframes blink{50%{opacity:.35}}
.top span{font-size:11px;letter-spacing:2px;color:#a9a695}
.top b{margin-left:auto;font-size:12px;letter-spacing:3px;color:#e2dac4;text-shadow:2px 2px 0 #000}
/* ===== tela LCD decorativa ===== */
.bezel{margin:0 auto;width:min(560px,92%);background:linear-gradient(#101211,#050606);
border:3px solid #000;border-radius:16px 16px 34px 16px;padding:12px 14px 9px;
box-shadow:inset 0 0 0 2px #2e302c,0 3px 0 #45473f}
.lcd{position:relative;text-align:center;padding:10px 6px 8px;overflow:hidden;
background:radial-gradient(320px 130px at 50% 0,#1d2b26,#0a1512 70%);
border:2px solid #000;box-shadow:inset 0 0 26px #000}
.lcd:after{content:"";position:absolute;inset:0;pointer-events:none;
background:repeating-linear-gradient(0deg,#0000 0 3px,#0005 3px 4px)}
.lcd h1{margin:0;font-size:clamp(24px,6vw,38px);letter-spacing:5px;color:#f2a63e;
text-shadow:3px 3px 0 #5c1218,0 0 14px #f2a63e66}
.lcd p{margin:3px 0 0;font-size:11px;letter-spacing:2px;color:#9fd8c9}
#status{margin-top:7px;font-size:12px;letter-spacing:1px;color:#e2dac4;min-height:15px}
.flames{display:flex;justify-content:center;gap:26px;margin-bottom:2px}
.flame{width:11px;height:17px;background:radial-gradient(circle at 50% 78%,#fff3c4,#f2a63e 55%,#c33d12);
border-radius:50% 50% 50% 50%/62% 62% 38% 38%;transform-origin:50% 100%;
animation:flick .55s steps(3) infinite alternate;box-shadow:0 0 16px #f2a63e99}
@keyframes flick{from{transform:scaleY(1) rotate(-3deg)}to{transform:scaleY(1.18) rotate(3deg)}}
.bezel small{display:block;text-align:center;margin-top:7px;font-size:10px;letter-spacing:3px;color:#7e7e76}
/* ===== deck: dpad | pilulas | A/B ===== */
.deck{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-top:14px;padding:0 6px}
.dpad{display:grid;grid-template-columns:repeat(3,58px);grid-template-rows:repeat(3,58px);
filter:drop-shadow(0 6px 5px #000a)}
.btn{cursor:pointer;touch-action:none;display:flex;align-items:center;justify-content:center}
.arm{background:linear-gradient(145deg,#2e302e,#141514);color:#cfc8ae;font-size:21px;
box-shadow:inset 0 2px 0 #4c4e48,inset 0 -4px 6px #000}
.arm.up{border-radius:10px 10px 0 0}.arm.down{border-radius:0 0 10px 10px}
.arm.left{border-radius:10px 0 0 10px}.arm.right{border-radius:0 10px 10px 0}
.pivot{background:radial-gradient(circle at 50% 50%,#33352f 0 34%,#171817 36%)}
.diag{color:#56584e;font-size:13px}
.arm.on,.diag.on{background:#5c1218;color:#fff;box-shadow:inset 0 3px 9px #000}
.mid{display:flex;flex-direction:column;align-items:center;gap:14px}
.pills{display:flex;gap:20px;transform:rotate(-14deg)}
.pillwrap{text-align:center}
.pill{width:74px;height:24px;border-radius:99px;background:linear-gradient(#4a4c46,#22241f);
border:2px solid #0c0d0c;box-shadow:0 4px 0 #000,inset 0 1px 0 #77796e}
.pill.on{transform:translateY(3px);box-shadow:0 1px 0 #000;background:#5c1218}
.pillwrap label{display:block;margin-top:5px;font-size:10px;letter-spacing:2px;color:#a9a695}
.slits{display:flex;gap:7px;transform:rotate(-24deg);margin-top:6px}
.slits i{width:7px;height:52px;border-radius:99px;background:#0d0e0d;box-shadow:inset 0 2px 3px #000,0 1px 0 #4c4e48}
.ab{display:flex;gap:18px;transform:rotate(-16deg);padding-right:8px}
.roundwrap{text-align:center}
.round{width:82px;height:82px;border-radius:50%;font-size:30px;font-weight:bold;color:#fff3df;
border:3px solid #0c0d0c;text-shadow:2px 2px 0 #0008}
#a{background:radial-gradient(circle at 34% 28%,#e0654a,#8f1d1d 62%,#5c1218);
box-shadow:0 7px 0 #2b0608,inset 0 3px 5px #fff7}
#b{background:radial-gradient(circle at 34% 28%,#ffc46b,#c47a1e 62%,#7a4a0d);
box-shadow:0 7px 0 #33200a,inset 0 3px 5px #fff7;margin-top:34px}
.round.on{transform:translateY(6px);box-shadow:0 1px 0 #000,inset 0 4px 10px #000a;filter:brightness(1.35)}
.roundwrap label{display:block;margin-top:6px;font-size:10px;letter-spacing:2px;color:#a9a695}
.foot{margin-top:10px;text-align:center;font-size:11px;letter-spacing:1px;color:#8b8d80}
@media (orientation:landscape) and (max-height:520px){
 .console{padding:8px 18px}.bezel{width:min(430px,58%)}.lcd{padding:5px}.lcd h1{font-size:23px}
 .flames{display:none}.deck{margin-top:6px}.dpad{grid-template-columns:repeat(3,50px);grid-template-rows:repeat(3,50px)}
 .round{width:70px;height:70px}.foot{display:none}.top{margin-bottom:5px}}
@media (max-width:560px){.dpad{grid-template-columns:repeat(3,50px);grid-template-rows:repeat(3,50px)}
 .round{width:68px;height:68px}.pill{width:60px}.console{padding:14px 12px}}
</style></head><body>
<div class="console">
<i class="screw s1"></i><i class="screw s2"></i><i class="screw s3"></i><i class="screw s4"></i>
<div class="top"><i class="led"></i><span>POWER</span><i class="led amber"></i><span>LINK</span><b>CRYPTBOUND</b></div>
<div class="bezel"><div class="lcd">
<div class="flames"><i class="flame"></i>
<svg width="54" height="46" viewBox="0 0 54 46" aria-hidden="true"><ellipse cx="27" cy="19" rx="19" ry="17" fill="#e2dac4"/><rect x="17" y="31" width="20" height="10" fill="#e2dac4"/><circle cx="20" cy="19" r="5.5" fill="#050607"/><circle cx="34" cy="19" r="5.5" fill="#050607"/><circle cx="20" cy="19" r="2" fill="#e62a24"/><circle cx="34" cy="19" r="2" fill="#e62a24"/><path d="M27 25 l-3 6 h6 z" fill="#050607"/><path d="M21 36 v5 M27 36 v5 M33 36 v5" stroke="#050607" stroke-width="2"/></svg>
<i class="flame"></i></div>
<h1>CRYPTBOUND</h1><p>SOULS OF THE HOLLOW CRYPT</p>
<div id="status">CONECTADO - CRYPTBOUND-CTRL</div>
</div><small>DOT MATRIX WITH CANDLELIGHT</small></div>
<div class="deck">
<div class="dpad">
<div class="btn diag" data-b="up,left">&#8598;</div><div class="btn arm up" data-b="up">&#9650;</div><div class="btn diag" data-b="up,right">&#8599;</div>
<div class="btn arm left" data-b="left">&#9664;</div><div class="pivot"></div><div class="btn arm right" data-b="right">&#9654;</div>
<div class="btn diag" data-b="down,left">&#8601;</div><div class="btn arm down" data-b="down">&#9660;</div><div class="btn diag" data-b="down,right">&#8600;</div>
</div>
<div class="mid">
<div class="pills">
<div class="pillwrap"><div class="btn pill" id="select"></div><label>SELECT</label></div>
<div class="pillwrap"><div class="btn pill" data-b="start"></div><label>START</label></div>
</div>
<div class="slits"><i></i><i></i><i></i><i></i><i></i><i></i></div>
</div>
<div class="ab">
<div class="roundwrap"><div class="btn round" id="b" data-b="b">B</div><label>ANDAR</label></div>
<div class="roundwrap"><div class="btn round" id="a" data-b="a">A</div><label>ACAO</label></div>
</div>
</div>
<div class="foot">direcional explora (diagonais nos cantos) - A interage/ataca - B anda - START mapa - SELECT vibracao</div>
</div>
<script>
var vib=true,st=document.getElementById('status');
var names={up:'CIMA',down:'BAIXO',left:'ESQUERDA',right:'DIREITA',a:'A - ACAO',b:'B - ANDAR',start:'START - MAPA'};
function send(b,s){fetch('/input?b='+b+'&s='+s).catch(function(){});}
function buzz(){if(vib&&navigator.vibrate)navigator.vibrate(14);}
document.querySelectorAll('[data-b]').forEach(function(el){
 var bs=el.dataset.b.split(','),down=false;
 function on(e){e.preventDefault();if(down)return;down=true;el.classList.add('on');buzz();
  bs.forEach(function(b){send(b,1);});
  st.textContent=bs.map(function(b){return names[b];}).join(' + ');}
 function off(e){if(e)e.preventDefault();if(!down)return;down=false;el.classList.remove('on');
  bs.forEach(function(b){send(b,0);});}
 el.addEventListener('pointerdown',on);
 el.addEventListener('pointerup',off);el.addEventListener('pointercancel',off);
 el.addEventListener('pointerleave',off);el.addEventListener('contextmenu',function(e){e.preventDefault();});
});
var sel=document.getElementById('select');
sel.addEventListener('pointerdown',function(e){e.preventDefault();sel.classList.add('on');
 vib=!vib;st.textContent='VIBRACAO '+(vib?'LIGADA':'DESLIGADA');buzz();});
['pointerup','pointercancel','pointerleave'].forEach(function(t){
 sel.addEventListener(t,function(){sel.classList.remove('on');});});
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

// ---------- Audio: sequenciador da trilha (v0.3.0) ----------
// Tabelas geradas por scripts/gen_music.py (fonte unica das notas).
// Vozes/canais do M5.Speaker: 0 orgao, 1 SFX, 2 baixo, 3 arpejo,
// 4 sino/caixa de musica, 5 pad, 6 SFX camada. Nada bloqueia:
// musicTick()/sfxTick() so disparam notas vencidas a cada loop.
// [MUSIC-TABLES-BEGIN] gerado por scripts/gen_music.py — nao editar a mao
enum SongId { SONG_NONE = -1, SONG_LOADING, SONG_MENU, SONG_EXPLORE0, SONG_EXPLORE1, SONG_EXPLORE2, SONG_TENSION, SONG_CUTSCENE, SONG_ENDING, SONG_FAN_SOUL, SONG_FAN_KEY, SONG_FAN_SECRET, SONG_FAN_CHAPTER, SONG_FAN_DEATH, SONG_COUNT };
static const MEvent EV_LOADING[] = {
  {0,50,16,1},{0,57,16,4},{0,74,4,3},{4,77,4,3},{4,86,3,3},{8,81,3,0},
  {8,89,3,3},{11,79,1,0},{12,62,4,0},{12,65,4,2},{12,69,4,4},{12,77,2,0},
  {12,93,3,3},{14,76,2,0},
};
static const MEvent EV_MENU[] = {
  {0,50,8,1},{0,62,2,2},{0,69,8,4},{0,74,4,3},{2,65,2,2},{4,69,2,2},
  {4,77,4,3},{6,65,2,2},{8,50,8,1},{8,62,2,2},{8,69,8,4},{8,81,6,3},
  {10,65,2,2},{12,69,2,2},{14,65,2,2},{14,79,2,3},{16,46,8,1},{16,58,2,2},
  {16,65,8,4},{16,77,4,3},{18,62,2,2},{20,65,2,2},{20,76,4,3},{22,62,2,2},
  {24,45,8,1},{24,57,2,2},{24,64,8,4},{24,76,4,3},{26,61,2,2},{28,64,2,2},
  {28,73,4,3},{30,61,2,2},{32,50,7,1},{32,62,1,2},{32,69,8,4},{32,74,2,0},
  {32,81,4,3},{33,65,1,2},{34,69,1,2},{34,77,2,0},{35,65,1,2},{36,57,3,1},
  {36,62,1,2},{36,81,4,0},{37,65,1,2},{38,69,1,2},{39,65,1,2},{40,46,7,1},
  {40,58,1,2},{40,65,8,4},{40,70,2,0},{41,62,1,2},{42,65,1,2},{42,74,2,0},
  {43,62,1,2},{44,53,3,1},{44,58,1,2},{44,77,4,0},{45,62,1,2},{46,65,1,2},
  {47,62,1,2},{48,53,1,2},{48,53,7,1},{48,60,8,4},{48,81,3,0},{49,57,1,2},
  {50,60,1,2},{51,57,1,2},{51,79,1,0},{52,53,1,2},{52,60,3,1},{52,77,2,0},
  {53,57,1,2},{54,60,1,2},{54,76,2,0},{55,57,1,2},{56,45,7,1},{56,57,1,2},
  {56,64,8,4},{56,76,4,0},{57,61,1,2},{58,64,1,2},{59,61,1,2},{60,52,3,1},
  {60,57,1,2},{60,73,4,0},{61,61,1,2},{62,64,1,2},{63,61,1,2},{64,43,7,1},
  {64,55,1,2},{64,62,8,4},{64,74,2,0},{64,81,4,3},{65,58,1,2},{66,62,1,2},
  {66,79,2,0},{67,58,1,2},{68,50,3,1},{68,55,1,2},{68,82,4,0},{69,58,1,2},
  {70,62,1,2},{71,58,1,2},{72,50,7,1},{72,62,1,2},{72,69,8,4},{72,81,3,0},
  {73,65,1,2},{74,69,1,2},{75,65,1,2},{75,79,1,0},{76,57,3,1},{76,62,1,2},
  {76,77,2,0},{77,65,1,2},{78,69,1,2},{78,76,2,0},{79,65,1,2},{80,46,7,1},
  {80,58,1,2},{80,65,8,4},{80,77,4,0},{81,62,1,2},{82,65,1,2},{83,62,1,2},
  {84,53,3,1},{84,58,1,2},{84,74,4,0},{85,62,1,2},{86,65,1,2},{87,62,1,2},
  {88,45,7,1},{88,57,1,2},{88,64,8,4},{88,73,6,0},{89,61,1,2},{90,64,1,2},
  {91,61,1,2},{92,52,3,1},{92,57,1,2},{93,61,1,2},{94,64,1,2},{95,61,1,2},
  {95,74,1,0},{96,50,7,1},{96,62,1,2},{96,69,8,4},{96,86,2,0},{96,86,4,3},
  {97,65,1,2},{98,69,1,2},{98,84,2,0},{99,65,1,2},{100,57,3,1},{100,62,1,2},
  {100,81,4,0},{101,65,1,2},{102,69,1,2},{103,65,1,2},{104,46,7,1},{104,58,1,2},
  {104,65,8,4},{104,82,4,0},{105,62,1,2},{106,65,1,2},{107,62,1,2},{108,53,3,1},
  {108,58,1,2},{108,81,2,0},{109,62,1,2},{110,65,1,2},{110,79,2,0},{111,62,1,2},
  {112,43,7,1},{112,55,1,2},{112,62,8,4},{112,79,2,0},{113,58,1,2},{114,62,1,2},
  {114,82,2,0},{115,58,1,2},{116,50,3,1},{116,55,1,2},{116,86,4,0},{117,58,1,2},
  {118,62,1,2},{119,58,1,2},{120,45,7,1},{120,57,1,2},{120,64,8,4},{120,81,4,0},
  {121,61,1,2},{122,64,1,2},{123,61,1,2},{124,52,3,1},{124,57,1,2},{124,85,4,0},
  {125,61,1,2},{126,64,1,2},{127,61,1,2},{128,50,7,1},{128,62,1,2},{128,69,8,4},
  {128,77,2,0},{128,86,4,3},{129,65,1,2},{130,69,1,2},{130,81,2,0},{131,65,1,2},
  {132,57,3,1},{132,62,1,2},{132,86,4,0},{133,65,1,2},{134,69,1,2},{135,65,1,2},
  {136,53,1,2},{136,53,7,1},{136,60,8,4},{136,84,4,0},{137,57,1,2},{138,60,1,2},
  {139,57,1,2},{140,53,1,2},{140,60,3,1},{140,81,4,0},{141,57,1,2},{142,60,1,2},
  {143,57,1,2},{144,46,7,1},{144,58,1,2},{144,65,8,4},{144,82,3,0},{145,62,1,2},
  {146,65,1,2},{147,62,1,2},{147,81,1,0},{148,53,3,1},{148,58,1,2},{148,79,2,0},
  {149,62,1,2},{150,65,1,2},{150,77,2,0},{151,62,1,2},{152,45,7,1},{152,57,1,2},
  {152,64,8,4},{152,76,4,0},{153,61,1,2},{154,64,1,2},{155,61,1,2},{156,52,3,1},
  {156,57,1,2},{156,73,3,0},{157,61,1,2},{158,64,1,2},{159,61,1,2},{159,74,1,0},
};
static const MEvent EV_EXPLORE0[] = {
  {0,50,8,1},{0,57,8,4},{0,74,8,3},{8,50,8,1},{8,57,8,4},{16,46,8,1},
  {16,53,8,4},{16,77,6,3},{22,76,2,3},{24,48,8,4},{24,53,8,1},{32,50,8,1},
  {32,57,8,4},{32,81,4,3},{36,79,4,3},{40,43,8,1},{40,50,8,4},{48,46,8,1},
  {48,53,8,4},{48,77,4,3},{52,76,4,3},{56,45,8,1},{56,52,8,4},{64,50,8,1},
  {64,57,8,4},{64,74,8,3},{72,50,8,1},{72,57,8,4},{80,46,8,1},{80,53,8,4},
  {80,70,4,3},{84,74,4,3},{88,48,8,4},{88,53,8,1},{96,43,8,1},{96,50,8,4},
  {96,69,4,3},{100,73,4,3},{104,50,8,1},{104,57,8,4},{112,46,8,1},{112,53,8,4},
  {112,74,6,3},{118,77,2,3},{120,45,8,1},{120,52,8,4},
};
static const MEvent EV_EXPLORE1[] = {
  {0,50,8,1},{0,57,8,4},{0,65,2,2},{0,74,8,3},{4,57,4,1},{4,65,2,2},
  {8,50,8,1},{8,57,8,4},{8,65,2,2},{12,57,4,1},{12,65,2,2},{16,46,8,1},
  {16,53,8,4},{16,62,2,2},{16,77,6,3},{20,53,4,1},{20,62,2,2},{22,76,2,3},
  {24,48,8,4},{24,53,8,1},{24,57,2,2},{28,57,2,2},{28,60,4,1},{32,50,8,1},
  {32,57,8,4},{32,65,2,2},{32,81,4,3},{36,57,4,1},{36,65,2,2},{36,79,4,3},
  {40,43,8,1},{40,50,8,4},{40,58,2,2},{44,50,4,1},{44,58,2,2},{48,46,8,1},
  {48,53,8,4},{48,62,2,2},{48,77,4,3},{52,53,4,1},{52,62,2,2},{52,76,4,3},
  {56,45,8,1},{56,52,8,4},{56,61,2,2},{60,52,4,1},{60,61,2,2},{64,50,8,1},
  {64,57,8,4},{64,65,2,2},{64,74,8,3},{68,57,4,1},{68,65,2,2},{72,50,8,1},
  {72,57,8,4},{72,65,2,2},{76,57,4,1},{76,65,2,2},{80,46,8,1},{80,53,8,4},
  {80,62,2,2},{80,70,4,3},{84,53,4,1},{84,62,2,2},{84,74,4,3},{88,48,8,4},
  {88,53,8,1},{88,57,2,2},{92,57,2,2},{92,60,4,1},{96,43,8,1},{96,50,8,4},
  {96,58,2,2},{96,69,4,3},{100,50,4,1},{100,58,2,2},{100,73,4,3},{104,50,8,1},
  {104,57,8,4},{104,65,2,2},{108,57,4,1},{108,65,2,2},{112,46,8,1},{112,53,8,4},
  {112,62,2,2},{112,74,6,3},{116,53,4,1},{116,62,2,2},{118,77,2,3},{120,45,8,1},
  {120,52,8,4},{120,61,2,2},{124,52,4,1},{124,61,2,2},
};
static const MEvent EV_EXPLORE2[] = {
  {0,50,8,1},{0,57,8,4},{0,62,1,2},{0,62,8,0},{0,74,8,3},{2,69,1,2},
  {3,65,1,2},{4,57,4,1},{6,69,1,2},{8,50,8,1},{8,57,8,4},{8,62,1,2},
  {10,69,1,2},{11,65,1,2},{12,57,4,1},{14,69,1,2},{16,46,8,1},{16,53,8,4},
  {16,58,1,2},{16,65,6,0},{16,77,6,3},{18,65,1,2},{19,62,1,2},{20,53,4,1},
  {22,64,2,0},{22,65,1,2},{22,76,2,3},{24,48,8,4},{24,53,1,2},{24,53,8,1},
  {26,60,1,2},{27,57,1,2},{28,60,4,1},{30,60,1,2},{32,50,8,1},{32,57,8,4},
  {32,62,1,2},{32,69,4,0},{32,81,4,3},{34,69,1,2},{35,65,1,2},{36,57,4,1},
  {36,67,4,0},{36,79,4,3},{38,69,1,2},{40,43,8,1},{40,50,8,4},{40,55,1,2},
  {42,62,1,2},{43,58,1,2},{44,50,4,1},{46,62,1,2},{48,46,8,1},{48,53,8,4},
  {48,58,1,2},{48,65,4,0},{48,77,4,3},{50,65,1,2},{51,62,1,2},{52,53,4,1},
  {52,64,4,0},{52,76,4,3},{54,65,1,2},{56,45,8,1},{56,52,8,4},{56,57,1,2},
  {58,64,1,2},{59,61,1,2},{60,52,4,1},{62,64,1,2},{64,50,8,1},{64,57,8,4},
  {64,62,1,2},{64,62,8,0},{64,74,8,3},{66,69,1,2},{67,65,1,2},{68,57,4,1},
  {70,69,1,2},{72,50,8,1},{72,57,8,4},{72,62,1,2},{74,69,1,2},{75,65,1,2},
  {76,57,4,1},{78,69,1,2},{80,46,8,1},{80,53,8,4},{80,58,1,2},{80,58,4,0},
  {80,70,4,3},{82,65,1,2},{83,62,1,2},{84,53,4,1},{84,62,4,0},{84,74,4,3},
  {86,65,1,2},{88,48,8,4},{88,53,1,2},{88,53,8,1},{90,60,1,2},{91,57,1,2},
  {92,60,4,1},{94,60,1,2},{96,43,8,1},{96,50,8,4},{96,55,1,2},{96,57,4,0},
  {96,69,4,3},{98,62,1,2},{99,58,1,2},{100,50,4,1},{100,61,4,0},{100,73,4,3},
  {102,62,1,2},{104,50,8,1},{104,57,8,4},{104,62,1,2},{106,69,1,2},{107,65,1,2},
  {108,57,4,1},{110,69,1,2},{112,46,8,1},{112,53,8,4},{112,58,1,2},{112,62,6,0},
  {112,74,6,3},{114,65,1,2},{115,62,1,2},{116,53,4,1},{118,65,1,2},{118,65,2,0},
  {118,77,2,3},{120,45,8,1},{120,52,8,4},{120,57,1,2},{122,64,1,2},{123,61,1,2},
  {124,52,4,1},{126,64,1,2},
};
static const MEvent EV_TENSION[] = {
  {0,38,2,5},{0,50,1,1},{1,50,1,1},{2,50,1,1},{3,38,1,5},{3,50,1,1},
  {4,50,1,1},{5,50,1,1},{6,51,1,1},{7,50,1,1},{8,38,2,5},{8,50,1,1},
  {8,75,4,0},{9,50,1,1},{10,50,1,1},{11,38,1,5},{11,50,1,1},{12,50,1,1},
  {12,68,4,3},{12,74,4,0},{13,50,1,1},{14,51,1,1},{15,50,1,1},{16,38,2,5},
  {16,50,1,1},{17,50,1,1},{18,50,1,1},{19,38,1,5},{19,50,1,1},{20,50,1,1},
  {21,50,1,1},{22,51,1,1},{23,50,1,1},{24,38,2,5},{24,50,1,1},{24,68,4,0},
  {25,50,1,1},{26,50,1,1},{27,38,1,5},{27,50,1,1},{28,50,1,1},{28,67,4,0},
  {28,68,4,3},{29,50,1,1},{30,51,1,1},{31,50,1,1},{32,38,2,5},{32,50,1,1},
  {33,50,1,1},{34,50,1,1},{35,38,1,5},{35,50,1,1},{36,50,1,1},{37,50,1,1},
  {38,51,1,1},{39,50,1,1},{40,38,2,5},{40,50,1,1},{40,73,4,0},{41,50,1,1},
  {42,50,1,1},{43,38,1,5},{43,50,1,1},{44,50,1,1},{44,68,4,3},{44,75,4,0},
  {45,50,1,1},{46,51,1,1},{47,50,1,1},{48,38,2,5},{48,50,1,1},{49,50,1,1},
  {50,50,1,1},{51,38,1,5},{51,50,1,1},{52,50,1,1},{53,50,1,1},{54,51,1,1},
  {55,50,1,1},{56,38,2,5},{56,50,1,1},{56,74,8,0},{57,50,1,1},{58,50,1,1},
  {59,38,1,5},{59,50,1,1},{60,50,1,1},{60,68,4,3},{61,50,1,1},{62,51,1,1},
  {63,50,1,1},
};
static const MEvent EV_CUTSCENE[] = {
  {0,50,8,1},{0,74,1,3},{0,74,4,3},{1,77,1,3},{2,81,1,3},{3,77,1,3},
  {4,77,4,3},{4,81,1,3},{5,77,1,3},{6,74,1,3},{7,77,1,3},{8,70,1,3},
  {9,74,1,3},{10,77,1,3},{11,74,1,3},{12,77,1,3},{13,74,1,3},{14,70,1,3},
  {15,74,1,3},{16,53,8,1},{16,65,1,3},{16,81,4,3},{17,69,1,3},{18,72,1,3},
  {19,69,1,3},{20,72,1,3},{20,79,4,3},{21,69,1,3},{22,65,1,3},{23,69,1,3},
  {24,69,1,3},{25,73,1,3},{26,76,1,3},{27,73,1,3},{28,76,1,3},{29,73,1,3},
  {30,69,1,3},{31,73,1,3},{32,50,8,1},{32,74,1,3},{32,77,4,3},{33,77,1,3},
  {34,81,1,3},{35,77,1,3},{36,76,4,3},{36,81,1,3},{37,77,1,3},{38,74,1,3},
  {39,77,1,3},{40,67,1,3},{41,70,1,3},{42,74,1,3},{43,70,1,3},{44,74,1,3},
  {45,70,1,3},{46,67,1,3},{47,70,1,3},{48,46,8,1},{48,70,1,3},{48,76,4,3},
  {49,74,1,3},{50,77,1,3},{51,74,1,3},{52,73,4,3},{52,77,1,3},{53,74,1,3},
  {54,70,1,3},{55,74,1,3},{56,69,1,3},{57,73,1,3},{58,76,1,3},{59,73,1,3},
  {60,76,1,3},{61,73,1,3},{62,69,1,3},{63,73,1,3},
};
static const MEvent EV_ENDING[] = {
  {0,50,7,1},{0,62,1,2},{0,69,8,4},{0,78,2,0},{1,66,1,2},{2,69,1,2},
  {2,81,2,0},{3,66,1,2},{4,57,3,1},{4,62,1,2},{4,86,4,0},{5,66,1,2},
  {6,69,1,2},{7,66,1,2},{8,47,7,1},{8,59,1,2},{8,66,8,4},{8,85,4,0},
  {9,62,1,2},{10,66,1,2},{11,62,1,2},{12,54,3,1},{12,59,1,2},{12,83,4,0},
  {13,62,1,2},{14,66,1,2},{15,62,1,2},{16,43,7,1},{16,55,1,2},{16,62,8,4},
  {16,81,2,0},{17,59,1,2},{18,62,1,2},{18,79,2,0},{19,59,1,2},{20,50,3,1},
  {20,55,1,2},{20,78,4,0},{21,59,1,2},{22,62,1,2},{23,59,1,2},{24,45,7,1},
  {24,57,1,2},{24,64,8,4},{24,76,6,0},{25,61,1,2},{26,64,1,2},{27,61,1,2},
  {28,52,3,1},{28,57,1,2},{29,61,1,2},{30,64,1,2},{30,78,2,0},{31,61,1,2},
  {32,50,7,1},{32,62,1,2},{32,69,8,4},{32,78,2,0},{33,66,1,2},{34,69,1,2},
  {34,81,2,0},{35,66,1,2},{36,57,3,1},{36,62,1,2},{36,86,4,0},{37,66,1,2},
  {38,69,1,2},{39,66,1,2},{40,47,7,1},{40,59,1,2},{40,66,8,4},{40,85,4,0},
  {41,62,1,2},{42,66,1,2},{43,62,1,2},{44,54,3,1},{44,59,1,2},{44,83,4,0},
  {45,62,1,2},{46,66,1,2},{47,62,1,2},{48,52,1,2},{48,52,7,1},{48,59,8,4},
  {48,81,4,0},{49,55,1,2},{50,59,1,2},{51,55,1,2},{52,52,1,2},{52,59,3,1},
  {52,79,4,0},{53,55,1,2},{54,59,1,2},{55,55,1,2},{56,45,7,1},{56,57,1,2},
  {56,64,8,4},{56,78,4,0},{57,61,1,2},{58,64,1,2},{59,61,1,2},{60,52,3,1},
  {60,57,1,2},{60,76,4,0},{61,61,1,2},{62,64,1,2},{63,61,1,2},{64,43,7,1},
  {64,55,2,2},{64,62,8,4},{64,74,4,3},{66,59,2,2},{68,62,2,2},{68,78,4,3},
  {70,59,2,2},{72,45,7,1},{72,57,2,2},{72,64,8,4},{72,76,4,3},{74,61,2,2},
  {76,64,2,2},{76,73,4,3},{78,61,2,2},{80,50,7,1},{80,62,2,2},{80,69,8,4},
  {80,74,8,3},{82,66,2,2},{84,69,2,2},{86,66,2,2},{88,50,7,1},{88,62,2,2},
  {88,69,8,4},{88,86,8,3},{90,66,2,2},{92,69,2,2},{94,66,2,2},
};
static const MEvent EV_FAN_SOUL[] = {
  {0,50,8,1},{0,74,3,2},{0,81,3,3},{2,77,3,2},{2,86,5,3},{4,81,4,2},
};
static const MEvent EV_FAN_KEY[] = {
  {0,50,8,1},{0,74,2,0},{2,77,2,0},{4,81,2,0},{6,86,8,0},{6,89,8,3},
  {8,50,6,1},{8,57,6,4},
};
static const MEvent EV_FAN_SECRET[] = {
  {0,50,16,1},{0,74,4,3},{4,68,4,3},{8,69,4,3},{12,74,4,3},
};
static const MEvent EV_FAN_CHAPTER[] = {
  {0,50,8,1},{0,62,8,0},{0,65,8,2},{4,74,4,3},{8,57,8,1},{8,61,8,0},
  {8,64,8,2},{12,69,4,3},
};
static const MEvent EV_FAN_DEATH[] = {
  {0,50,16,1},{0,74,4,0},{4,73,4,0},{8,70,4,0},{12,69,4,0},
};
static const SongDef SONGS[SONG_COUNT] = {
  {EV_LOADING, 14, 400, 16, false},  // LOADING
  {EV_MENU, 258, 390, 160, true},  // MENU
  {EV_EXPLORE0, 46, 430, 128, true},  // EXPLORE0
  {EV_EXPLORE1, 94, 415, 128, true},  // EXPLORE1
  {EV_EXPLORE2, 140, 400, 128, true},  // EXPLORE2
  {EV_TENSION, 91, 240, 64, true},  // TENSION
  {EV_CUTSCENE, 76, 460, 64, true},  // CUTSCENE
  {EV_ENDING, 137, 360, 96, true},  // ENDING
  {EV_FAN_SOUL, 6, 150, 8, false},  // FAN_SOUL
  {EV_FAN_KEY, 8, 160, 14, false},  // FAN_KEY
  {EV_FAN_SECRET, 5, 220, 16, false},  // FAN_SECRET
  {EV_FAN_CHAPTER, 8, 220, 16, false},  // FAN_CHAPTER
  {EV_FAN_DEATH, 5, 320, 16, false},  // FAN_DEATH
};
enum SfxId { SFX_STEP_A, SFX_STEP_B, SFX_TURN, SFX_MENU_MOVE, SFX_MENU_OK, SFX_MENU_BACK, SFX_LOCKED, SFX_ATTACK, SFX_GHOST_FREED, SFX_GUARDIAN_HIT, SFX_HURT, SFX_DIALOG, SFX_SIGN, SFX_DOOR_LOCKED, SFX_DOOR_OPEN, SFX_ALTAR_DENIED, SFX_MAP, SFX_CANDLE, SFX_COUNT };
static const SfxNote SFXN_STEP_A[] = {{0,147,45,1}};
static const SfxNote SFXN_STEP_B[] = {{0,131,45,1}};
static const SfxNote SFXN_TURN[] = {{0,440,35,1},{35,587,45,1}};
static const SfxNote SFXN_MENU_MOVE[] = {{0,440,40,1}};
static const SfxNote SFXN_MENU_OK[] = {{0,587,60,1},{60,880,90,1}};
static const SfxNote SFXN_MENU_BACK[] = {{0,440,50,1},{50,294,80,1}};
static const SfxNote SFXN_LOCKED[] = {{0,147,90,1},{90,131,130,1}};
static const SfxNote SFXN_ATTACK[] = {{0,1175,30,1},{30,880,30,1},{60,698,50,1}};
static const SfxNote SFXN_GHOST_FREED[] = {{0,1175,70,1},{60,880,70,6},{120,698,120,1}};
static const SfxNote SFXN_GUARDIAN_HIT[] = {{0,156,140,1},{0,208,140,6}};
static const SfxNote SFXN_HURT[] = {{0,220,90,1},{80,156,160,1}};
static const SfxNote SFXN_DIALOG[] = {{0,698,45,1}};
static const SfxNote SFXN_SIGN[] = {{0,587,55,1},{55,698,70,1}};
static const SfxNote SFXN_DOOR_LOCKED[] = {{0,73,110,1},{130,73,110,1}};
static const SfxNote SFXN_DOOR_OPEN[] = {{0,147,120,1},{110,156,120,1},{220,165,160,1},{360,220,140,6}};
static const SfxNote SFXN_ALTAR_DENIED[] = {{0,220,140,1},{140,156,220,1}};
static const SfxNote SFXN_MAP[] = {{0,698,60,1},{60,587,90,1}};
static const SfxNote SFXN_CANDLE[] = {{0,1175,120,1},{90,1760,160,6}};
static const SfxDef SFXS[SFX_COUNT] = {
  {SFXN_STEP_A, 1, 45},  // STEP_A
  {SFXN_STEP_B, 1, 45},  // STEP_B
  {SFXN_TURN, 2, 80},  // TURN
  {SFXN_MENU_MOVE, 1, 40},  // MENU_MOVE
  {SFXN_MENU_OK, 2, 150},  // MENU_OK
  {SFXN_MENU_BACK, 2, 130},  // MENU_BACK
  {SFXN_LOCKED, 2, 220},  // LOCKED
  {SFXN_ATTACK, 3, 110},  // ATTACK
  {SFXN_GHOST_FREED, 3, 240},  // GHOST_FREED
  {SFXN_GUARDIAN_HIT, 2, 140},  // GUARDIAN_HIT
  {SFXN_HURT, 2, 240},  // HURT
  {SFXN_DIALOG, 1, 45},  // DIALOG
  {SFXN_SIGN, 2, 125},  // SIGN
  {SFXN_DOOR_LOCKED, 2, 240},  // DOOR_LOCKED
  {SFXN_DOOR_OPEN, 4, 500},  // DOOR_OPEN
  {SFXN_ALTAR_DENIED, 2, 360},  // ALTAR_DENIED
  {SFXN_MAP, 2, 150},  // MAP
  {SFXN_CANDLE, 2, 250},  // CANDLE
};
// [MUSIC-TABLES-END]

static const uint8_t VOICE_CHAN[6] = {0, 2, 3, 4, 5, 6};  // pulso -> canal 6
static int8_t curSong = SONG_NONE;
static unsigned long songStartMs = 0;
static uint16_t songNextEv = 0;
static uint32_t curSongLoop = 0;
static int8_t fanSong = SONG_NONE;              // fanfarra por cima
static unsigned long fanStartMs = 0;
static uint16_t fanNextEv = 0;
static int8_t curSfx = -1;
static unsigned long sfxStartMs = 0;
static uint8_t sfxNextNote = 0;
static int8_t sfxPitch = 0;                     // semitons (dialogo)
static unsigned long lastStepSfxMs = 0;
static char prevTileChar = 0;
static bool stepSfxAlt = false;

static float midiFreq(uint8_t midi) {
  return 440.0f * powf(2.0f, ((float)midi - 69.0f) / 12.0f);
}
static void playEvent(const SongDef& song, const MEvent& e) {
  uint16_t durMs = (uint16_t)(e.dur * song.stepMs);
  if (e.voice == 3) durMs = (uint16_t)(durMs * 1.6f);       // sino ressoa
  else if (e.voice != 5) durMs = (uint16_t)(durMs * 0.96f); // respiro
  M5.Speaker.tone(midiFreq(e.midi), durMs, VOICE_CHAN[e.voice], true);
}
// dispara eventos vencidos de um tema; retorna false se tema 1x acabou
static bool tickSong(int8_t id, unsigned long startMs, uint16_t& nextEv) {
  const SongDef& song = SONGS[id];
  unsigned long elapsed = millis() - startMs;
  uint32_t stepNow = elapsed / song.stepMs;
  if (song.loop) {
    uint32_t loopIdx = stepNow / song.loopSteps;
    uint32_t stepInLoop = stepNow % song.loopSteps;
    // eventos do loop atual ainda nao disparados (e os que ficaram
    // para tras na virada do loop, no maximo 1 passo de atraso)
    while (nextEv < song.count && song.ev[nextEv].step <= stepInLoop)
      playEvent(song, song.ev[nextEv++]);
    if (nextEv >= song.count && loopIdx != curSongLoop) {
      curSongLoop = loopIdx;  // virou o loop: recomeca os eventos
      nextEv = 0;
    }
    return true;
  }
  while (nextEv < song.count && song.ev[nextEv].step <= stepNow)
    playEvent(song, song.ev[nextEv++]);
  return stepNow < song.loopSteps;
}
static void startSong(int8_t id) {
  if (id == curSong) return;
  curSong = id;
  songStartMs = millis();
  songNextEv = 0;
  curSongLoop = 0;
}
static void playFanfare(int8_t id) {
  if (!soundOn) return;
  fanSong = id;
  fanStartMs = millis();
  fanNextEv = 0;
}
static void sfxPlay(int8_t id, int8_t pitch = 0) {
  if (!soundOn) return;
  curSfx = id;
  sfxStartMs = millis();
  sfxNextNote = 0;
  sfxPitch = pitch;
}
static void sfxTick() {
  if (!soundOn || curSfx < 0) return;
  const SfxDef& def = SFXS[curSfx];
  unsigned long elapsed = millis() - sfxStartMs;
  while (sfxNextNote < def.count && def.notes[sfxNextNote].atMs <= elapsed) {
    const SfxNote& n = def.notes[sfxNextNote++];
    float f = n.freq * powf(2.0f, sfxPitch / 12.0f);
    M5.Speaker.tone(f, n.durMs, n.chan, true);
  }
  if (elapsed > (unsigned long)def.totalMs + 60) curSfx = -1;
}
// qual tema toca agora (loading/menu/exploracao/tensao/cutscene/final)
static int8_t desiredSong() {
  switch (state) {
    case ST_LOADING: return loadingBoot ? SONG_LOADING : curSong;
    case ST_MENU: case ST_HELP: case ST_CHAPTERS: return SONG_MENU;
    case ST_CUTSCENE: return cutIsOutro ? SONG_ENDING : SONG_CUTSCENE;
    case ST_DEAD: return SONG_NONE;
    default: break;  // PLAY / MAP / DIALOG: mundo
  }
  Ghost& g = ghosts[MAX_GHOST - 1];
  bool nearGuardian = g.alive && (curRegion == 8 ||
      (px - g.x) * (px - g.x) + (py - g.y) * (py - g.y) < 220.0f * 220.0f);
  if (nearGuardian) return SONG_TENSION;
  return curZone == 0 ? SONG_EXPLORE0
       : curZone == 1 ? SONG_EXPLORE1 : SONG_EXPLORE2;
}
static void musicTick() {
  sfxTick();
  if (!soundOn) return;
  int8_t want = desiredSong();
  if (want != curSong) {
    // troca na fronteira do compasso (sem cortar a frase), exceto
    // entradas cinematograficas (loading/menu/cutscene/final/morte)
    bool immediate = want == SONG_LOADING || want == SONG_MENU ||
                     want == SONG_CUTSCENE || want == SONG_ENDING ||
                     want == SONG_NONE || curSong == SONG_NONE ||
                     curSong == SONG_LOADING;
    bool atBar = true;
    if (curSong >= 0 && SONGS[curSong].loop) {
      uint32_t stepNow = (millis() - songStartMs) / SONGS[curSong].stepMs;
      atBar = (stepNow % 8) == 0;
    }
    if (immediate || atBar) {
      if (want == SONG_NONE) { M5.Speaker.stop(); curSong = SONG_NONE; }
      else startSong(want);
    }
  }
  if (fanSong >= 0) {  // fanfarra tem prioridade; tema retoma depois
    if (!tickSong(fanSong, fanStartMs, fanNextEv)) fanSong = SONG_NONE;
    return;
  }
  if (curSong >= 0 && !tickSong(curSong, songStartMs, songNextEv))
    curSong = SONG_NONE;  // tema 1x (loading) acabou; proximo assume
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
  M5.Display.drawString("Souls of the Hollow Crypt", 120, 40);
  M5.Display.fillRoundRect(58, 48, 124, 78, 7, RGB565(6, 7, 8));
  M5.Display.drawRoundRect(58, 48, 124, 78, 7, RGB565(58, 60, 58));
  const char* items[6] = {"Continuar", "Novo jogo", "Capitulos",
                          "Como jogar", "Som", "WiFi controle"};
  for (int i = 0; i < 6; i++) {
    int y = 56 + i * 12;
    bool sel = (menuSel == i);
    if (sel) M5.Display.fillRoundRect(64, y - 6, 112, 12, 4, RGB565(62, 17, 21));
    M5.Display.setTextColor(sel ? C_BONE : C_MUTED);
    char buf[28];
    if (i == 4) snprintf(buf, sizeof(buf), "Som: %s", soundOn ? "ON" : "OFF");
    else if (i == 5) snprintf(buf, sizeof(buf), "WiFi controle: %s", wifiOn ? "ON" : "OFF");
    else snprintf(buf, sizeof(buf), "%s", items[i]);
    M5.Display.drawString(buf, 120, y);
  }
  M5.Display.setTextColor(C_BONE);
  if (wifiRunning)
    M5.Display.drawString("Celular: rede CRYPTBOUND-CTRL", 120, 130);
  else
    M5.Display.drawString("BtnB troca   BtnA confirma", 120, 130);
}



// ---------- Ajuda: como jogar / controle pelo celular (v0.3.1) ----------
// Passo a passo na propria telinha: item "Como jogar" do menu e
// abertura automatica ao ligar o WiFi controle.
static void drawHelp() {
  camX = 20 + (millis() / 90) % 120;
  camY = 250;
  clampCam();
  drawWorld();
  M5.Display.fillRoundRect(6, 4, 228, 127, 8, RGB565(6, 7, 8));
  M5.Display.drawRoundRect(6, 4, 228, 127, 8, RGB565(58, 60, 58));
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextSize(2);
  M5.Display.setTextColor(C_BONE);
  M5.Display.drawString("COMO JOGAR", 120, 15);
  M5.Display.setTextSize(1);
  struct { const char* t; uint16_t c; } lines[] = {
    {"PELO CELULAR (WiFi)", C_FLAME2},
    {"1. Menu: WiFi controle ON", C_BONE},
    {"2. No celular, conecte na rede", C_BONE},
    {"CRYPTBOUND-CTRL (sem senha)", C_GOLD},
    {"3. O portal abre sozinho;", C_BONE},
    {"se nao abrir: 192.168.4.1", C_BONE},
    {"Direcional anda (8 direcoes)", C_MUTED},
    {"A interage/ataca   B anda", C_MUTED},
    {"START abre o mapa", C_MUTED},
    {"SEM CELULAR: B gira/anda", C_FLAME},
    {"A interage/ataca   A+B mapa", C_FLAME},
    {"BtnA volta ao menu", C_BONE_D},
  };
  for (int i = 0; i < 12; i++) {
    M5.Display.setTextColor(lines[i].c);
    M5.Display.drawString(lines[i].t, 120, 30 + i * 8 + (i > 0 ? 2 : 0));
  }
}

// ---------- Loading cinematografico (v0.3.0) ----------
// Boot (~7,2s, pulavel com BtnA apos 2,6s): olhos no escuro, titulo
// surgindo, velas acendendo, Vela andando sobre a barra, etapas reais
// (mundo/almas/som/Wi-Fi executadas ao cruzar cada limiar) e dicas,
// sincronizado com a intro SONG_LOADING. Transicoes: versao curta.
static const char* LOADING_TIPS[] = {
  "Dica: segurar A+B abre o mapa do mundo",
  "Dica: ha uma parede falsa no Tumulo Secreto",
  "Dica: o Guardiao teme chamas acesas (8+ almas)",
  "Dica: no celular, o direcional anda em diagonais",
  "Dica: placas contam a historia da cripta",
};
static uint16_t lerpCol(uint16_t a, uint16_t b, float t) {
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return (uint16_t)(((int)(ar + (br - ar) * t) << 11) |
                    ((int)(ag + (bg - ag) * t) << 5) |
                    (int)(ab + (bb - ab) * t));
}
static void beginLoading(bool boot, GameState dest, const char* title) {
  loadingBoot = boot;
  loadingDest = dest;
  loadingTitle = title;
  loadingStage = 0;
  loadingStartMs = millis();
  state = ST_LOADING;
  stateMs = millis();
}
static void loadingStageExec(uint8_t stage) {
  if (!loadingBoot) return;             // transicao: so apresentacao
  if (stage == 1) {                     // mundo
    resetGhosts();
    camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
  } else if (stage == 2) {              // almas / posicao salva
    curZone = zoneAt(px);
    curRegion = regionAt(px, py);
    chapterSel = unlockedZone;
  } else if (stage == 4) {              // Wi-Fi / controle pelo celular
    if (wifiOn) wifiStart();
  }
  // etapa 3 = som: a intro ja esta tocando (SONG_LOADING)
}
static void finishLoading() {
  while (loadingStage < 5) loadingStageExec(++loadingStage);
  state = loadingDest;
  stateMs = millis();
}
static void updateLoading() {
  unsigned long dur = loadingBoot ? 7200 : 1700;
  unsigned long elapsed = millis() - loadingStartMs;
  float p = (float)elapsed / (float)dur;
  uint8_t stage = p < 0.18f ? 0 : p < 0.42f ? 1 : p < 0.66f ? 2
                : p < 0.86f ? 3 : 4;
  while (loadingStage < stage) loadingStageExec(++loadingStage);
  if (elapsed >= dur) { finishLoading(); return; }
  if (inA && elapsed > (loadingBoot ? 2600UL : 700UL)) finishLoading();
}
static void drawCandleLit(int x, int y, bool lit) {
  if (lit) {
    M5.Display.fillEllipse(x, y - 8, 10, 7, RGB565(38, 28, 14));
    M5.Display.fillEllipse(x, y - 8, 6, 4, RGB565(64, 44, 18));
  }
  M5.Display.fillRect(x - 3, y - 4, 7, 12, lit ? C_BONE : C_BONE_D);
  if (lit) {
    int flick = (millis() / 110 + x) % 2;
    M5.Display.fillTriangle(x - 3, y - 4, x + 3, y - 4, x, y - 13 - flick,
                            C_FLAME2);
    M5.Display.fillCircle(x, y - 7, 1, C_BONE);
  }
}
static void drawLoading() {
  unsigned long dur = loadingBoot ? 7200 : 1700;
  unsigned long elapsed = millis() - loadingStartMs;
  float p = (float)elapsed / (float)dur;
  if (p > 1) p = 1;
  M5.Display.fillScreen(RGB565(3, 4, 4));
  // almas vagando no escuro
  for (int i = 0; i < 14; i++) {
    int sx = (i * 61 + (int)(elapsed / 90) * (1 + i % 3)) % SCR_W;
    int sy = 8 + (i * 37) % 92 + (int)(sinf(elapsed / 700.0f + i) * 3);
    M5.Display.fillCircle(sx, sy, 1, i % 3 ? C_FLAME : C_GOLD);
  }
  M5.Display.fillEllipse(60, 132, 70, 6, RGB565(30, 34, 34));   // nevoa
  M5.Display.fillEllipse(186, 130, 64, 5, RGB565(38, 42, 42));
  M5.Display.setTextDatum(middle_center);
  if (loadingBoot) {
    // caveira surgindo do escuro; olhos abrem primeiro
    float boneT = (elapsed - 700) / 1900.0f;
    uint16_t bone = lerpCol(RGB565(10, 11, 11), C_BONE, boneT);
    int cx = 120, cy = 36;
    M5.Display.fillEllipse(cx, cy, 19, 18, bone);
    M5.Display.fillRect(cx - 11, cy + 13, 22, 9, bone);
    for (int i = 0; i < 4; i++)
      M5.Display.drawFastVLine(cx - 7 + i * 5, cy + 15, 6, C_BONE_D);
    float eyeT = elapsed / 1200.0f; if (eyeT > 1) eyeT = 1;
    int eyeH = 1 + (int)(eyeT * 5);
    for (int e = -1; e <= 1; e += 2) {
      M5.Display.fillEllipse(cx + e * 8, cy + 2, 5, eyeH, C_BLACK);
      if (elapsed > 350) {
        M5.Display.fillCircle(cx + e * 8, cy + 2, 2, C_EYE);
        M5.Display.fillCircle(cx + e * 8, cy + 2, 4, RGB565(70, 14, 14));
        M5.Display.fillCircle(cx + e * 8, cy + 2, 2, C_EYE);
      }
    }
    M5.Display.fillTriangle(cx - 3, cy + 8, cx + 3, cy + 8, cx, cy + 13,
                            C_BLACK);
    if (elapsed > 2600) {  // chama da Vela acende
      int flick = (millis() / 110) % 2;
      M5.Display.fillTriangle(cx - 5, cy - 18, cx + 5, cy - 18,
                              cx, cy - 30 - flick, C_FLAME2);
      M5.Display.fillCircle(cx, cy - 21, 2, C_BONE);
    }
    // titulo surgindo letra a letra
    int letters = elapsed < 1400 ? 0 : (int)((elapsed - 1400) / 220) + 1;
    if (letters > 10) letters = 10;
    char title[11];
    strncpy(title, "CRYPTBOUND", letters);
    title[letters] = 0;
    M5.Display.setTextSize(3);
    M5.Display.setTextColor(C_BLACK);
    M5.Display.drawString(title, 121, 71);
    M5.Display.setTextColor(lerpCol(C_BONE_D, C_BONE, boneT));
    M5.Display.drawString(title, 120, 70);
    M5.Display.setTextSize(1);
    if (elapsed > 3400) {
      M5.Display.setTextColor(C_FLAME);
      M5.Display.drawString("Souls of the Hollow Crypt", 120, 86);
    }
    drawCandleLit(26, 92, p > 0.35f);
    drawCandleLit(214, 92, p > 0.55f);
    drawCandleLit(48, 100, p > 0.72f);
    drawCandleLit(192, 100, p > 0.86f);
  } else {
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(C_BONE);
    M5.Display.drawString(loadingTitle, 120, 44);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(C_FLAME);
    M5.Display.drawString("a cripta se abre...", 120, 64);
    drawCandleLit(36, 92, p > 0.3f);
    drawCandleLit(204, 92, p > 0.6f);
  }
  // etapa atual + porcentagem
  static const char* STAGES[5] = {
    "abrindo os olhos...", "carregando o mundo...",
    "contando as almas...", "afinando a trilha...",
    "subindo o Wi-Fi do controle..."};
  M5.Display.setTextSize(1);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextColor(C_MUTED);
  M5.Display.drawString(loadingBoot ? STAGES[loadingStage]
                                    : "preparando a cripta...", 120, 100);
  // barra elegante + Vela andando sobre ela
  M5.Display.fillRoundRect(24, 108, 192, 7, 3, RGB565(16, 18, 18));
  M5.Display.drawRoundRect(24, 108, 192, 7, 3, RGB565(58, 60, 58));
  int fillW = (int)(188 * p);
  if (fillW > 0)
    M5.Display.fillRoundRect(26, 110, fillW, 3, 2, C_FLAME2);
  drawVela(28 + (int)(184 * p), 107, DIR_RIGHT, true, false);
  char pct[8];
  snprintf(pct, sizeof(pct), "%d%%", (int)(p * 100));
  M5.Display.setTextDatum(middle_right);
  M5.Display.setTextColor(C_GOLD);
  M5.Display.drawString(pct, 216, 100);
  M5.Display.setTextDatum(middle_center);
  // dica rotativa / como pular
  M5.Display.setTextDatum(middle_center);
  M5.Display.setTextColor(C_BONE_D);
  if (loadingBoot && elapsed > 2600 && (elapsed / 2400) % 2 == 1)
    M5.Display.drawString("BtnA pula o loading", 120, 121);
  else
    M5.Display.drawString(
        LOADING_TIPS[(elapsed / 2400) % 5], 120, 121);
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
  sfxPlay(SFX_HURT);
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
    playFanfare(SONG_FAN_DEATH);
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
      sfxPlay(SFX_DIALOG, (int8_t)(i * 2));
      return;
    }
  }
  // placas
  for (int i = 0; i < 3; i++) {
    float nx = SIGNS[i].tx * TILE + 8, ny = SIGNS[i].ty * TILE + 12;
    if (dist2(frontX, frontY, nx, ny) < 20 * 20) {
      dialogKind = 1; dialogIdx = i; dialogLine = 0;
      state = ST_DIALOG;
      sfxPlay(SFX_SIGN);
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
      state = ST_CUTSCENE;  // tema do final assume (desiredSong)
    } else {
      char buf[44];
      snprintf(buf, sizeof(buf), "O altar pede %d almas (voce: %d)",
               FLAMES_FOR_THRONE, flamesTotal());
      showToast(buf);
      sfxPlay(SFX_ALTAR_DENIED);
    }
    return;
  }
  // ataque com a chama
  swingUntil = millis() + 180;
  sfxPlay(SFX_ATTACK);
  for (int i = 0; i < MAX_GHOST; i++) {
    if (!ghosts[i].alive) continue;
    float gx = ghosts[i].x, gy = ghosts[i].y;
    float reach = ghosts[i].guardian ? 30 : 26;
    if (dist2(frontX, frontY - 6, gx, gy - 6) < reach * reach) {
      if (ghosts[i].guardian && flamesTotal() < FLAMES_FOR_THRONE) {
        showToast("O Guardiao nao apaga assim...");
        sfxPlay(SFX_GUARDIAN_HIT);
        burst(gx, gy - 8, C_GHOST, 5);
      } else {
        ghosts[i].alive = false;
        sfxPlay(SFX_GHOST_FREED);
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
  if (inStart) { state = ST_MAP; sfxPlay(SFX_MAP); return; }
  if (heldA && heldB) {
    if (!bothHeldSince) bothHeldSince = millis();
    if (millis() - bothHeldSince > 550) {
      bothHeldSince = 0;
      state = ST_MAP;
      sfxPlay(SFX_MAP);
      return;
    }
  } else bothHeldSince = 0;

  // BtnB: toque gira 90 graus; segurar anda na direcao que olha
  if (inB) { bDownMs = millis(); bWasHeld = true; }
  if (bWasHeld && !heldB) {
    if (millis() - bDownMs < 220) {
      facing = (Dir)((facing + 3) % 4);  // DOWN->RIGHT->UP->LEFT (horario)
      sfxPlay(SFX_TURN);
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
  if (walkingNow && millis() - lastStepSfxMs > 270) {
    lastStepSfxMs = millis();
    stepSfxAlt = !stepSfxAlt;
    sfxPlay(stepSfxAlt ? SFX_STEP_A : SFX_STEP_B);
  }
  if (walkingNow) {
    float nx = px + mx * WALK_V, ny = py + my * WALK_V;
    bool moved = false;
    if (boxFree(nx, py)) { px = nx; moved = true; }
    if (boxFree(px, ny)) { py = ny; moved = true; }
    if (!moved) {  // bateu: porta trancada merece aviso
      int tx = (int)((px + mx * 12) / TILE);
      int ty = (int)((py + my * 12) / TILE);
      char c = tileAt(tx, ty);
      if ((c == 'D' || c == 'E') && millis() > toastUntil) {
        showToast(c == 'D' ? "Trancada: ache a chave de pedra"
                           : "Trancada: ache a chave do silencio");
        sfxPlay(SFX_DOOR_LOCKED);
      }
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
      playFanfare(SONG_FAN_SOUL);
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
      playFanfare(SONG_FAN_KEY);
      burst(kx, ky - 6, C_GOLD, 11);
      showToast(k == 0 ? "Chave de pedra! A porta a leste abre"
                       : "Chave do silencio! O trono espera");
      saveProgress();
    }
  }

  // porta que abre com a chave: rangido ao atravessar
  char nowTile = tileAt((int)(px / TILE), (int)(py / TILE));
  if ((nowTile == 'D' || nowTile == 'E') && prevTileChar != nowTile)
    sfxPlay(SFX_DOOR_OPEN);
  prevTileChar = nowTile;

  updateGhosts();

  // regiao / capitulo novos
  int8_t r = regionAt(px, py);
  if (r >= 0 && r != curRegion) {
    curRegion = r;
    if (!(visitedMask & (1u << r))) {
      visitedMask |= (1u << r);
      saveProgress();
      if (r == 0 || r == 1) playFanfare(SONG_FAN_SECRET);  // segredo!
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
      playFanfare(SONG_FAN_CHAPTER);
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
  beginLoading(true, ST_MENU, "CRYPTBOUND");
}

void loop() {
  M5.update();
  wifiTick();
  pollInput();
  musicTick();

  switch (state) {
    case ST_LOADING:
      updateLoading();
      if (state == ST_LOADING) drawLoading();
      break;

    case ST_MENU:
      if (inB || inDown) { menuSel = (menuSel + 1) % 6; sfxPlay(SFX_MENU_MOVE); }
      if (inUp) { menuSel = (menuSel + 5) % 6; sfxPlay(SFX_MENU_MOVE); }
      if (inA) {
        sfxPlay(SFX_MENU_OK);
        if (menuSel == 0) {  // continuar de onde parou (posicao salva)
          lives = 3;
          resetGhosts();
          curZone = zoneAt(px);
          curRegion = regionAt(px, py);
          camX = px - SCR_W / 2; camY = py - SCR_H / 2; clampCam();
          showToast(curRegion >= 0 ? REGIONS[curRegion].name : "Cripta");
          beginLoading(false, ST_PLAY, "Continuando");
        } else if (menuSel == 1) {  // novo jogo zera o save
          flamesMask = 0; keysMask = 0; visitedMask = 0;
          unlockedZone = 0; finished = false;
          startZone(0, true);
          beginLoading(false, ST_CUTSCENE, ZONE_TITLE[0]);
        } else if (menuSel == 2) {
          chapterSel = unlockedZone;
          state = ST_CHAPTERS;
        } else if (menuSel == 3) {  // ajuda na tela
          state = ST_HELP;
        } else if (menuSel == 4) {
          soundOn = !soundOn;
          saveProgress();
          if (!soundOn) {
            M5.Speaker.stop();
            fanSong = SONG_NONE; curSfx = -1;
          } else curSong = SONG_NONE;  // tema recomeca do inicio
        } else {
          wifiOn = !wifiOn;
          saveProgress();
          if (wifiOn) { wifiStart(); state = ST_HELP; }  // mostra como conectar
          else wifiStop();
        }
      }
      drawMenu();
      break;

    case ST_HELP:
      if (inA || inB || inStart) { sfxPlay(SFX_MENU_OK); state = ST_MENU; }
      drawHelp();
      break;

    case ST_CHAPTERS:
      if (inB || inDown) { chapterSel = (chapterSel + 1) % N_ZONES; sfxPlay(SFX_MENU_MOVE); }
      if (inUp) { chapterSel = (chapterSel + N_ZONES - 1) % N_ZONES; sfxPlay(SFX_MENU_MOVE); }
      if (inA) {
        if (chapterSel <= unlockedZone) { sfxPlay(SFX_MENU_OK); startZone(chapterSel, true); beginLoading(false, ST_CUTSCENE, ZONE_TITLE[chapterSel]); }
        else sfxPlay(SFX_LOCKED);
      }
      drawChapters();
      break;

    case ST_CUTSCENE:
      if (inA) {
        sfxPlay(SFX_DIALOG, (int8_t)cutLine);
        if (++cutLine >= 5) {
          state = cutIsOutro ? ST_MENU : ST_PLAY;
          stateMs = millis();
        }
      }
      drawCutscene();
      break;

    case ST_DIALOG:
      if (inA) {
        sfxPlay(SFX_DIALOG, (int8_t)(dialogLine * 2));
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
      if (inA || inStart) { sfxPlay(SFX_MAP); state = ST_PLAY; }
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
