// Executável dos testes em Qt Quick Test (arquivos em tests/qml/tst_*.qml).
// LBLAUNCH_CAPTURAS=<pasta> faz os testes que chamam capturar() salvarem imagens.
#include <QQmlContext>
#include <QQmlEngine>
#include <QtQml/QQmlExtensionPlugin>
#include <QtQuickTest/quicktest.h>

Q_IMPORT_QML_PLUGIN(Lobby_ShellPlugin)

class Preparacao : public QObject
{
    Q_OBJECT
public slots:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->rootContext()->setContextProperty(QStringLiteral("pastaCapturas"), qEnvironmentVariable("LBLAUNCH_CAPTURAS"));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(lblaunch, Preparacao)

#include "tst_lblaunch.moc"
