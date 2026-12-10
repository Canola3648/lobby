# Interface QML do shell como biblioteca estática + plugin, para o
# executável e os testes usarem o mesmo módulo Lobby.Shell.
qt_add_library(lblaunch_ui STATIC)
# Precisa vir antes do qt_add_qml_module.
set_source_files_properties(components/Theme.qml components/Teclado.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(lblaunch_ui
    URI Lobby.Shell
    VERSION 1.0
    SOURCES
        input/entrada.h input/entrada.cpp
        input/motorfoco.h input/motorfoco.cpp
        input/areafocavel.h input/areafocavel.cpp
        backends/estadosistema.h backends/estadosistema.cpp
        backends/usuario.h backends/usuario.cpp
        backends/tela.h backends/tela.cpp
        backends/contas.h backends/contas.cpp
        backends/configuracoes.h backends/configuracoes.cpp
        backends/armazenamento.h backends/armazenamento.cpp
        backends/internet.h backends/internet.cpp
        backends/testeconexao.h backends/testeconexao.cpp
        backends/audio.h backends/audio.cpp
        backends/brilho.h backends/brilho.cpp
        backends/desempenho.h backends/desempenho.cpp
        backends/viewporter.h
        backends/redes.h backends/redes.cpp
        backends/bluetooth.h backends/bluetooth.cpp
        backends/agentepolkit.h backends/agentepolkit.cpp
        backends/sistema.h backends/sistema.cpp
        backends/usuarios.h backends/usuarios.cpp
        backends/capturas.h backends/capturas.cpp
        backends/gravacao.h backends/gravacao.cpp
        backends/social.h backends/social.cpp
        backends/galeria.h backends/galeria.cpp
        backends/novidades.h backends/novidades.cpp
        backends/tecladoremoto.h backends/tecladoremoto.cpp
        ../launcher/biblioteca.h ../launcher/biblioteca.cpp
        ../launcher/execucao.h ../launcher/execucao.cpp
    QML_FILES
        qml/Main.qml
        qml/TelaTeste.qml
        qml/TelaBloqueio.qml
        qml/TelaHome.qml
        qml/TelaProvisoria.qml
        qml/DialogoEnergia.qml
        qml/TelaRepouso.qml
        qml/TelaPrimeiroBoot.qml
        qml/TelaConfiguracoes.qml
        qml/Subtela.qml
        qml/CompositorJogos.qml
        qml/MenuRapido.qml
        qml/EscolherUsuario.qml
        qml/OpcoesJogo.qml
        qml/TelaGaleria.qml
        qml/PlayerVideo.qml
        qml/secoes/SecaoAssistencia.qml
        qml/secoes/SecaoAvatar.qml
        qml/secoes/SecaoAviao.qml
        qml/secoes/SecaoBloqueio.qml
        qml/secoes/SecaoBluetooth.qml
        qml/secoes/SecaoBrilho.qml
        qml/secoes/SecaoControles.qml
        qml/secoes/SecaoDados.qml
        qml/secoes/SecaoInternet.qml
        qml/secoes/SecaoNfc.qml
        qml/secoes/SecaoNotificacoes.qml
        qml/secoes/SecaoParental.qml
        qml/secoes/SecaoRepouso.qml
        qml/secoes/SecaoSistema.qml
        qml/secoes/SecaoTemas.qml
        qml/secoes/SecaoUsuarios.qml
        qml/TelaUsuario.qml
        qml/TelaControles.qml
        qml/TelaNovidades.qml
        qml/TelaCartuchos.qml
        qml/perfil/EditarApelido.qml
        qml/perfil/PerfilPerfil.qml
        qml/perfil/PerfilAmigos.qml
        qml/perfil/PerfilConversas.qml
        qml/perfil/Conversa.qml
        qml/perfil/PerfilPopulares.qml
        qml/perfil/PerfilConvites.qml
        qml/perfil/PerfilSugestoes.qml
        qml/perfil/PerfilAdicionar.qml
        qml/perfil/PerfilConfiguracoes.qml
        components/Theme.qml
        components/Rodape.qml
        components/Selecionavel.qml
        components/Glifo.qml
        components/BarraStatus.qml
        components/Avatar.qml
        components/Teclado.qml
        components/CampoTexto.qml
        components/TecladoVirtual.qml
        components/BotaoDialogo.qml
        components/Icone.qml
        components/CartaoSenha.qml
        components/LinhaConfiguracao.qml
        components/LinhaDeslizante.qml
        components/LinhaAjuste.qml
        components/LinhaInformacao.qml
        components/LinhaTabela.qml
        components/LinhaSimNao.qml
        components/LinhaPreferencia.qml
        components/TituloGrupo.qml
        components/Mensagem.qml
        components/AvatarAmigo.qml
        components/LinhaAmigo.qml
        components/SemOnline.qml
        components/PainelEscolha.qml
        components/DialogoConfirmacao.qml
)
target_compile_definitions(lblaunch_ui PRIVATE LBLAUNCH_VERSAO="${PROJECT_VERSION}")
target_include_directories(lblaunch_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/input ${CMAKE_CURRENT_SOURCE_DIR}/backends ${CMAKE_CURRENT_SOURCE_DIR}/../launcher)
find_package(PkgConfig REQUIRED)
find_package(PolkitQt6-1 REQUIRED)
find_package(Qt6 6.8 REQUIRED COMPONENTS WaylandCompositor)
pkg_check_modules(LIBDRM REQUIRED IMPORTED_TARGET libdrm)
target_link_libraries(lblaunch_ui PUBLIC Qt6::Quick Qt6::DBus Qt6::WaylandCompositor Qt6::Network PkgConfig::LIBDRM PolkitQt6-1::Agent util crypt)

# Ícones e desenhos próprios do Lobby (assets/), em qrc:/lblaunch/...
file(GLOB lblaunch_svgs CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/*/*.svg" "${PROJECT_SOURCE_DIR}/assets/*/*.json")
qt_add_resources(lblaunch_ui "lblaunch_assets"
    PREFIX "/lblaunch"
    BASE "${PROJECT_SOURCE_DIR}/assets"
    FILES ${lblaunch_svgs}
)

find_package(SDL2 REQUIRED CONFIG)

qt_add_executable(lblaunch main.cpp input/controlessdl.h input/controlessdl.cpp)
target_link_libraries(lblaunch PRIVATE Qt6::Core Qt6::Gui Qt6::Quick lblaunch_ui lblaunch_uiplugin SDL2::SDL2)

install(TARGETS lblaunch RUNTIME DESTINATION bin)
