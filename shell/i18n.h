// Interface translation. The source strings in the code are in English;
// other languages come from assets/i18n/<language>.json, a flat object that
// maps each English string to its translation. Only Brazilian Portuguese
// exists for now.
//
// The language follows the system locale (LANG / LC_MESSAGES). The
// LBLAUNCH_LANG variable overrides it ("en" forces English, "pt_BR"
// forces Portuguese); the tests run with LBLAUNCH_LANG=en.
#pragma once

#include <QCoreApplication>
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QTranslator>

// Translated UI text for C++ code (QML uses qsTr).
inline QString trUi(const char *text)
{
    return QCoreApplication::translate("Lobby", text);
}

class JsonTranslator : public QTranslator
{
public:
    using QTranslator::QTranslator;

    bool loadJson(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return false;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        for (auto it = o.begin(); it != o.end(); ++it)
            m_texts.insert(it.key(), it.value().toString());
        return !m_texts.isEmpty();
    }

    bool isEmpty() const override { return m_texts.isEmpty(); }

    QString translate(const char *, const char *sourceText, const char * = nullptr, int = -1) const override
    {
        return m_texts.value(QString::fromUtf8(sourceText));
    }

private:
    QHash<QString, QString> m_texts;
};

// Language file for the current locale ("" = English, no translation).
inline QString uiLanguage()
{
    QString lang = qEnvironmentVariable("LBLAUNCH_LANG");
    if (lang.isEmpty())
        lang = QLocale::system().name();
    if (lang.startsWith(QLatin1String("pt")))
        return QStringLiteral("pt_BR");
    return QString();
}

// Locale for numbers, sizes and dates: the system one, or the one forced by
// LBLAUNCH_LANG ("en" = American English).
inline QLocale uiLocale()
{
    const QString lang = qEnvironmentVariable("LBLAUNCH_LANG");
    if (lang.isEmpty())
        return QLocale::system();
    return QLocale(lang == QLatin1String("en") ? QStringLiteral("en_US") : lang);
}

// Installs the translation for the current locale, if there is one.
// The JSON is in the application's resources (:/lblaunch/i18n/).
inline void installUiTranslation(QCoreApplication &app)
{
    const QString lang = uiLanguage();
    if (lang.isEmpty())
        return;
    auto *t = new JsonTranslator(&app);
    if (t->loadJson(QStringLiteral(":/lblaunch/i18n/%1.json").arg(lang)))
        app.installTranslator(t);
    else
        delete t;
}
