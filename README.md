<p align="center">
  <img src="assets/banner.svg" alt="CRYPTBOUND — Souls of the Hollow Crypt" width="920">
</p>

<p align="center">
  <b>Jogo 2D de história em mundo aberto top-down para o M5StickS3</b><br>
  Uma caveirinha, uma cripta apagada e 14 almas para reacender — explore para onde quiser.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/plataforma-M5StickS3-342252?style=for-the-badge" alt="Plataforma M5StickS3">
  <img src="https://img.shields.io/badge/chip-ESP32--S3-1c1232?style=for-the-badge" alt="Chip ESP32-S3">
  <img src="https://img.shields.io/badge/framework-Arduino%20%2B%20M5Unified-46385e?style=for-the-badge" alt="Arduino + M5Unified">
  <img src="https://img.shields.io/badge/vers%C3%A3o-v0.3.2-5c1218?style=for-the-badge" alt="Versão v0.3.2">
  <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-2c203e?style=for-the-badge" alt="Licença MIT">
</p>

<p align="center">
  <img src="assets/gameplay.gif" alt="Vela explorando a Praça das Velas, vista de cima, com a câmera seguindo" width="560">
</p>

<p align="center">
  <i>visão de cima · mundo aberto 64×40 tiles · 10 regiões · 3 capítulos · trilha sonora · controle pelo celular · arte 100% por código</i>
</p>

## ▶ Assista: do loading ao menu

https://github.com/user-attachments/assets/c8786667-5016-4f51-b5c7-c4bf926765a1

<p align="center">
  <img src="assets/loading.gif" alt="Loading cinematográfico do CRYPTBOUND: olhos da caveira no escuro, título surgindo, velas acendendo e barra de progresso" width="560">
</p>

O boot é uma abertura cinematográfica de ~7 segundos sincronizada com a intro
da trilha: olhos vermelhos abrindo no escuro, a caveira surgindo, o título
**CRYPTBOUND** letra a letra, velas acendendo, a Vela andando sobre a barra
de progresso e etapas reais (mundo → almas → trilha → Wi-Fi do controle),
com dicas da cripta rotativas. Sem paciência? **BtnA pula** depois de 2,6s.
Continuar, novo jogo e capítulos têm um loading curto no mesmo estilo.

> 🕯️ As imagens deste README são renderizadas a partir do mesmo mapa e do mesmo desenho
> que o firmware faz na tela (`scripts/gen_media.py` lê o mundo direto do `cryptbound.ino`).
> Não são fotos do aparelho.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📱 Como usar o controle pelo celular (Wi-Fi)

O M5StickS3 sobe a própria rede Wi-Fi e o celular vira um **controle retrô personalizado**
— carcaça de portátil antigo da cripta, telinha LCD com a caveirinha, cruz clássica
(diagonais nos cantos), A/B redondos e SELECT/START em pílula. É rapidinho:

1. **Ligue o jogo** e espere chegar no menu
2. No menu, deixe **WiFi controle: ON** (se estiver OFF, selecione e aperte **BtnA** —
   a tela de ajuda abre sozinha mostrando os próximos passos)
3. No celular, abra o Wi-Fi e conecte na rede **CRYPTBOUND-CTRL** — **não tem senha**
4. A página do controle **abre sozinha** (portal cativo). Se não abrir, abra o
   navegador e acesse **http://192.168.4.1**
5. **Jogue pelo celular**: direcional para explorar, **A** interage/ataca,
   **B** anda na direção que a Vela olha e **START/MAPA** abre o mapa do mundo

<table>
  <tr>
    <td align="center" width="55%">
      <img src="assets/controle-celular.png" alt="Controle retrô do CRYPTBOUND no celular: carcaça de portátil antigo, tela LCD com caveirinha, cruz, A, B, SELECT e START" width="100%"><br>
      <sub><b>No celular</b> — o controle retrô que abre ao conectar na rede do jogo (vire o celular de lado!)</sub>
    </td>
    <td align="center" width="45%">
      <img src="assets/ajuda.png" alt="Tela Como jogar no M5StickS3, com o passo a passo do controle pelo celular" width="100%"><br>
      <sub><b>No aparelho</b> — menu → <b>Como jogar</b> mostra o passo a passo na telinha</sub>
    </td>
  </tr>
</table>

> ⚠️ **Avisos rápidos**
> - Nessa rede **não tem internet** — é normal: ela serve só para o controle.
> - O Android pode avisar que a rede está "sem internet" e perguntar se quer
>   continuar conectado: toque em **manter/conectar mesmo assim**.
> - **Nenhum dado é coletado**: a página só envia os botões apertados.
> - **Funciona sem celular**: os botões físicos BtnA/BtnB fazem tudo
>   (veja [Controles](#-controles--só-2-botões) mais abaixo).

## 📖 A história

A caveirinha **Vela** acorda num cemitério onde o **Guardião do Silêncio** apagou todas as almas.

Não há fase nem caminho único: o mundo é aberto e você explora na ordem que quiser.
Reacenda as **14 chamas das almas** escondidas pelas regiões, encontre as **duas chaves** —
a de pedra e a do silêncio —, converse com os mortos que ainda restam, leia as placas
e leve pelo menos **8 almas** ao altar do trono, a leste.

> *“VELA: As almas da cripta apagaram. Todas elas. Vou reacender cada chama. Uma por uma.”*

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/dialogo.png" alt="Cutscene do capítulo 1 — O Despertar" width="100%"><br>
      <sub><b>Capítulo 1 — O Despertar</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/cutscene-cap2.png" alt="Cutscene do capítulo 2 — Além da Porta de Pedra" width="100%"><br>
      <sub><b>Capítulo 2 — Além da Porta de Pedra</b></sub>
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

## 🗺️ O mundo — aberto, de verdade

Um mapa contínuo de **64×40 tiles (1024×640 px)**, visto de cima, com câmera que segue
a Vela com scroll suave. Nada de andar só para frente: norte, sul, leste, oeste e diagonais
(no celular), colisão com paredes, árvores, túmulos, estantes, pilares e a água do Poço.

<p align="center">
  <img src="assets/mundo-completo.png" alt="O mundo inteiro do CRYPTBOUND: 64x40 tiles, regiões, portas, lago e altar" width="860">
</p>

- **10 regiões** interligadas sem telas de fase: Cemitério, Túmulo Secreto, Bosque Secreto,
  Salão das Velas, Biblioteca Morta, Praça das Velas, Poço das Almas, Santuário,
  Antecâmara e Trono do Guardião
- **Segredos**: um bosque escondido ao norte do Salão e uma **parede falsa** no Túmulo
- **Portas trancadas** no caminho: a de pedra e a do silêncio pedem a chave certa
- **Fantasma vagueando** por cada região — eles perseguem devagar quando você chega perto
- **Mapa do mundo** (segurar A+B) com chamas restantes nas regiões já exploradas
- **Save automático** em NVS: posição exata, direção, almas, chaves, regiões visitadas,
  capítulo liberado, som e Wi-Fi (save da v0.1 migra mantendo almas e chaves)

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/mapa.png" alt="Mapa do mundo dentro do jogo" width="100%"><br>
      <sub><b>Mapa no jogo</b> — o mundo inteiro, chamas, chaves e a Vela piscando</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/capitulos.png" alt="Tela de seleção de capítulos" width="100%"><br>
      <sub><b>Seleção de capítulos</b> — atalho para cada zona já liberada</sub>
    </td>
  </tr>
</table>

### 🏰 As regiões

<table>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-cemiterio.png" alt="Cemitério, onde a Vela acorda" width="100%"><br>
      <sub><b>Cemitério</b> — onde tudo começa</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-tumulo.png" alt="Túmulo Secreto, onde dorme a chave de pedra" width="100%"><br>
      <sub><b>Túmulo Secreto</b> 🔑 chave de pedra</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-bosque.png" alt="Bosque Secreto, ao norte do Salão" width="100%"><br>
      <sub><b>Bosque Secreto</b> 🌲 segredo</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-salao.png" alt="Salão das Velas e a Vela Anciã" width="100%"><br>
      <sub><b>Salão das Velas</b> 👵</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-biblioteca.png" alt="Biblioteca Morta e o Bibliotecário" width="100%"><br>
      <sub><b>Biblioteca Morta</b> 📚</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-praca.png" alt="Praça das Velas" width="100%"><br>
      <sub><b>Praça das Velas</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-poco.png" alt="Poço das Almas, lago com ponte" width="100%"><br>
      <sub><b>Poço das Almas</b> 🌉 ponte sobre o lago</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-santuario.png" alt="Santuário, onde está a chave do silêncio" width="100%"><br>
      <sub><b>Santuário</b> 🔑 chave do silêncio</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/regiao-antecamara.png" alt="Antecâmara e o Ferreiro de Ossos" width="100%"><br>
      <sub><b>Antecâmara</b> 🔨</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/regiao-trono.png" alt="Trono do Guardião" width="100%"><br>
      <sub><b>Trono do Guardião</b> 👑</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/gameplay.png" alt="Vela explorando a Praça das Velas" width="100%"><br>
      <sub><b>Explorando</b> — câmera seguindo a Vela</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/guardiao.png" alt="Vela diante do Guardião e do altar" width="100%"><br>
      <sub><b>O altar</b> 🕯️ leve 8+ almas</sub>
    </td>
  </tr>
</table>

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 👻 Personagens

<p align="center">
  <img src="assets/personagens.png" alt="Ficha de personagens top-down: Vela nas direções, Fantasma, Guardião, Vela Anciã, Bibliotecário e Ferreiro de Ossos" width="820">
</p>

| Personagem | Quem é |
|---|---|
| 🕯️ **Vela** | A caveirinha protagonista, animada nas 4 direções, com a chaminha acesa sobre a cabeça |
| 👑 **Guardião do Silêncio** | O fantasma coroado que apagou as almas e guarda o altar do trono |
| 👵 **Vela Anciã** | Espera no Salão das Velas; sabe onde dorme a chave de pedra |
| 📚 **Bibliotecário** | Guarda a Biblioteca Morta e conhece o segredo do Santuário |
| 🔨 **Ferreiro de Ossos** | Espera na Antecâmara e sabe do que o Guardião tem medo |
| 👻 **Fantasmas famintos** | Vagueiam pelas regiões e perseguem devagar — ataque com a chama (BtnA) para libertá-los |

## 🔑 Itens e segredos

<p align="center">
  <img src="assets/itens.png" alt="Ficha de itens: chama da alma, chaves, porta trancada, altar e espinhos" width="820">
</p>

- **14 chamas das almas** escondidas pelo mundo — atrás de árvores, numa ilha do Poço,
  depois da parede falsa...
- **Chave de pedra** no Túmulo Secreto (noroeste), **chave do silêncio** no Santuário (nordeste)
- **Placas** pelo caminho contam a história e apontam direções — chegue perto e aperte BtnA
- **Altar do trono**: leve **8+ almas** e interaja para acender o final
- **Espinhos** e fantasmas custam vidas — você tem 3, e renasce na entrada do capítulo

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 🎮 Controles — só 2 botões!

<p align="center">
  <img src="assets/menu.png" alt="Menu principal do CRYPTBOUND sobre o cemitério top-down" width="480">
</p>

| Ação | Como |
|---|---|
| 🔄 Virar 90° | **Toque no BtnB** (gira no sentido horário; a setinha mostra a direção) |
| 🚶 Andar | **Segurar BtnB** — a Vela anda na direção que olha |
| 💬 Interagir | **BtnA** perto de NPC, placa ou altar |
| 🔥 Atacar | **BtnA** com um fantasma na frente (golpe de chama) |
| 🗺️ Abrir o mapa | **Segurar BtnA + BtnB** |
| ↕️ Trocar opção no menu | **BtnB** · confirmar com **BtnA** |
| ❓ Ver como jogar | Menu → **Como jogar** (passo a passo do celular e dos botões na tela) |

## 📱 Controle pelo celular — detalhes

O passo a passo completo está logo no começo deste README, em
[Como usar o controle pelo celular](#-como-usar-o-controle-pelo-celular-wi-fi),
e também na telinha do aparelho (menu → **Como jogar**). Resumo dos botões do gamepad:

| No celular | O que faz |
|---|---|
| 🕹️ **Direcional** | Explora em 8 direções, com diagonais |
| 🅰️ **A** | Interage (NPC/placa/altar) ou ataca com a chama |
| 🅱️ **B** | Anda na direção que a Vela olha |
| 🗺️ **START** | Abre o mapa do mundo |
| 📳 **SELECT** | Liga/desliga a vibração do toque |
| 💀 **Tela do controle** | Mostra o status e o último botão apertado |

Dá pra ligar/desligar no menu (**WiFi controle: ON/OFF**) — ao ligar, a tela de ajuda
abre automaticamente com a rede e os passos. Com o Wi-Fi ligado, o rodapé do menu
também mostra a rede (**CRYPTBOUND-CTRL**) para conectar.

## 🎵 Som — trilha de respeito

Sequenciador próprio não-bloqueante com **órgão, baixo, arpejo, sino/caixa de
música e pad** simultâneos no speaker do M5StickS3. Tudo original, em ré menor,
composto em `scripts/gen_music.py` (fonte única das notas):

| Tema | Quando toca |
|---|---|
| 🌑 **Intro do loading** | abertura cinematográfica, sincronizada com os olhos/velas |
| 🕯️ **Tema do menu** | menu e capítulos — intro de sino + tema + variação, ~62s de loop |
| 🗺️ **Exploração** | no mundo, ambiente dark esparso que ganha camadas a cada capítulo |
| 👑 **Tensão do Guardião** | perto do trono/Guardião: pedal em ré, coração e trítono distante |
| 📖 **Cutscene** | caixa de música sombria nos diálogos de capítulo |
| 🌅 **Final** | amanhecer em ré maior ao acender o altar |
| ✨ **Fanfarras** | alma reacendida, chave, segredo descoberto, capítulo novo, morte |

E SFX em sequências no mesmo padrão: passos alternados, virar, ataque de chama,
fantasma libertado, dano, diálogo (tom muda por personagem/linha), placa, porta
trancada rangendo, porta abrindo com a chave, altar negado, mapa e menu.
As trocas de tema acontecem na fronteira do compasso, sem cortar a frase.
Dá pra desligar no menu (**Som: OFF**).

## 📚 Capítulos

| Capítulo | Regiões |
|---|---|
| **1 · O Despertar** | Cemitério, Túmulo Secreto, Bosque Secreto e Salão das Velas |
| **2 · Além da Porta de Pedra** | Praça das Velas, Biblioteca Morta, Poço das Almas e Santuário |
| **3 · O Guardião** | Antecâmara e Trono do Guardião |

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
│   └── cryptbound.ino    o jogo inteiro (mundo aberto top-down, história, som, arte, portal)
├── assets/               banner, divisor, screenshots, GIFs e vídeo loading→menu
├── scripts/
│   ├── gen_media.py      renderiza as imagens lendo o mapa do firmware
│   ├── gen_music.py      compõe a trilha (tabelas do firmware + preview em áudio)
│   └── gen_video.py      vídeo fiel do loading até o menu, com som
├── docs/
│   └── PLANO.md          plano de evolução diária
└── .github/workflows/    CI de compilação (arduino-cli + M5Unified)
```

## 🗺️ Roadmap

Veja [docs/PLANO.md](docs/PLANO.md) — o jogo evolui um pouco todo dia: novas regiões,
chefe com padrões de ataque, itens, conquistas e mais história.

<p align="center"><img src="assets/divisor.svg" alt="" width="760"></p>

## 📄 Licença

MIT. História, personagens, mundo, música e arte são originais deste projeto.

<p align="center">
  <i>🕯️ Reacenda cada chama. Uma por uma. 💀</i>
</p>
