# Lobby

*[English](README.md) · Português*

Ambiente gráfico para Linux no estilo console: liga o PC e cai numa tela
inicial com os seus jogos e apps, feita para ser usada com controle (teclado
e mouse também funcionam). Roda em PC comum e em portáteis, x64 e ARM64,
sobre uma Debian já instalada.

![Tela inicial do Lobby](docs/screenshots/home-pt-BR.png)

## O que ele faz

- **Tela inicial** com os jogos e apps instalados (lidos dos `.desktop` do
  sistema), ordenados pelo último uso, e atalhos redondos embaixo.
- **Um software por vez**, como num console: o jogo roda dentro do Lobby (o
  shell é um compositor Wayland), fica suspenso quando você volta para a tela
  inicial e retoma de onde parou. Jogos X11 ganham um Xwayland sob demanda.
- **Controle primeiro**: confirmar e voltar seguem o padrão de cada controle
  (Xbox, PlayStation, genéricos), glifos certos no rodapé, teclado virtual
  próprio, vibração e ordem dos jogadores.
- **Configurações do sistema** completas: Wi-Fi e cabo (NetworkManager), teste
  de conexão com NAT e velocidade, Bluetooth, som (PipeWire), brilho, data e
  hora, usuários, armazenamento, perfis de desempenho, modo avião.
- **Capturas e vídeos**: um botão tira foto da tela; segurar salva os últimos
  30 segundos em vídeo. A Galeria mostra e toca tudo.
- **Navegador** usável com controle (QtWebEngine), com bloqueio de anúncios e
  favoritos.
- **Serviço online sem servidor**: amigos e conversas ponto a ponto pela rede
  Tor (TermChat), cifrados de ponta a ponta. Conecta sozinho ao ligar.
- **Idiomas**: inglês e português do Brasil, escolhido pelo idioma do sistema
  (ou `LBLAUNCH_LANG=pt_BR`).
- **Novidades** (feeds RSS/Atom), página do usuário com tempo de jogo, menu
  rápido, modo repouso, reiniciar e desligar.

## Princípios

- **Leve**: shell parado abaixo de ~200 MB de RAM e 60 fps numa Intel HD 4000.
- **x64 e ARM64**: o que só existe numa arquitetura some sem erro na outra.
- **Sem ISO própria**: instala sobre uma Debian e aparece como a sessão
  "Lobby" na tela de login (ou entra direto pelo tty1).
- **Pastas padrão do usuário**: capturas em Imagens, vídeos em Vídeos,
  downloads em Downloads.
- **Interface em português do Brasil.**

## Distribuições suportadas

Por enquanto o Lobby é desenvolvido e testado só no Debian (13 "trixie", amd64
e arm64), e os pacotes são feitos para ele. No futuro é possível levar o Lobby
para outras distribuições, já que a base (Qt 6, cage, SDL2, systemd/logind,
NetworkManager, PipeWire, BlueZ) é comum no Linux.

## Tecnologia

Qt 6 + QML com lógica em C++20, CMake, cage como compositor de base, SDL2 para
os controles e os serviços padrão do Linux pelo D-Bus (NetworkManager, BlueZ,
PipeWire, UPower, logind, polkit, AccountsService).

## Compilar e instalar (Debian 13)

Clone junto com o submódulo do TermChat:

```sh
git clone --recursive https://github.com/Canola3648/lobby.git
# já clonou: git submodule update --init
```

Dependências de compilação:

```sh
sudo apt install cmake ninja-build pkgconf qt6-base-dev qt6-declarative-dev \
  qt6-wayland-dev libsdl2-dev libdrm-dev libpolkit-qt6-1-dev libcrypt-dev \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-qttest \
  qml6-module-qtquick-shapes qml6-module-qtquick-effects \
  qml6-module-qtwayland-compositor qml6-module-qtmultimedia qt6-svg-plugins \
  cage
# opcionais: navegador e serviço online
sudo apt install qt6-webengine-dev libsodium-dev tor
```

Compilar e rodar os testes:

```sh
scripts/build-and-test.sh
```

Instalar em `/usr/local` e entrar direto no Lobby pelo tty1:

```sh
scripts/install-local.sh                     # ou --no-autologin
sudo systemctl restart getty@tty1
```

Para testar sem monitor: `WLR_BACKENDS=headless cage -- build/shell/lblaunch --screen=home`.

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `shell/` | o `lblaunch`: telas em QML, entrada (controles, foco) e backends D-Bus |
| `launcher/` | biblioteca de jogos e apps, execução e suspensão |
| `browser/` | o navegador `lblaunch-browser` |
| `session/` | sessão do cage e login automático pelo tty1 |
| `third_party/termchat/` | [TermChat](https://github.com/Canola3648/TermChat) (submódulo git), o núcleo do serviço online (`termchatd`) |
| `assets/` | ícones e desenhos próprios |
| `tests/` | testes (Qt Test e Qt Quick Test) |
| `docs/` | especificação da interface e plano de desenvolvimento |

## Licença

Lobby é software livre, distribuído sob a **GNU General Public License,
versão 3** ou posterior. Veja [LICENSE](LICENSE). O TermChat
(`third_party/termchat`), do mesmo autor, segue a mesma licença; o SQLite
incluído nele é de domínio público.

O Lobby é um projeto independente. O layout e o comportamento são inspirados
em consoles de videogame, mas ícones, sons, fontes, glifos e nomes são
próprios. Não tem relação com a Nintendo nem com outros fabricantes, e não usa
nenhuma marca, logo ou personagem deles.
