# Lobby — plano de desenvolvimento

Versão online (com diagrama de arquitetura): https://claude.ai/artifact/5gaCQU228izv4tFSEPieWQ

## Arquitetura

- **lblaunch-session:** sobe o cage e inicia o shell dentro dele, em qualquer PC. O gamescope não existe no Debian 13; quando instalado e com Vulkan completo, é usado só por jogo, pelo launcher. Entrada: sessão "Lobby" na tela de login da distro ou login automático no tty1 (`lblaunch-autologin ativar USUARIO`).
- **lblaunch (Qt 6 + QML):** telas QML; entrada (motor de foco, SDL2, teclado, mouse, glifos por controle); backends (ponte D-Bus com os serviços); launcher (lista e abre jogos e apps dentro da mesma camada gráfica).
- **Serviços do sistema:** NetworkManager, PipeWire, BlueZ, UPower e logind, polkit.
- **Jogos e apps:** Steam (só x64), Flatpak, emuladores, jogos nativos.
- **Base:** Debian amd64 e arm64, kernel e drivers da distro.

## Fases

Cada fase só começa quando o critério de pronto da anterior é atendido. A interface roda primeiro numa janela do desktop e só na fase 3 vira a sessão do sistema.

| Fase | Entregas | Critério de pronto |
|---|---|---|
| 0. Fundação | Repositório, CMake, app Qt 6/QML vazio em 1280×720, script local de build e testes | `lblaunch` abre no Debian e `scripts/build-e-testar.sh` passa (ARM64 verificado depois) |
| 1. Navegação e entrada | Motor de foco, controles via SDL2, teclado, mouse, troca automática de confirmar/voltar por família de controle, rodapé com desenho e glifos por dispositivo (controle tem prioridade) | Navegar uma tela de teste com controle Xbox, PlayStation, Nintendo e com teclado e mouse, com o rodapé trocando sozinho |
| 2. Bloqueio e Home | Tela de bloqueio, Home com 12 tiles e rolagem estilo Netflix, 9 atalhos, barra de status com hora, Wi-Fi e bateria reais | As duas telas iguais ao mockup, com os três tipos de entrada |
| 3. Sessão do sistema | Sessão "Lobby" na tela de login da distro, detecção de GPU (gamescope/cage), primeiro boot (boas-vindas, administrador, perfil), pacote .deb | Instalar o pacote numa Debian já configurada e entrar direto no Lobby, num PC forte e num fraco |
| 4. Configurações | As 16 seções ligadas aos serviços reais | Cada opção altera o sistema de verdade e sobrevive a um reinício |
| 5. Jogos e apps | Biblioteca nos tiles, abrir/fechar jogos, botão Home sobre o jogo, menu rápido | Abrir um jogo pela Home, voltar com Home e retomar o jogo |
| 6. Telas restantes | Navegador, Página do usuário, Galeria com capturas reais, Controles, Cartuchos digitais (local), Energia, Novidades | Todas as telas do mockup existem no Lobby real |
| 7. ARM64 e handhelds | Pacote ARM64 testado num handheld com Debian ARM64 (Retroid Pocket 6 ou AYN Odin 2), toque, perfis de desempenho | O Lobby abre no handheld e navega com os controles embutidos |
| 8. Beta | Repositório apt, atualizações, recuperação de falhas, testes em vários PCs | Instalar, atualizar e usar no dia a dia sem terminal |

## Usuários e permissões

- O primeiro usuário é o administrador. Atualizações e pacotes do sistema pedem a senha dele num cartão estilo iOS (agente polkit do próprio shell); senha errada faz o cartão balançar.
- Se o usuário da distro não estiver no grupo sudo (Debian com senha de root definida), o primeiro boot oferece torná-lo administrador pedindo a senha do root uma vez.

## Metas de desempenho

| Medida | Meta |
|---|---|
| RAM do shell parado | Abaixo de 150 a 200 MB |
| RAM do sistema ocioso | Abaixo de 400 MB |
| Animações | 60 fps no PC fraco |
| Boot até a tela de bloqueio | Abaixo de 15 s num SSD |
| Sair do modo repouso | Abaixo de 2 s |
| GPU mínima | Intel HD 4000 ou equivalente (cage) |

Máquinas de teste: PC fraco (x64, cage), PC médio com GPU dedicada (x64, gamescope), portátil AMD tipo Steam Deck (x64), Retroid Pocket 6 ou AYN Odin 2 (ARM64, fase 7).

## Riscos

| Risco | Como reduzir |
|---|---|
| Kernels e drivers ARM variam por aparelho | Começar por aparelhos que o ROCKNIX já suporta |
| gamescope não roda sem Vulkan | Detectar no boot e cair para o cage |
| Controles genéricos se identificam errado | Opção escondida para forçar o layout |
| Jogos que não rodam dentro do gamescope | Lista de exceções que abre o jogo fora dele |
| Semelhança visual com o Switch | Ícones, sons, fontes, glifos e cores próprios; nenhum asset da Nintendo |
| Escopo grande | Cada fase entrega algo usável |

## Em aberto

- [ ] O que alimenta o "Em destaque" e as Novidades (proposta: feed RSS/Atom por canal, com o canal oficial "Novidades do Lobby").
- [ ] O que serão a Loja, o Serviço online e os Cartuchos digitais no Linux.
- [ ] Se a Loja, o Serviço online e o código de atendimento continuam na Home, nas Notificações e em Novidades.
- [ ] Telas que faltam no mockup: Navegador, Loja, Jogo compartilhado, usuários bloqueados, menu rápido, cartão de senha estilo iOS, seleção de usuário.

## Pendências anotadas (para depois)

- [x] (feito: o compositor amplia a superfície menor que a tela, centrada e sem distorcer, e tem wp_viewporter para os jogos SDL que trocam de resolução; falta conferir no monitor) Resolução do jogo igual à do monitor, talvez como opção do software (Opções do tile). Quando o jogo roda numa resolução menor que a do monitor (ex.: SuperTux abaixo de 1920×1080), a janela dele fica menor que a tela e aparecem as bordas, como um quadrado; some ao pôr o jogo em Full HD e não sai na captura. Caminho provável: o compositor escalar a superfície do jogo para preencher a tela, mantendo a proporção (ou usar o gamescope por jogo).
- [ ] Captura de vídeo: segurar o botão de captura grava os últimos 30 s.
- [ ] Outros usuários no "Quem vai usar o software?" (hoje só o usuário da sessão).
