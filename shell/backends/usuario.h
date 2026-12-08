// Usuario: quem está usando o Aspis (apelido, se é administrador, ícone).
#pragma once

#include <QColor>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Usuario : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString apelido READ apelido CONSTANT)
    Q_PROPERTY(bool administrador READ administrador CONSTANT)
    // Ícone: cor de fundo e desenho (letra, escudo, estrela, raio, coracao, controle).
    // Escolhidos no primeiro boot (fase 3); por enquanto, o padrão do mockup.
    Q_PROPERTY(QColor corIcone READ corIcone CONSTANT)
    Q_PROPERTY(QString desenhoIcone READ desenhoIcone CONSTANT)

public:
    explicit Usuario(QObject *parent);
    static Usuario *instancia();
    static Usuario *create(QQmlEngine *, QJSEngine *);

    QString apelido() const { return m_apelido; }
    bool administrador() const { return m_administrador; }
    QColor corIcone() const { return QColor(0xE0, 0x68, 0x3A); }
    QString desenhoIcone() const { return QStringLiteral("letra"); }

private:
    QString m_apelido;
    bool m_administrador = false;
};
