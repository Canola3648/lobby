# Lobby — contexto para o Claude Code

Lobby é um ambiente gráfico Linux no estilo console, inspirado na interface (HOME Menu) do Nintendo Switch. Roda em PC comum e em handhelds, x64 e ARM64. É um produto independente: não reaproveita nada do SpartanOS.

Leia também:
- `docs/especificacao-ui.md` — todas as telas e regras de interface já decididas.
- `docs/plano-de-desenvolvimento.md` — fases, critérios de pronto, metas e riscos.
- `mockup/*.dc.html` — mockup navegável de referência (HTML). É a base oficial da UI; o código QML deve reproduzir o que está nele.
- Mockup online: https://claude.ai/artifact/LA7Bc2t5TSjdMHYvfk3GTX
- Plano online: https://claude.ai/artifact/5gaCQU228izv4tFSEPieWQ

## Stack (decidida)

| Camada | Escolha |
|---|---|
| Base | Debian (amd64 e arm64) |
| Interface | Qt 6 + QML, lógica em C++20 |
| Build | CMake |
| Camada gráfica | cage para o ambiente em todos os PCs (o gamescope não existe no Debian 13); gamescope opcional por jogo, só se instalado e com Vulkan completo. Mais tarde o shell vira o próprio compositor (QtWaylandCompositor) |
| Controles | SDL2 (tipo/família do controle, rótulos dos botões) |
| Serviços | NetworkManager, PipeWire, BlueZ, UPower e logind, via QtDBus |
| Permissões | polkit; o shell é o agente de autenticação (polkit-qt) |
| Navegador | QtWebEngine, em processo separado (`lblaunch-browser`) |
| Pacotes | .deb (debhelper); `lblaunch` e `lblaunch-session` por arquitetura, `lblaunch-data` (QML, ícones, sons) como `all` |
| CI | Sem CI na nuvem: script local `scripts/build-e-testar.sh` (configura, compila e roda os testes). ARM64 testado depois, em aparelho ou chroot |

## Regras que não podem ser quebradas

1. **Leve:** shell parado abaixo de 150–200 MB de RAM; sistema ocioso abaixo de 400 MB; 60 fps no PC fraco; GPU mínima Intel HD 4000 via cage.
2. **x64 e ARM64:** toda opção existe nas duas arquiteturas. Recurso que depende de software só x64 (ex.: Steam) aparece só onde funciona e some sem erro na outra.
3. **Controle primeiro:** tudo navegável com controle; teclado e mouse totalmente suportados como apoio.
4. **Sem ISO própria:** o Lobby é instalado sobre uma Debian já configurada (sessão "Lobby" na tela de login da distro).
5. **Pastas padrão XDG** (via `QStandardPaths`): capturas em Imagens, vídeos em Vídeos, downloads em Downloads. Nada de pastas próprias.
6. **Nada da Nintendo:** layout e comportamento inspirados no Switch, mas ícones, sons, fontes, glifos de botões, nomes e cor de destaque próprios. Nenhum asset, logo ou personagem da Nintendo ou de outras marcas.
7. **Idioma da interface e dos comentários do projeto:** português do Brasil.

## Entrada

- Teclado: Enter = confirmar, Esc = voltar, Super = Home, setas = navegar, Page Up/Down = L/R, F1/F2 = ações extras.
- Mouse: passar por cima seleciona, clique confirma, botão direito volta, roda rola listas.
- Confirmar automático pela família do controle: controles Nintendo confirmam no botão da direita (A); Xbox, PlayStation e genéricos no de baixo. Cada controle segue o próprio padrão. Opção escondida em Controles e sensores para forçar o layout.
- Rodapé: o desenho no canto esquerdo é a silhueta do dispositivo em uso (só o desenho, sem nome) e as dicas trocam o botão pela posição. **O controle tem prioridade:** com qualquer controle conectado, mostra o controle (com vários, o que fez o último comando, como no Switch); teclado e mouse (um ícone só, juntos) só aparecem quando não há controle. Com controle conectado, digitar no teclado físico não abre o teclado virtual nem troca o rodapé.

## Estrutura do repositório (planejada)

```
lblaunch/
├── shell/        # lblaunch: C++ + QML
│   ├── qml/        # telas
│   ├── components/ # tiles, botões redondos, rodapé, linhas de configuração, diálogos, ícone de usuário
│   ├── input/      # motor de foco, SDL2, teclado, mouse, glifos por dispositivo
│   └── backends/   # NetworkManager, BlueZ, PipeWire, UPower, logind, polkit
├── session/      # lblaunch-session (cage + shell), lblaunch-autologin (entrada direta pelo tty1)
├── launcher/     # lista e abre jogos e apps
├── browser/      # lblaunch-browser (QtWebEngine)
├── assets/       # ícones, sons, fontes, glifos próprios
├── packaging/    # .deb e repositório apt
├── tests/        # Qt Quick Test
├── scripts/      # build e testes locais
├── spikes/       # testes de viabilidade descartáveis (ex.: compositor)
└── docs/
```

## Próximo passo

Fases 0 a 5 concluídas; Fase 6 com Galeria, Página do usuário, Controles, Novidades, Cartuchos digitais e Navegador. Ficam para o final, a pedido do usuário: gerar os .deb (precisa de debhelper). Falta da Fase 6: conferir Energia e a Loja/Jogo compartilhado (ainda telas provisórias).

Fase 6: `TelaConfiguracoes` é a base de telas divididas (`titulo`, `comAvatar`, `prefixo` das seções); a Página do usuário (`TelaUsuario.qml` + `perfil/Perfil*.qml`) usa ela. Tempo de jogo: `Biblioteca.registrarTempo` ao fechar o jogo, `historico()`. Controles (`TelaControles.qml`): `Entrada.controles` (ordem dos jogadores), `iniciarOrdem`/`finalizarOrdem` (L + R), `vibrar` (o SDL faz o rumble). Novidades (`backends/novidades.*`): canais em `assets/novidades/canais.json` (canal do Lobby local + feeds RSS/Atom, baixados no máximo 1 vez por hora, cache em ~/.cache/lblaunch/novidades); `LBLAUNCH_NOVIDADES_SEM_REDE=1` nos testes. Cartuchos digitais (`TelaCartuchos.qml`): todos os jogos instalados. Navegador: `browser/` (lblaunch-browser, só compila com qt6-webengine-dev), aberto por `Execucao.iniciarNavegador` no lugar do jogo, sem DISPLAY (não sobe Xwayland); lê o controle pelo próprio SDL (cursor no analógico, A clica) e pede texto ao shell pelo D-Bus da sessão (`org.lblaunch.Shell` `/Teclado` `org.lblaunch.Teclado.PedirTexto`, `backends/tecladoremoto.*`). `--abrir=lblaunch-browser` abre o navegador ao iniciar. Controle no navegador: cursor visível desde o início, confirmar sempre clica; `modoMenu` (menu +) e `modoLista` (<select> aberto, vira setas/Enter/Esc) param o cursor; zoom base = escala da tela (150% no Full HD); tela cheia de vídeo esconde as barras e voltar sai dela. Bloqueio de anúncios (ligado por padrão, `browser/bloqueador.*`): QWebEngineUrlRequestInterceptor com EasyList, EasyList Portuguese e EasyPrivacy (só regras de domínio `||x^`, `$third-party`, exceções `@@` e CSS `##`), baixadas em ~/.cache/lblaunch/navegador/listas e renovadas a cada 4 dias; liga/desliga no menu. Favoritos (`browser/favoritos.*`): ~/.local/share/lblaunch/lblaunch-browser/favoritos.json, aparecem também na página inicial. Limpar dados de navegação: marca em lblaunch-browser.ini e o navegador se reabre via execv (mesmo pid, o shell não percebe), apagando as pastas do QtWebEngine antes de iniciar. Teste do navegador: `LBLAUNCH_NAV_ROTEIRO="ms:acao,..."` (mover:x:y, rolar:dx:dy, abrir:url, captura:png, sair ou botão confirmar/voltar/l/r/cima/esquerda/mais/acima/abaixo); as variáveis `LBLAUNCH_NAV_*` passam do shell para o navegador. Um software por vez: abrir outro com algo aberto mostra antes a tela "Fechar o software em uso?" (`Main.trocarPara`); confirmou, fecha, espera sair e segue ("Quem vai usar" para jogos). Cursor no jogo: o do sistema fica em branco e o compositor desenha o cursor que o jogo pede (`WaylandCursorItem`), que some após 5 s parado.

Fase 4 (Configurações): `shell/qml/TelaConfiguracoes.qml` + `shell/qml/secoes/Secao*.qml` (uma por seção); backends em `shell/backends/` (Configuracoes, Armazenamento, Internet, Redes/NM, Bluetooth/BlueZ, Audio/wpctl, Brilho/logind, Sistema/timedated-hostnamed-localed, Usuarios/AccountsService, AgentePolkit = cartão de senha). D-Bus: nunca QDBusInterface (introspecção bloqueia); use QDBusMessage com timeout e confira se o serviço está registrado. Chamadas que passam pelo polkit têm de ser assíncronas (o agente está no mesmo processo).

Fase 5 (Jogos e apps): `launcher/biblioteca.*` lê os .desktop das pastas XDG (categoria Game/Emulator) e vira os tiles, ordenados pelo último uso. `launcher/execucao.*` abre um jogo por vez em grupo de processos próprio (fechar = SIGTERM, SIGKILL após 5 s), com X11 sob demanda: o shell reserva o display (`/tmp/.X<n>-lock` e os sockets) e só sobe o Xwayland rootful (`-listenfd`) quando um cliente X11 conecta. A janela do Xwayland só aparece se o jogo não tiver janela Wayland própria (ex.: SuperTux usa GLEW e abre o X11, mas desenha em Wayland). O shell é um compositor Wayland aninhado no cage (`shell/qml/CompositorJogos.qml`, socket `wayland-lblaunch`, criado só fora dos testes); o jogo aparece na `camadaJogo` do Main, por baixo do palco. Tela "jogo": `Entrada.modoJogo` deixa teclado/mouse/botões irem para o jogo e o shell só escuta o Home (apertar = Home; segurar 500 ms = menu rápido, `MenuRapido.qml`). Na Home, Home ou A no tile retoma; X fecha (diálogo com o foco em Cancelar, a pedido do usuário; vale também para o "Fechar o software em uso?" ao abrir outro). A num jogo fechado abre sempre "Quem vai usar o software?" (`EscolherUsuario.qml`); + abre as Opções do software (`OpcoesJogo.qml`: pacote/versão via dpkg e apt-cache, atualizar, gamescope por jogo, apagar com `pkexec apt-get remove`, dados salvos). Brilho sem luz de fundo = por software (véu no Main, `Brilho.porSoftware`). Captura de tela (`Entrada.Captura`: botão MISC1 do SDL, View + LB ou Print Screen, também no jogo): `Capturas` grava `janela.grabWindow()` em PNG direto na pasta Imagens (XDG), sem o véu do brilho, e o Main mostra um aviso com miniatura; `LBLAUNCH_PASTA_CAPTURAS` troca a pasta nos testes. Apertar e soltar = foto; segurar 500 ms = `Entrada.CapturaSegurada`: salva os últimos 30 s em MP4 na pasta Vídeos (`backends/gravacao.*`). Com um software aberto (e a opção em Dados ligada), o wf-recorder grava a saída do cage (-D -r 30, VAAPI na Intel, senão x264 720p; som da saída pelo backend pipewire) num FIFO para o ffmpeg cortar em pedaços de 2 s em anel ($XDG_RUNTIME_DIR/lblaunch-gravacao, ~40 s); salvar junta com -c copy e faz a miniatura em ~/.cache/lblaunch/miniaturas. Modo que falha nos primeiros 5 s cai para o próximo (VAAPI+som, VAAPI, x264+som, x264). Sem gravação rodando, segurar tira foto. `LBLAUNCH_PASTA_VIDEOS` troca a pasta; `LBLAUNCH_SEM_GRAVACAO=1` desliga. Galeria toca os vídeos (`PlayerVideo.qml`, QtMultimedia, carregado por Loader: sem qml6-module-qtmultimedia só o vídeo deixa de tocar): A tocar/pausar, esquerda/direita ±5 s, L/R troca de item, clique no vídeo pausa, barra de tempo clicável; o visualizador segue o arquivo pelo caminho (`caminhoVendo`), não pelo índice. Sem repouso automático com jogo aberto. Software em segundo plano fica suspenso: com o Lobby na frente (Home, menu rápido, teclado, senha) por mais de 250 ms, `Execucao.suspenso` manda SIGSTOP ao grupo do jogo (ninguém lê o controle por trás, nem quem usa SDL/evdev direto, como o navegador); volta com SIGCONT; fechar manda SIGTERM + SIGCONT; o tempo suspenso não conta no tempo de jogo. Jogo menor que a tela: o ShellSurfaceItem é ampliado (scale) e centrado mantendo a proporção; `Viewporter` (backends/viewporter.h, QWaylandViewporter exposto ao QML) atende o wp_viewporter do SDL. Nada de Repeater dentro do WaylandCompositor (não é Item): use Instantiator.

Fase 7 (parte local; sem portátil ARM64, o teste no aparelho fica para depois): toque (o Qt sintetiza o mouse; toque não mostra cursor; a fileira da Home rola arrastando), perfis de desempenho (`backends/desempenho.*`, power-profiles-daemon/tuned-ppd no D-Bus do sistema, linha "Desempenho" no menu rápido, some sem o serviço; teste com ppd falso em dbus-run-session) e `scripts/build-arm64.sh` (chroot arm64 com mmdebstrap + qemu-user-static, ainda não rodado).

Serviço online (TermChat, P2P pelo Tor, sem servidor; plano: https://claude.ai/artifact/GP1kHgigApRH5WQ9A5Aoxw): código em `third_party/termchat` (C11 + libsodium, compilado por ExternalProject em build/termchat quando há libsodium-dev; testes dele entram no ctest; `tor_smoke` pelo Tor de verdade roda à mão). O núcleo roda no `termchatd` (serviço systemd do usuário, instalado pelo `instalar-local.sh`), socket `$XDG_RUNTIME_DIR/termchat/termchatd.sock`, JSON por linha (`third_party/termchat/docs/DAEMON.md`). No shell, `backends/social.*` (singleton `Social`): estado, amigos, pedidos, mensagens; cofre (~/.termchat/<perfil>, padrão "lobby") abre sozinho com uma chave aleatória (32 bytes, `$XDG_DATA_HOME/lblaunch/online/chave-do-cofre`, 0600, pasta 0700): `Social.conectar()` a partir da primeira chegada na Home e sempre que o termchatd volta trancado. **Nunca pede senha**, a pedido do usuário: cofre que a chave não abre (ex.: criado antes com a senha do Linux) fica intocado no disco e o Lobby cria outro, "lobby-2", "lobby-3"... (nome em `online/perfil`, `Social::perfilEmUso`). `Entrada.cartaoAberto` (cartão do polkit) bloqueia as telas por baixo. Amigos: `PerfilAmigos`, `PerfilConversas`, `perfil/Conversa.qml` (subtela), `PerfilAdicionar` (ID trocado por .txt em Downloads ou digitado). ID do usuário = `Social::idCurto` da chave do cofre (LB- + 12 dígitos); "Emitir novo ID" some com cofre. Decisões do usuário: sem senha, conecta sozinho; adicionar amigo pelo ID completo (tc1:...); sem "aparecer offline"; amigos veem o jogo em andamento (Fase 4, mensagem de perfil); seção nova "Conversas" e conversa aberta pela Lista de amigos. Testes: `tst_social` com dois termchatd `--teste-direto`; `LBLAUNCH_SEM_SOCIAL=1`, `LBLAUNCH_TERMCHAT_SOCKET`.

Internet (`secoes/SecaoInternet.qml`, no estilo das capturas do usuário): "Configurações de internet" (subtela com Redes registradas = `Redes.registradas`, salvas mesmo fora do alcance, + "Conexão por cabo"; Redes encontradas; ícones de sinal e cadeado; visto na rede em uso; Y = Atualizar; senha direto no teclado na tela por um CampoTexto invisível), "Testar conexão" (`backends/testeconexao.*`: DNS+TCP, IP global e tipo de NAT por STUN em stun.l.google.com e stun.cloudflare.com, download/envio no speed.cloudflare.com por até 6 s; `LBLAUNCH_TESTE_CONEXAO_FALSO=1` nos testes) e Estado da conexão em tabela (`LinhaTabela`; MAC, banda/canal via `Redes.detalhesWifi`, máscara, DNS do /run/NetworkManager/no-stub-resolv.conf). Subtela: o conteúdo pode ter `dicas` (rodapé) e `acionar(acao)` (botões extras).

Energia (`DialogoEnergia.qml`): Modo repouso, e embaixo Reiniciar e Desligar (`EstadoSistema.reiniciarComputador/desligarComputador`, logind Reboot/PowerOff assíncrono). Nos testes `LBLAUNCH_SEM_ENERGIA=1` só anota (`ultimaEnergia()`): nunca rodar o shell de teste sem ela tocando em Desligar.

Testes: `LBLAUNCH_SEM_POLKIT=1`; `LBLAUNCH_CAPTURAS=<pasta>` salva imagens dos testes de Configurações; `tests/dados/applications` tem o jogo de teste. Desenvolvimento: `lblaunch --tela=home` pula o bloqueio; `--abrir=<id do .desktop>` abre um jogo ao iniciar; `LBLAUNCH_CAPTURA=<png>` + `LBLAUNCH_CAPTURA_MS`, `LBLAUNCH_TESTE_HOME=<ms>`, `LBLAUNCH_ROTEIRO="3000:HomeSegurado,3500:Baixo"` (ações do enum Entrada::Acao em ms). Cuidado: o controle físico e o PipeWire (`PIPEWIRE_RUNTIME_DIR=/run/user/1000`) são os reais da máquina. Teste sem monitor: `WLR_BACKENDS=headless cage -- build/shell/lblaunch ...`. Rodar no monitor: `scripts/rodar-no-monitor.sh`. Instalar e entrar direto pelo tty1: `scripts/instalar-local.sh`.

## Repositório e build

- Repositório público: https://github.com/Canola3648/lobby (remoto `origin`, branch `master`; autor dos commits: Maou). Sem CI na nuvem. Antes de cada commit: `scripts/build-e-testar.sh`. O push usa as credenciais do usuário (o Claude não tem).
- Máquina de desenvolvimento: desktop Debian 13 sem interface gráfica, Intel Core i5-4590 com Intel HD 4600 (Haswell). É o "PC fraco" do plano: caminho cage/OpenGL ES, sem gamescope.
