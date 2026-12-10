#include "LanguageManager.h"

#include <QGuiApplication>
#include <QQmlEngine>
#include <QSettings>
#include <QTranslator>

#include <array>

namespace cabinet::app {

namespace {

const QString kSettingsKey = QStringLiteral("ui/language");

struct Language
{
    const char* code;
    const char16_t* name; // in the language itself
    QLocale::Language language;
    QLocale::Territory territory; // set these to your market
    bool rightToLeft;
};

// One line per language; the first is the default and the fallback. The interface is
// written in English (the source language) and shown in French only.
// ar_DZ writes Western digits (1, 2, 3), as is usual in the Maghreb; ar_SA would write
// Arabic-Indic ones.
constexpr std::array kLanguages{
    Language{"fr", u"Français", QLocale::French, QLocale::France, false},
};

const Language* find(const QString& code)
{
    for (const Language& language : kLanguages) {
        if (code == QLatin1String(language.code)) {
            return &language;
        }
    }
    return nullptr;
}

QString systemLanguage()
{
    for (const Language& language : kLanguages) {
        if (QLocale::system().language() == language.language) {
            return QString::fromLatin1(language.code);
        }
    }
    return QString::fromLatin1(kLanguages.front().code);
}

} // namespace

LanguageManager::LanguageManager(QQmlEngine* engine, QObject* parent)
    : QObject(parent)
    , m_engine(engine)
    , m_translator(new QTranslator(this))
{
    const QString saved = QSettings().value(kSettingsKey, systemLanguage()).toString();
    apply(find(saved) != nullptr ? saved : QString::fromLatin1(kLanguages.front().code));
}

LanguageManager* LanguageManager::create(QQmlEngine* qmlEngine, QJSEngine* /*jsEngine*/)
{
    return new LanguageManager(qmlEngine);
}

bool LanguageManager::isRightToLeft() const
{
    const Language* language = find(m_language);
    return language != nullptr && language->rightToLeft;
}

QLocale LanguageManager::locale() const
{
    return localeFor(m_language);
}

QLocale LanguageManager::localeFor(const QString& code)
{
    const Language* language = find(code);
    return language != nullptr ? QLocale(language->language, language->territory) : QLocale();
}

void LanguageManager::setLanguage(const QString& code)
{
    if (find(code) == nullptr || code == m_language) {
        return;
    }
    apply(code);
    QSettings().setValue(kSettingsKey, code);
    emit languageChanged();
}

QVariantList LanguageManager::languages()
{
    QVariantList list;
    for (const Language& language : kLanguages) {
        list << QVariantMap{{QStringLiteral("code"), QString::fromLatin1(language.code)},
                            {QStringLiteral("name"), QString::fromUtf16(language.name)}};
    }
    return list;
}

QStringList LanguageManager::supportedLanguages()
{
    QStringList codes;
    for (const Language& language : kLanguages) {
        codes << QString::fromLatin1(language.code);
    }
    return codes;
}

void LanguageManager::apply(const QString& code)
{
    QCoreApplication::removeTranslator(m_translator);
    if (m_translator->load(QStringLiteral(":/i18n/app_%1").arg(code))) {
        QCoreApplication::installTranslator(m_translator);
    }

    m_language = code;
    QLocale::setDefault(locale());
    QGuiApplication::setLayoutDirection(isRightToLeft() ? Qt::RightToLeft : Qt::LeftToRight);

    if (m_engine) {
        m_engine->retranslate();
    }
}

} // namespace cabinet::app
