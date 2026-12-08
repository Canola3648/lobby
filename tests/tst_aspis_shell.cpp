// Executável dos testes em Qt Quick Test (arquivos em tests/qml/tst_*.qml).
#include <QtQml/QQmlExtensionPlugin>
#include <QtQuickTest/quicktest.h>

Q_IMPORT_QML_PLUGIN(Aspis_ShellPlugin)

QUICK_TEST_MAIN(aspis_shell)
