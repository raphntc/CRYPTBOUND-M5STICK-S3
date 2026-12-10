<p align="center">
  <img src="assets/banner.svg" alt="CRYPTBOUND — Souls of the Hollow Crypt" width="920">
</p>

<p align="center">
  <b>Jogo 2D de história e exploração para o M5StickS3</b><br>
  Uma caveirinha, uma cripta apagada e 14 almas para reacender.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/plataforma-M5StickS3-342252?style=for-the-badge" alt="Plataforma M5StickS3">
  <img src="https://img.shields.io/badge/chip-ESP32--S3-1c1232?style=for-the-badge" alt="Chip ESP32-S3">
  <img src="https://img.shields.io/badge/framework-Arduino%20%2B%20M5Unified-46385e?style=for-the-badge" alt="Arduino + M5Unified">
  <img src="https://img.shields.io/badge/vers%C3%A3o-v0.1.0-6e1e28?style=for-the-badge" alt="Versão v0.1.0">
  <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-2c203e?style=for-the-badge" alt="Licença MIT">
</p>

<p align="center">
  <img src="assets/gameplay.gif" alt="Vela atravessando o Salão das Velas e pulando um fantasma" width="560">
</p>

<p align="center">
  <i>10 salas interligadas · 3 capítulos · mapa explorável · trilha sonora · controle pelo celular · arte 100% por código</i>
</p>

> 🕯️ As imagens deste README são renderizadas a partir do mesmo desenho que o firmware
> faz na tela (`scripts/gen_media.py` espelha a paleta e os bonecos do código).
> Não são fotos do aparelho.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📖 A história

A caveirinha **Vela** acorda numa cripta onde o **Guardião do Silêncio** apagou todas as almas.

Para libertar a cripta, ela precisa explorar as salas, reacender as **14 chamas das almas**
escondidas pelo mapa, encontrar as **duas chaves** — a de pedra e a do silêncio —, conversar
com os mortos que ainda restam e levar pelo menos **8 almas** ao altar do trono.

> *“VELA: As almas da cripta apagaram. Todas elas. Vou reacender cada chama. Uma por uma.”*

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/dialogo.png" alt="Cutscene do capítulo 1 — O Despertar" width="100%"><br>
      <sub><b>Capítulo 1 — O Despertar</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/cutscene-cap2.png" alt="Cutscene do capítulo 2 — Corredor das Velas" width="100%"><br>
      <sub><b>Capítulo 2 — Corredor das Velas</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/cutscene-cap3.png" alt="Cutscene do capítulo 3 — O Guardião" width="100%"><br>
      <sub><b>Capítulo 3 — O Guardião</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/final.png" alt="Tela final — as almas voltam a dançar" width="100%"><br>
      <sub><b>Final — “Boa noite, Guardião.”</b></sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🗺️ O mapa — uma cripta para explorar

Não é fase linear: é uma cripta para explorar, voltar e fuçar segredos.

<p align="center">
  <img src="assets/mapa-completo.png" alt="Mapa completo da cripta: 10 salas em 3 capítulos" width="820">
</p>

- **10 salas** em 3 zonas/capítulos, ligadas por portas e subidas
- **Segredos**: salas acima do caminho principal guardam chaves e almas
- **Portas trancadas** que pedem a chave certa — backtracking de verdade
- **Minimapa** da cripta (segurar A+B), com salas visitadas e onde você está
- **Save automático** em NVS: sala, almas, chaves, salas visitadas, zona, som e Wi-Fi

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/mapa.png" alt="Minimapa da cripta dentro do jogo" width="100%"><br>
      <sub><b>Minimapa no jogo</b> — salas visitadas e a chama onde você está</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/capitulos.png" alt="Tela de seleção de capítulos" width="100%"><br>
      <sub><b>Seleção de capítulos</b> — os próximos destravam ao avançar</sub>
    </td>
  </tr>
</table>

### 🏰 As salas

<table>
  <tr>
    <td align="center" width="33%">
      <img src="assets/sala-entrada.png" alt="Entrada da Cripta" width="100%"><br>
      <sub><b>1 · Entrada da Cripta</b></sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/gameplay.png" alt="Salão das Velas" width="100%"><br>
      <sub><b>2 · Salão das Velas</b></sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/sala-tumulo.png" alt="Túmulo Secreto, onde dorme a chave de pedra" width="100%"><br>
      <sub><b>3 · Túmulo Secreto</b> 🔑</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/sala-porta.png" alt="Porta de Pedra trancada" width="100%"><br>
      <sub><b>4 · Porta de Pedra</b> 🔒</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/sala-biblioteca.png" alt="Biblioteca Morta e o Bibliotecário" width="100%"><br>
      <sub><b>6 · Biblioteca Morta</b></sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/sala-poco.png" alt="Poço das Almas, com espinhos e fantasma" width="100%"><br>
      <sub><b>7 · Poço das Almas</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/sala-santuario.png" alt="Santuário, onde está a chave do silêncio" width="100%"><br>
      <sub><b>8 · Santuário</b> 🔑</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/sala-antecamara.png" alt="Antecâmara e o Ferreiro de Ossos" width="100%"><br>
      <sub><b>9 · Antecâmara</b></sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/guardiao.png" alt="Trono do Guardião e o altar das almas" width="100%"><br>
      <sub><b>10 · Trono do Guardião</b> 🕯️</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 👻 Personagens

<p align="center">
  <img src="assets/personagens.png" alt="Ficha de personagens: Vela, Fantasma, Guardião, Vela Anciã, Bibliotecário e Ferreiro de Ossos" width="820">
</p>

| Personagem | Quem é |
|---|---|
| 🕯️ **Vela** | A caveirinha protagonista, com a chaminha acesa sobre a cabeça |
| 👑 **Guardião do Silêncio** | O fantasma coroado que apagou as almas e guarda o trono |
| 👵 **Vela Anciã** | Morta amigável do Salão das Velas; sabe onde dorme a chave de pedra |
| 📚 **Bibliotecário** | Guarda a Biblioteca Morta e conhece o segredo do Santuário |
| 🔨 **Ferreiro de Ossos** | Espera na Antecâmara e sabe do que o Guardião tem medo |
| 👻 **Fantasmas famintos** | Patrulham as salas — pise neles para libertá-los |

## 🔑 Itens e segredos

<p align="center">
  <img src="assets/itens.png" alt="Ficha de itens: chama da alma, chaves, porta trancada, altar e espinhos" width="820">
</p>

- **14 chamas das almas** escondidas pelas salas — algumas bem fora do caminho
- **Chave de pedra** no Túmulo Secreto, **chave do silêncio** no Santuário
- **Altar do trono**: leve **8+ almas** para acender o final
- **Espinhos** e fantasmas custam vidas — você tem 3

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🎮 Controles — só 2 botões!

<p align="center">
  <img src="assets/menu.png" alt="Menu principal do CRYPTBOUND" width="480">
</p>

| Ação | Como |
|---|---|
| 🚶 Andar | **Segurar BtnB** (a Vela anda na direção que olha) |
| 🔄 Virar de direção | **Toque duplo no BtnB** |
| 🦘 Pular / pulo duplo | **BtnA** (apertar de novo no ar) |
| 👻 Derrotar fantasma | Pular **em cima** dele |
| 🗺️ Abrir o mapa | **Segurar BtnA + BtnB** |
| 💬 Avançar diálogo / confirmar | **BtnA** |
| ↕️ Trocar opção no menu | **BtnB** |

## 📱 Controle pelo celular (Wi-Fi)

O jogo sobe a própria rede Wi-Fi **CRYPTBOUND-CTRL** com um portal cativo de controle —
o celular vira um gamepad:

<p align="center">
  <img src="assets/controle-celular.png" alt="Gamepad web do CRYPTBOUND no celular" width="640">
</p>

1. No celular, conecte na rede **CRYPTBOUND-CTRL** (sem senha)
2. A página do controle abre sozinha (se não abrir, acesse `http://192.168.4.1`)
3. Use o **direcional** para mover a Vela, **A** para pular, **B** para andar na direção
   que ela olha e **START/MAPA** para abrir o mapa da cripta

É só controle: nenhum dado é coletado. E o jogo funciona **100% sem celular** — os botões
físicos BtnA/BtnB fazem tudo. Dá pra ligar/desligar o Wi-Fi no menu
(**WiFi controle: ON/OFF**); com ele ligado, o menu mostra a rede para conectar.

## 🎵 Som

Trilha original esparsa em ré menor tocando em loop no menu, nos capítulos, nas cutscenes e no
mapa (com sub-oscilador), e efeitos sintetizados no jogo: pulo, pulo duplo, alma reacendida,
chave, dano, fantasma libertado, porta e seleção de menu. Dá pra desligar no menu (**Som: OFF**).

## 📚 Capítulos

| Capítulo | Salas |
|---|---|
| **1 · O Despertar** | Entrada da Cripta, Salão das Velas, Túmulo Secreto e a Porta de Pedra |
| **2 · Corredor das Velas** | Corredor das Velas, Biblioteca Morta, Poço das Almas e o Santuário |
| **3 · O Guardião** | Antecâmara e o Trono do Guardião |

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🚀 Como compilar e gravar

Pré-requisitos: placa **M5StickS3** no Arduino IDE (ou `arduino-cli`), core **ESP32** e
biblioteca **M5Unified** (que traz a M5GFX).

```bash
arduino-cli core install esp32:esp32 \
  --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli lib install M5Unified M5GFX
arduino-cli compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=cdc,USBMode=default" \
  cryptbound/cryptbound.ino
arduino-cli upload -p <PORTA> --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=cdc,USBMode=default" \
  cryptbound/cryptbound.ino
```

No Arduino IDE: abra `cryptbound/cryptbound.ino`, selecione a placa M5StickS3 e grave normalmente.
O CI do GitHub compila o jogo a cada push para pegar quebras sem precisar do aparelho.

## 🗂️ Estrutura do projeto

```
cryptbound/
├── cryptbound/
│   └── cryptbound.ino    o jogo inteiro (história, mapa, salas, som, arte, portal)
├── assets/               banner, divisor, screenshots, fichas e GIF do README
├── scripts/
│   └── gen_media.py      renderiza as imagens a partir do desenho do jogo
├── docs/
│   └── PLANO.md          plano de evolução diária
└── .github/workflows/    CI de compilação (arduino-cli + M5Unified)
```

## 🗺️ Roadmap

Veja [docs/PLANO.md](docs/PLANO.md) — o jogo evolui um pouco todo dia: novas salas,
chefe com padrões de ataque, itens, conquistas e mais história.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📄 Licença

MIT. História, personagens, mapa, música e arte são originais deste projeto.

<p align="center">
  <i>🕯️ Reacenda cada chama. Uma por uma. 💀</i>
</p>
