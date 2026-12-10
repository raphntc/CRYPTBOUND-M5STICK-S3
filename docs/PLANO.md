# CRYPTBOUND — Plano de evolução

Jogo 2D de história e exploração para M5StickS3. Este plano é atualizado a
cada entrega; a rotina diária avança **um item por dia**, sempre com README e
imagens fiéis ao firmware, sem quebrar o save de quem já joga.

## Estado atual (v0.1.0 — 2026-12-10)

- [x] Menu principal (Continuar / Novo jogo / Capítulos / Som) com trilha original em loop
- [x] Mapa explorável: 10 salas interligadas em 3 zonas/capítulos
- [x] Minimapa da cripta (A+B) com salas visitadas e posição atual
- [x] 14 chamas das almas escondidas, 2 chaves, portas trancadas, backtracking
- [x] 3 NPCs com diálogos de dica (Vela Anciã, Bibliotecário, Ferreiro de Ossos)
- [x] Cutscenes de abertura por capítulo + final no altar (8+ almas)
- [x] Fantasmas patrulheiros, pisão que liberta, espinhos, 3 vidas, partículas
- [x] Save completo em NVS (sala, almas, chaves, visitadas, zona, som)
- [x] Arte 100% por código; banner, screenshots e GIF renderizados do desenho
- [x] Controle pelo celular: AP CRYPTBOUND-CTRL + portal cativo com gamepad web
      (direcional + A/B + START), sem coletar dados; botões físicos funcionam sem Wi-Fi
- [x] CI de compilação no GitHub Actions (arduino-cli + M5Unified)

## Próximas entregas (ordem sugerida)

### Mapa e exploração
- [ ] Sala secreta nova na zona 2 (parede falsa no Poço das Almas)
- [ ] Atalhos destraváveis (porta que abre dos dois lados depois de passar)
- [ ] Itens permanentes: bota de osso (pulo mais alto), capa de cinzas (dash)
- [ ] Minimapa com ícones de chave/alma restante por sala visitada

### História e personagens
- [ ] Diálogos que mudam conforme o progresso (NPCs reagem às chaves/almas)
- [ ] Cutscene curta ao pegar cada chave
- [ ] Final alternativo com as 14 almas (final verdadeiro)
- [ ] Diário da Vela: tela com o resumo da história até aqui

### Gameplay
- [ ] Guardião com padrões: investida, invocação de fantasmas, fases por almas
- [ ] Inimigo novo: morcego de cripta (voa em senoide)
- [ ] Plataformas móveis e blocos que caem
- [ ] Checkpoint de vela acesa (respawn na sala sem perder vidas)

### Áudio e visual
- [ ] Tema por zona (variação da trilha no capítulo 2 e 3)
- [ ] Transição de fade entre salas
- [ ] Poeira ambiente e morcegos ao fundo
- [ ] Tela de título animada (almas subindo)

### Qualidade
- [ ] Testes de lógica fora do hardware (harness com stubs, como o de sintaxe)
- [ ] Balanceamento: tempo por sala, dificuldade dos espinhos/fantasmas
- [ ] Versão do save com migração (não apagar progresso em updates)

## Regras do projeto

- História, personagens, mapa, música e arte **originais**; nada de assets de terceiros.
- Controles sempre em 2 botões; documentar qualquer mudança no README.
- README e imagens sempre fiéis ao firmware (regenerar com `scripts/gen_media.py`).
- Verificação sem hardware declarada com honestidade; CI verde não é teste no aparelho.
