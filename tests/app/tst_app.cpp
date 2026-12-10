#include "LanguageManager.h"
#include "TestEnvironment.h"
#include "core/licensing/License.h"

#include <QDir>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTest>
#include <QtQml/qqmlextensionplugin.h>

#include <memory>

Q_IMPORT_QML_PLUGIN(Cabinet_ThemePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_StylePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_AppPlugin)

// Loads the real application UI and walks through it in French. Any QML warning
// fails the test. With CABINET_SCREENSHOT_DIR set, each screen is saved there as a PNG.
class TestApp : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<TestEnvironment> m_env;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    QList<QQmlError> m_warnings;

    QQuickWindow* window() const
    {
        return qobject_cast<QQuickWindow*>(m_engine->rootObjects().value(0));
    }

    // Visible item whose QML type is `typeName`, searched through the visual item tree
    // (pages created by StackView are not QObject children of the window).
    QObject* findPage(const char* typeName) const
    {
        QList<QQuickItem*> pending{window()->contentItem()};
        while (!pending.isEmpty()) {
            QQuickItem* item = pending.takeFirst();
            if (item->isVisible() &&
                QString::fromLatin1(item->metaObject()->className()).startsWith(typeName)) {
                return item;
            }
            pending << item->childItems();
        }
        return nullptr;
    }

    void start()
    {
        m_engine = std::make_unique<QQmlApplicationEngine>();
        connect(m_engine.get(), &QQmlEngine::warnings, this,
                [this](const QList<QQmlError>& warnings) { m_warnings << warnings; });
        m_engine->loadFromModule("Cabinet.App", "Main");
        QVERIFY(window());
        window()->resize(1180, 760);
        QVERIFY(QTest::qWaitForWindowExposed(window()));
    }

    void setLanguage(const QString& code)
    {
        auto* language =
            m_engine->singletonInstance<cabinet::app::LanguageManager*>("Cabinet.App", "LanguageManager");
        QVERIFY(language);
        language->setLanguage(code);
        QTest::qWait(100);
    }

    void setDark(bool dark)
    {
        auto* theme = m_engine->singletonInstance<QObject*>("Cabinet.Theme", "Theme");
        QVERIFY(theme);
        theme->setProperty("dark", dark);
        QTest::qWait(500); // let color transitions finish before screenshots
    }

    void screenshot(const QString& name)
    {
        const QString dir = qEnvironmentVariable("CABINET_SCREENSHOT_DIR");
        if (dir.isEmpty()) {
            return;
        }
        QDir().mkpath(dir);
        QVERIFY(window()->grabWindow().save(QDir(dir).filePath(name + QStringLiteral(".png"))));
    }

    static void languages()
    {
        QTest::addColumn<QString>("language");
        QTest::newRow("fr") << QStringLiteral("fr");
    }

private slots:
    void initTestCase() { QQuickStyle::setStyle(QStringLiteral("Cabinet.Style")); }

    void init()
    {
        m_env = std::make_unique<TestEnvironment>();
        m_warnings.clear();
    }

    void cleanup()
    {
        for (const QQmlError& warning : std::as_const(m_warnings)) {
            qWarning().noquote() << warning.toString();
        }
        const bool clean = m_warnings.isEmpty();
        m_engine.reset();
        m_env.reset();
        QVERIFY2(clean, "QML warnings were emitted");
    }

    void firstRun_data() { languages(); }

    void firstRun()
    {
        QFETCH(QString, language);
        QVERIFY(!m_env->services->onboarded());
        start();
        setLanguage(language);
        QVERIFY(findPage("WelcomePage"));
        QTest::qWait(2200); // the intro animation
        screenshot(language + QStringLiteral("-1-welcome"));

        QObject* welcome = findPage("WelcomePage");
        QVERIFY(QMetaObject::invokeMethod(welcome, "started"));
        QTest::qWait(500);
        QObject* onboarding = findPage("OnboardingPage");
        QVERIFY(onboarding);
        screenshot(language + QStringLiteral("-2-onboarding"));

        QVERIFY(QMetaObject::invokeMethod(onboarding, "next"));
        QTest::qWait(500);
        QVERIFY(m_env->services->onboarded());
        QVERIFY(findPage("AppShell"));
        QVERIFY(findPage("DashboardPage"));
        screenshot(language + QStringLiteral("-3-dashboard"));
    }

    void shell_data() { languages(); }

    void shell()
    {
        QFETCH(QString, language);
        m_env->services->completeOnboarding();
        start();
        setLanguage(language);
        QObject* shell = findPage("AppShell");
        QVERIFY(shell);
        QVERIFY(!findPage("WelcomePage"));

        QVERIFY(QMetaObject::invokeMethod(shell, "navigate",
                                          Q_ARG(QVariant, QStringLiteral("settings"))));
        QTest::qWait(300);
        QVERIFY(findPage("SettingsPage"));
        screenshot(language + QStringLiteral("-4-settings"));

        setDark(true);
        screenshot(language + QStringLiteral("-5-settings-dark"));
        setDark(false);

        // Narrow windows keep working.
        window()->resize(900, 640);
        QTest::qWait(200);
        shell->setProperty("section", QStringLiteral("dashboard"));
        QTest::qWait(300);
        screenshot(language + QStringLiteral("-6-dashboard-narrow"));
    }

    void licensing_data() { languages(); }

    void licensing()
    {
        QFETCH(QString, language);
        const auto keys = cabinet::core::licenseKeyPair(QByteArray(32, '\x03'));
        m_env.reset(); // its destructor unregisters the services: before the new ones
        m_env = std::make_unique<TestEnvironment>(keys.publicKey);
        m_env->services->completeOnboarding();
        start();
        setLanguage(language);
        auto* license = m_env->services->license();
        QVERIFY(license->readOnly());
        QTest::qWait(300);
        screenshot(language + QStringLiteral("-7-read-only"));

        QObject* shell = findPage("AppShell");
        QVERIFY(QMetaObject::invokeMethod(shell, "navigate",
                                          Q_ARG(QVariant, QStringLiteral("settings"))));
        QTest::qWait(300);
        auto* flickable = qobject_cast<QQuickItem*>(findPage("QQuickFlickable"));
        if (flickable) {
            flickable->setProperty("contentY", 400);
        }
        QTest::qWait(200);
        screenshot(language + QStringLiteral("-8-licence-missing"));

        cabinet::core::License l;
        l.product = QCoreApplication::applicationName();
        l.licensee = QStringLiteral("Cabinet Dr Benali");
        l.edition = QStringLiteral("pro");
        l.expires = QDate(2027, 12, 31);
        QVERIFY(license->activate(
            cabinet::core::signLicense(cabinet::core::licensePayload(l), keys.secretKey)));
        QVERIFY(!license->readOnly());
        QTest::qWait(300);
        screenshot(language + QStringLiteral("-9-licence-active"));
    }

    void frenchOnly()
    {
        m_env->services->completeOnboarding();
        start();
        auto* language =
            m_engine->singletonInstance<cabinet::app::LanguageManager*>("Cabinet.App", "LanguageManager");
        QCOMPARE(language->language(), QStringLiteral("fr"));
        QCOMPARE(cabinet::app::LanguageManager::supportedLanguages(), QStringList{QStringLiteral("fr")});
        QCOMPARE(QGuiApplication::layoutDirection(), Qt::LeftToRight);
        QCOMPARE(QLocale().language(), QLocale::French);
    }
};

QTEST_MAIN(TestApp)
#include "tst_app.moc"
