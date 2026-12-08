# Lobby — especificação da interface

Referência: mockup em `mockup/` (abrir `Main.dc.html` no canvas) e online em https://claude.ai/artifact/LA7Bc2t5TSjdMHYvfk3GTX. Resolução de referência: 1280×720.

## Visual

- Tema escuro: fundo #2B2B2F, painéis #232327 / #3A3A40, texto #EDEDF0, texto secundário #A5A5AD, linhas #47474E.
- Cor de destaque (cursor de seleção): verde-menta #58D8A4, ajustável.
- Item selecionado: borda de 3–4 px na cor de destaque. É a principal pista de navegação.
- Fonte de referência: Inter.
- Layout padrão das telas: cabeçalho (ícone + título, linha abaixo), menu lateral à esquerda + conteúdo à direita, rodapé com o desenho do dispositivo à esquerda e as dicas de botão à direita.
- Linhas de configuração: rótulo à esquerda, valor na cor de destaque à direita, explicação em cinza abaixo.
- Painel de escolha: sobe de baixo para cima sobre a tela escurecida; opção atual com círculo e ✓.
- Diálogo de confirmação: cartão centralizado com duas opções lado a lado (ex.: Cancelar / Apagar).
- Ícone do administrador: anel dourado (#F2C14E) por dentro da borda, em todas as telas. Diferente da cor de destaque para não parecer "selecionado".

## Nomes (Switch → Lobby)

| Switch | Lobby |
|---|---|
| Notícias | Novidades |
| Nintendo eShop | Loja |
| Álbum | Galeria |
| Cartões de jogo virtuais | Cartuchos digitais |
| GameShare | Jogo compartilhado |
| Mii | Avatar |
| amiibo | Figuras NFC |
| Código de amigo SW-… | ID do usuário AS-… |
| Configuração do console | Configurações do sistema |
| Modo de descanso | Modo repouso |
| Controle dos pais | Controle parental |
| Nintendo Switch Online (1º atalho) | Navegador (QtWebEngine) |

## Fluxo de telas

### Primeiro boot (só na primeira vez)
1. Boas-vindas: "Olá, <apelido>." e o que foi detectado no sistema (idioma, fuso, rede, usuário).
2. Administrador: se o usuário não está no grupo sudo, oferece "Tornar <apelido> administrador?" pedindo a senha do root uma vez (Agora não / Tornar administrador). O passo some se ele já for admin.
3. Seu perfil: escolher ícone; apelido já preenchido com o do Linux; senha com "Trocar senha" opcional (senha atual, nova, confirmar).
4. "Tudo pronto, <apelido>!" → Começar leva direto para a Home (sem passar pela tela de bloqueio).

### Tela de bloqueio
- Coluna "Em destaque" à esquerda (3 cards com indicador), botão Home no centro, "A Continuar" embaixo, hora/Wi-Fi/bateria no topo direito, "Y Em destaque" embaixo à esquerda.
- Ao continuar: "Aperte o mesmo botão três vezes." com 3 bolinhas; B volta.

### Home
- Topo: ícone do usuário (abre a Página do usuário); hora, Wi-Fi, bateria.
- Nome do jogo selecionado acima da fileira.
- Fileira fixa de 12 tiles (com jogo ou vazios), 4 inteiros visíveis + ~30% do 5º, rolagem estilo Netflix; última posição para com margem de 60 px. Sem setas no sistema final: controle/teclado rolam pela seleção; mouse rola com a roda ou clicando no tile cortado.
- 9 atalhos redondos: Navegador, Novidades, Loja, Galeria, Cartuchos digitais, Controles, Jogo compartilhado, Configurações do sistema, Energia. Nome do atalho selecionado aparece embaixo.
- Rodapé: + Opções, A Iniciar.

### Novidades
- Cabeçalho com selo "Novo" (canal com novidade) e botão "Procurar canais".
- "Em destaque" e "Mais recentes": cards com imagem, faixa "Já disponível" quando for lançamento, ícone do canal e título em até 3 linhas.
- Procurar canais: lista com ícone, nome, etiqueta "Novo", publicador e "Seguindo"; à direita busca por palavra-chave e filtro Todos os canais / Canais seguidos.
- Tela da notícia: imagem, título, data, texto.
- Rodapé: Y Lista de canais, X Lista de favoritos, B Voltar, A OK.

### Galeria
- Lê Imagens e Vídeos (XDG). Grade 4 por linha (16:9), vídeos com duração.
- Visualizador em tela cheia: nome do jogo e data no topo, anterior/próxima, posição (3/16), A Editar e publicar, Y Detalhes, B Voltar.
- Rodapé: Y Filtrar, X Seleção múltipla, B Voltar, A Abrir.

### Página do usuário
- Menu: Perfil | Lista de amigos, Populares, Convites para jogar online, Sugestões de amizade, Adicionar amigo | Configurações de usuário (divisórias depois de Perfil e antes de Configurações de usuário).
- Perfil: ícone grande com lápis (abre Editar ícone); apelido com lápis (abre o teclado); "Offline" com "?"; ID do usuário; Histórico de jogo (com "?").
- Configurações de usuário: Configurações de perfil (Apelido → teclado; Editar ícone → editor; Configurações do histórico de jogo), Configurações de amigos, Gerenciar lista de usuários bloqueados, Galeria (Publicações em redes sociais), Ajuda ao usuário. **Sem Conta, Serviço online e Loja.**
- Editar ícone: Personagem (inicial, escudo, estrela, raio, coração, controle) e Fundo (8 cores), prévia grande, OK / B Cancelar.
- Histórico de jogo: "Quem pode ver o seu histórico de jogo?" (Todos os usuários, Amigos, Melhores amigos, Nenhum) e "Apagar histórico de jogo" com confirmação.
- Configurações de amigos: "Seu ID do usuário" no topo; Quem pode ver se você está online? (Todos os amigos, Melhores amigos, Nenhum); Receber solicitações de amizade (Sim/Não); Configurações das notificações de amigos; Emitir novo ID do usuário (diálogo: "não será possível receber outro ID por 30 dias").
- Notificações de amigos: Solicitações de amizade, Usuários online, Notificar quando amigos estiverem online, Notificações de convites, Notificações de conversa por voz.

### Configurações do sistema
16 seções com divisórias: Assistência e segurança | Modo avião, Brilho da tela, Áudio Bluetooth, Bloqueio da tela | Controle parental, Internet, Gerenciar dados, Usuários, Avatar, Figuras NFC | Temas, Notificações, Modo repouso | Controles e sensores, Sistema. Gerenciar dados mostra no topo duas barras (disco do sistema e cartão/disco externo) com espaço disponível.

### Teclado virtual
- Abre só quando o último dispositivo é um controle e não há teclado físico em uso.
- Parte de cima translúcida (desfoque) sobre a tela que o abriu: pedido ("Insira um apelido."), texto grande sobre um sublinhado, contador (ex.: 4/10).
- Fileiras: `1–0 =`, `q–p °`, `a–l ç ª`, `z–m , . - +`; embaixo: idioma, Shift, abas ABC / #+= / ÀÁÂ / ÑŃŅ, Espaço (Y). Coluna direita: Apagar (B), Enter (desativado em campo de uma linha), OK (+).
- Rodapé: L ←, R →, analógico = Maiúscula, X Cancelar, A Selecionar.

### Outras
- Cartuchos digitais, Controles e Energia/Modo repouso seguem os prints do Switch.
- Cartão de senha estilo iOS para pedidos do polkit (ainda não desenhado no mockup).

## Rodapé: glifos por posição

| Papel (nome Switch) | Portátil / Xbox | PlayStation | Nintendo | Teclado e mouse |
|---|---|---|---|---|
| Confirmar (A) | A | ✕ | A | Enter |
| Voltar (B) | B | ○ | B | Esc |
| Botão de cima (X) | Y | △ | X | F1 |
| Botão da esquerda (Y) | X | □ | Y | F2 |
| + | ≡ | OPT | + | F3 |

## Componentes reaproveitáveis
- Ícone de usuário (tamanho, fundo, desenho, redondo/quadrado, anel de admin).
- Linha de configuração genérica: sim/não, escolha (painel), link para outra tela, confirmação (diálogo).
- Rodapé com dicas e desenho do dispositivo.
- Teclado virtual.
