#pragma once

#include <QLocale>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;
class QTranslator;

namespace notamed::app {

// Active UI language (see the table in LanguageManager.cpp): translator, layout direction
// and locale.
// The choice is persisted; the first run follows the system language.
class LanguageManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged FINAL)
    Q_PROPERTY(bool rightToLeft READ isRightToLeft NOTIFY languageChanged FINAL)
    Q_PROPERTY(QLocale locale READ locale NOTIFY languageChanged FINAL)
    // [{ code, name }]: the supported languages, each named in itself.
    Q_PROPERTY(QVariantList languages READ languages CONSTANT FINAL)

public:
    // Not default-constructible on purpose: QML must create it through create(), which
    // passes the engine needed to retranslate the loaded UI.
    explicit LanguageManager(QQmlEngine* engine, QObject* parent = nullptr);

    static LanguageManager* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);

    [[nodiscard]] QString language() const { return m_language; }
    [[nodiscard]] bool isRightToLeft() const;
    [[nodiscard]] QLocale locale() const;
    [[nodiscard]] static QVariantList languages();

    // Unsupported codes are ignored.
    void setLanguage(const QString& code);

    [[nodiscard]] static QStringList supportedLanguages();
    // Locale used to format numbers and dates for a language.
    [[nodiscard]] static QLocale localeFor(const QString& code);

signals:
    void languageChanged();

private:
    void apply(const QString& code);

    QQmlEngine* m_engine = nullptr;
    QTranslator* m_translator = nullptr;
    QString m_language;
};

} // namespace notamed::app
