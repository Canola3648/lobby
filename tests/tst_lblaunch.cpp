// Executável dos testes em Qt Quick Test (arquivos em tests/qml/tst_*.qml).
// LBLAUNCH_SCREENSHOTS=<pasta> faz os testes que chamam capturar() salvarem imagens.
#include <QQmlContext>
#include <QQmlEngine>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQuickTest/quicktest.h>

Q_IMPORT_QML_PLUGIN(Lobby_ShellPlugin)

class Preparation : public QObject
{
    Q_OBJECT
public slots:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->rootContext()->setContextProperty(QStringLiteral("capturesFolder"), qEnvironmentVariable("LBLAUNCH_SCREENSHOTS"));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(lblaunch, Preparation)

#include "tst_lblaunch.moc"
