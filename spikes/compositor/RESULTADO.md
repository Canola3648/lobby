# Spike: o shell como compositor (QtWaylandCompositor)

Data: 2026-12-08. Máquina: i5-4590 + Intel HD 4600, Debian 13, Qt 6.8.2, Mesa 25.0.7.

## Pergunta
O cage é um compositor kiosk: mostra um app por vez em tela cheia e não deixa
o shell desenhar a Home por cima de um jogo. Dá para o próprio lblaunch ser
o compositor no caminho "PC fraco"?

## Como foi testado
1. `lblaunch-spike-compositor` rodando direto no KMS/DRM do tty (`QT_QPA_PLATFORM=eglfs`),
   socket `wayland-lblaunch`, com xdg-shell.
2. `lblaunch` aberto como cliente Wayland (`QT_QPA_PLATFORM=wayland`), no papel do "jogo".
3. Com `LBLAUNCH_SPIKE_CAPTURA=<pasta>`, o spike salva capturas alternando a camada Home.

## Resultado
- eglfs_kms sobe na HD 4600 com OpenGL ES 3.2 (Mesa crocus), 1920×1080 na HDMI, vsync 60 Hz.
- O cliente recebe `fullscreen` e ocupa a tela inteira; a camada Home (translúcida) aparece
  por cima dele e some de novo, com o cliente vivo por trás. **Viável.**
- Atalhos globais (Super/F12) ficam com o compositor antes de chegar ao cliente.

## Pendências achadas
- Entrada: no tty, o libinput do eglfs não abre `/dev/input/*` (usuário fora do grupo `input`).
  Na sessão real isso vem do logind (TakeDevice) — precisa de integração via libseat/logind,
  ou rodar o compositor dentro do cage como saída única (cage cuida da entrada e do DRM).
- Falta medir: XWayland para jogos X11, latência extra de composição e uso de RAM do compositor.

## Recomendação
No caminho sem Vulkan, trocar "cage + shell" por "shell = compositor QtWaylandCompositor".
Alternativa mais simples para a fase 3: cage rodando só o shell-compositor (cage fica com
DRM/entrada; o shell, aninhado, compõe jogos e Home). No caminho gamescope, a Home usa a
camada de overlay do próprio gamescope.
