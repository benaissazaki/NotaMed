#include "ConsultationFormController.h"
#include "EncryptionController.h"
#include "LanguageManager.h"
#include "PatientFormController.h"
#include "PatientListModel.h"
#include "PracticeController.h"
#include "PrescriptionPrinter.h"
#include "SupportReport.h"
#include "TestEnvironment.h"
#include "Unlocker.h"
#include "data/Backups.h"

#include <QDir>
#include <QFile>
#include <QPainter>
#include <QPrinter>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QTest>
#include <QtQml/qqmlextensionplugin.h>

#include <memory>

Q_IMPORT_QML_PLUGIN(NotaMed_ThemePlugin)
Q_IMPORT_QML_PLUGIN(NotaMed_StylePlugin)
Q_IMPORT_QML_PLUGIN(NotaMed_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(NotaMed_AppPlugin)

// Loads the real application UI and walks through it in French. Any QML warning
// fails the test. With NOTAMED_SCREENSHOT_DIR set, each screen is saved there as a PNG.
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

    // Visible item named `objectName`, searched like findPage().
    [[nodiscard]] QQuickItem* findItem(const QString& objectName) const
    {
        QList<QQuickItem*> pending{window()->contentItem()};
        while (!pending.isEmpty()) {
            QQuickItem* item = pending.takeFirst();
            if (item->isVisible() && item->objectName() == objectName) {
                return item;
            }
            pending << item->childItems();
        }
        return nullptr;
    }

    // Presses twice at once, as a double-click does.
    void doubleClick(const QPoint& at)
    {
        QTest::mouseClick(window(), Qt::LeftButton, {}, at);
        QTest::mouseClick(window(), Qt::LeftButton, {}, at, 50);
        QTest::qWait(450); // past the double-click interval: clicks count again
    }

    // Clicks the visible button reading `text`.
    void clickButton(const QString& text)
    {
        QList<QQuickItem*> pending{window()->contentItem()};
        while (!pending.isEmpty()) {
            QQuickItem* item = pending.takeFirst();
            if (item->isVisible() && item->inherits("QQuickAbstractButton") &&
                item->property("text").toString() == text) {
                QTest::mouseClick(window(), Qt::LeftButton, {},
                                  item->mapToScene(item->boundingRect().center()).toPoint());
                QTest::qWait(300);
                return;
            }
            pending << item->childItems();
        }
        QFAIL(qPrintable(QStringLiteral("No button ") + text));
    }

    // In the backups tab, as if `file` was chosen with « Restaurer une sauvegarde… ».
    void chooseBackupToRestore(const QString& file)
    {
        QObject* dialog = findPage("SettingsBackupsTab")
                              ->findChild<QObject*>(QStringLiteral("restoreFileDialog"));
        QVERIFY(dialog);
        QVERIFY(dialog->setProperty("selectedFile", QUrl::fromLocalFile(file)));
        QVERIFY(QMetaObject::invokeMethod(dialog, "accepted"));
        QTest::qWait(300);
    }

    // Clicks the link of the top banner.
    void clickBannerLink()
    {
        QObject* banner = findPage("Banner");
        QVERIFY(banner);
        QVERIFY(QMetaObject::invokeMethod(banner, "actionClicked"));
        QTest::qWait(300);
    }

    void start()
    {
        m_engine = std::make_unique<QQmlApplicationEngine>();
        connect(m_engine.get(), &QQmlEngine::warnings, this,
                [this](const QList<QQmlError>& warnings) { m_warnings << warnings; });
        m_engine->loadFromModule("NotaMed.App", "Main");
        QVERIFY(window());
        window()->resize(1180, 760);
        QVERIFY(QTest::qWaitForWindowExposed(window()));
    }

    // Opens a section of the sidebar (a key of AppShell.sections).
    void openSection(const QString& key)
    {
        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "navigate", Q_ARG(QVariant, key)));
        QTest::qWait(450); // past the double-click interval: clicks count again
    }

    void setLanguage(const QString& code)
    {
        auto* language = m_engine->singletonInstance<notamed::app::LanguageManager*>(
            "NotaMed.App", "LanguageManager");
        QVERIFY(language);
        language->setLanguage(code);
        QTest::qWait(100);
    }

    // Types `text` (ASCII) into the window, key by key.
    void type(const char* text)
    {
        for (const char* c = text; *c != 0; ++c) {
            QTest::keyClick(window(), *c);
        }
    }

    void setDark(bool dark)
    {
        auto* theme = m_engine->singletonInstance<QObject*>("NotaMed.Theme", "Theme");
        QVERIFY(theme);
        theme->setProperty("dark", dark);
        QTest::qWait(500); // let color transitions finish before screenshots
    }

    void screenshot(const QString& name)
    {
        const QString dir = qEnvironmentVariable("NOTAMED_SCREENSHOT_DIR");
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
    void initTestCase() { QQuickStyle::setStyle(QStringLiteral("NotaMed.Style")); }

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
        QVERIFY(findPage("HomePage"));
        screenshot(language + QStringLiteral("-3-home-empty"));
    }

    // The first step: the backup folder.
    void firstSteps()
    {
        start();
        setLanguage(QStringLiteral("fr"));
        QVERIFY(QMetaObject::invokeMethod(findPage("WelcomePage"), "started"));
        QTest::qWait(500);
        QVERIFY(findPage("OnboardingPage"));

        // Choosing the folder makes a backup there at once.
        const QString folder = m_env->filesDir.filePath(QStringLiteral("stick"));
        QVERIFY(QDir().mkpath(folder));
        QVERIFY(QMetaObject::invokeMethod(findPage("BackupFolderField"), "choose",
                                          Q_ARG(QVariant, QUrl::fromLocalFile(folder))));
        QTest::qWait(300);
        QCOMPARE(QDir(folder).entryList({QStringLiteral("*.notamed")}).size(), 1);
        screenshot(QStringLiteral("fr-2-first-steps-backups"));

        clickButton(QStringLiteral("Terminer"));
        QTest::qWait(500);
        QVERIFY(m_env->services->onboarded());
        QVERIFY(findPage("HomePage"));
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
        QObject* settings = findPage("SettingsPage");
        QVERIFY(settings);
        QCOMPARE(settings->property("tab").toString(), QStringLiteral("prescriptions"));
        screenshot(language + QStringLiteral("-4-settings"));
        // Pre-printed paper: asks for the space of its header and footer.
        auto* practice = settings->findChild<notamed::app::PracticeController*>();
        QVERIFY(practice);
        // The color of the text: one of the choices, or any other.
        auto* color = settings->findChild<QQuickItem*>(QStringLiteral("textColor"));
        QVERIFY(color);
        QVERIFY(!color->property("custom").toBool());
        practice->setTextColor(QStringLiteral("#0a7a7a"));
        QVERIFY(color->property("custom").toBool());
        // Cancelled, the dialog forgets the color tried: it opens again on the one in use.
        auto* otherColor = color->findChild<QObject*>(QStringLiteral("otherColor"));
        QVERIFY(otherColor);
        QTest::qWait(300); // the row makes room for the custom color
        clickButton(QStringLiteral("Autre couleur…"));
        QTRY_VERIFY(otherColor->property("visible").toBool());
        otherColor->setProperty("selectedColor", QColor(0x8a, 0x1c, 0x2b));
        QVERIFY(QMetaObject::invokeMethod(otherColor, "reject"));
        QTRY_VERIFY(!otherColor->property("visible").toBool());
        QCOMPARE(practice->textColor(), QStringLiteral("#0a7a7a"));
        clickButton(QStringLiteral("Autre couleur…"));
        QTRY_VERIFY(otherColor->property("visible").toBool());
        QCOMPARE(otherColor->property("selectedColor").value<QColor>(), QColor(0x0a, 0x7a, 0x7a));
        QVERIFY(QMetaObject::invokeMethod(otherColor, "reject"));
        QTRY_VERIFY(!otherColor->property("visible").toBool());
        practice->setPreprintedPaper(true);
        window()->resize(1180, 1040);
        QTest::qWait(300);
        screenshot(language + QStringLiteral("-4-settings-preprinted"));
        practice->setPreprintedPaper(false);
        QVERIFY(
            QMetaObject::invokeMethod(color, "edited", Q_ARG(QString, QStringLiteral("#1d4e89"))));
        QCOMPARE(practice->textColor(), QStringLiteral("#1d4e89"));
        QVERIFY(!color->property("custom").toBool());
        window()->resize(1180, 760);

        // Ctrl+Tab goes from tab to tab, round; Ctrl+Shift+Tab goes back.
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        QTest::qWait(200);
        QCOMPARE(settings->property("tab").toString(), QStringLiteral("backups"));
        QVERIFY(findPage("SettingsBackupsTab"));
        screenshot(language + QStringLiteral("-4-settings-backups"));
        setDark(true);
        screenshot(language + QStringLiteral("-5-settings-dark"));
        setDark(false);
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        QTest::qWait(200);
        QCOMPARE(settings->property("tab").toString(), QStringLiteral("security"));
        QVERIFY(findPage("SettingsSecurityTab"));
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        QTest::qWait(200);
        QCOMPARE(settings->property("tab").toString(), QStringLiteral("support"));
        QVERIFY(findPage("SettingsSupportTab"));
        auto* report =
            findPage("SettingsSupportTab")
                ->findChild<notamed::app::SupportReport*>(QStringLiteral("supportReport"));
        QVERIFY(report);
        QVERIFY(report->createIn(m_env->filesDir.path())); // not on the real desktop
        QTest::qWait(200);
        screenshot(language + QStringLiteral("-4-settings-support"));
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        QTest::qWait(200);
        QCOMPARE(settings->property("tab").toString(), QStringLiteral("prescriptions"));
        QTest::keyClick(window(), Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
        QTest::keyClick(window(), Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
        QTest::keyClick(window(), Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
        QTest::qWait(200);
        QCOMPARE(settings->property("tab").toString(), QStringLiteral("backups"));

        // Narrow windows keep working.
        window()->resize(900, 640);
        QTest::qWait(200);
        openSection(QStringLiteral("home"));
        screenshot(language + QStringLiteral("-6-home-narrow"));
    }

    // The first page: the recent consultations, and the two ways into Patients.
    void home()
    {
        m_env->services->completeOnboarding();
        notamed::core::Practice practice;
        practice.doctorName = QStringLiteral("Dr Karim Haddad");
        m_env->services->practice().save(practice);
        const auto add = [this](const char* lastName, const char* firstName, int daysAgo,
                                const QString& diseases) {
            notamed::core::Patient p;
            p.lastName = QString::fromLatin1(lastName);
            p.firstName = QString::fromLatin1(firstName);
            p.insertionDate = QDate(2024, 1, 15);
            notamed::core::Consultation c;
            c.patientId = m_env->services->patients().create(p).id;
            c.date = QDate::currentDate().addDays(-daysAgo);
            c.diseases = diseases;
            m_env->services->consultations().create(c);
            QTest::qWait(2); // the same day, the last one written comes first
            return c.patientId.toString(QUuid::WithoutBraces);
        };
        add("Meziane", "Lina", 4, {});
        add("Haddad", "Samir", 1, QStringLiteral("Grippe"));
        const QString amine = add("Zerrouki", "Amine", 0, QStringLiteral("Hypertension"));
        const QString fatima = add("Benali", "Fatima", 0, QStringLiteral("Angine"));

        start();
        setLanguage(QStringLiteral("fr"));
        QVERIFY(findPage("HomePage"));
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-23-home"));

        // Down, Down, Enter: the second patient, on their consultations.
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        QCOMPARE(findPage("PatientsPage")->property("selectedId").toString(), amine);
        QVERIFY(findPage("PatientConsultations"));

        // A click on it. Doubled, it does not reach the patients' list, where another patient
        // comes under the pointer.
        openSection(QStringLiteral("home"));
        const QQuickItem* row = findItem(QStringLiteral("recentConsultation"));
        QVERIFY(row);
        doubleClick(row->mapToScene(QPointF(30, 1.5 * row->height())).toPoint()); // the second
        QCOMPARE(findPage("PatientsPage")->property("selectedId").toString(), amine);

        // « Nouveau patient » and Ctrl+N.
        openSection(QStringLiteral("home"));
        clickButton(QStringLiteral("Nouveau patient"));
        QVERIFY(findPage("PatientsPage")->property("creating").toBool());
        openSection(QStringLiteral("home"));
        QTest::keyClick(window(), Qt::Key_N, Qt::ControlModifier);
        QTest::qWait(300);
        QVERIFY(findPage("PatientsPage")->property("creating").toBool());

        // « Chercher un patient » and Ctrl+F: a name can be typed at once.
        openSection(QStringLiteral("home"));
        clickButton(QStringLiteral("Chercher un patient"));
        type("ben");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        QCOMPARE(findPage("PatientsPage")->property("selectedId").toString(), fatima);
        openSection(QStringLiteral("home"));
        QTest::keyClick(window(), Qt::Key_F, Qt::ControlModifier);
        QTest::qWait(300);
        type("zer");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        QCOMPARE(findPage("PatientsPage")->property("selectedId").toString(), amine);
    }

    void restoringABackup()
    {
        m_env->services->completeOnboarding();
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = QDate(2024, 1, 15);
        m_env->services->patients().create(p);
        auto* backups = m_env->services->backups();
        backups->setClock([] { return QDateTime(QDate(2026, 12, 10), QTime(18, 40)); });
        QVERIFY(backups->backUpNow());
        const QString backup =
            notamed::data::dailyBackupPath(m_env->backupDir.path(), QDate(2026, 12, 10));
        p.lastName = QStringLiteral("Zerrouki");
        p.firstName = QStringLiteral("Amine");
        m_env->services->patients().create(p);
        backups->setClock([] { return QDateTime(QDate(2026, 12, 11), QTime(9, 30)); });

        start();
        setLanguage(QStringLiteral("fr"));
        openSection(QStringLiteral("patients"));
        const auto* patients =
            findPage("PatientsPage")->findChild<notamed::app::PatientListModel*>();
        QVERIFY(patients);
        QCOMPARE(patients->count(), 2);
        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "openSettings",
                                          Q_ARG(QVariant, QStringLiteral("backups"))));
        QTest::qWait(300);

        // A file that is not a backup: said so, nothing else.
        const QString notes = m_env->filesDir.filePath(QStringLiteral("notes.notamed"));
        QFile file(notes);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("Not a backup");
        file.close();
        chooseBackupToRestore(notes);
        screenshot(QStringLiteral("fr-22-restore-refused"));
        clickButton(QStringLiteral("OK"));

        // The backup: what it holds, then Enter (a reflex) does not restore it.
        chooseBackupToRestore(backup);
        screenshot(QStringLiteral("fr-22-restore-confirm"));
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        QVERIFY(findPage("SettingsBackupsTab")
                    ->findChild<QObject*>(QStringLiteral("restoreDialog"))
                    ->property("opened")
                    .toBool());
        clickButton(QStringLiteral("Restaurer"));
        screenshot(QStringLiteral("fr-22-restored"));

        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "navigate",
                                          Q_ARG(QVariant, QStringLiteral("patients"))));
        QTest::qWait(300);
        patients = findPage("PatientsPage")->findChild<notamed::app::PatientListModel*>();
        QCOMPARE(patients->count(), 1);
    }

    // Settings › Security, from no password to a password changed, then removed.
    void securityTab()
    {
        m_env.reset();
        m_env = std::make_unique<TestEnvironment>(true);
        m_env->services->completeOnboarding();
        auto* backups = m_env->services->backups();
        backups->setClock([] { return QDateTime(QDate(2026, 12, 25), QTime(18, 0)); });
        QVERIFY(backups->backUpNow());
        backups->setClock([] { return QDateTime(QDate(2026, 12, 26), QTime(9, 0)); });

        start();
        setLanguage(QStringLiteral("fr"));
        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "openSettings",
                                          Q_ARG(QVariant, QStringLiteral("security"))));
        QTest::qWait(600);
        screenshot(QStringLiteral("fr-24-security-off"));
        const auto* encryption =
            findPage("SettingsSecurityTab")
                ->findChild<notamed::app::EncryptionController*>(QStringLiteral("encryption"));
        QVERIFY(encryption);

        // Enter submits; a mistake is said, and typing clears it.
        clickButton(QStringLiteral("Protéger par un mot de passe…"));
        type("secret01");
        QTest::keyClick(window(), Qt::Key_Tab);
        type("secret02");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        screenshot(QStringLiteral("fr-24-security-password"));
        QVERIFY(!encryption->error().isEmpty());
        type("secret01");
        QVERIFY(encryption->error().isEmpty());
        QTest::keyClick(window(), Qt::Key_Tab);
        type("secret01");
        QTest::keyClick(window(), Qt::Key_Return);
        QTRY_VERIFY(!encryption->recoveryCode().isEmpty());
        QTest::qWait(400);
        screenshot(QStringLiteral("fr-24-security-code"));

        // Nothing until the code is kept.
        clickButton(QStringLiteral("Protéger mes données"));
        QVERIFY(!encryption->enabled());
        clickButton(QStringLiteral("J’ai ce code sur papier"));
        clickButton(QStringLiteral("Protéger mes données"));
        QTRY_VERIFY(encryption->enabled());
        QVERIFY(encryption->recoveryCode().isEmpty());
        QTest::qWait(400);
        QCOMPARE(encryption->plainBackups(), 1); // yesterday's: today's was made again
        screenshot(QStringLiteral("fr-24-security-on"));
        clickButton(QStringLiteral("Les protéger aussi"));
        QTRY_VERIFY(!encryption->encryptingBackups());
        QCOMPARE(encryption->plainBackups(), 0);

        clickButton(QStringLiteral("Changer le mot de passe…"));
        screenshot(QStringLiteral("fr-24-security-change"));
        for (const char* password : {"secret01", "secret03", "secret03"}) {
            type(password);
            QTest::keyClick(window(), Qt::Key_Tab);
        }
        clickButton(QStringLiteral("Changer"));
        QTest::qWait(400);
        QVERIFY(m_env->db->encryption()->lock.unlock(QStringLiteral("secret03")));
        screenshot(QStringLiteral("fr-24-security-changed"));

        // Enter on « Annuler » cancels, whatever was typed.
        clickButton(QStringLiteral("Retirer la protection…"));
        type("secret03");
        QTest::keyClick(window(), Qt::Key_Tab);
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(400);
        QVERIFY(encryption->enabled());

        clickButton(QStringLiteral("Retirer la protection…"));
        type("secret03");
        screenshot(QStringLiteral("fr-24-security-remove"));
        QTest::keyClick(window(), Qt::Key_Return);
        QTRY_VERIFY(!encryption->enabled());
    }

    void officialMedications()
    {
        m_env->services->completeOnboarding();
        auto& medications = m_env->services->medications();
        medications.restoreOfficial(); // the test starts without it
        notamed::core::Medication mine;
        mine.name = QStringLiteral("Tisane");
        medications.create(mine);
        const auto all = medications.list().size();

        start();
        setLanguage(QStringLiteral("fr"));
        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "openSettings",
                                          Q_ARG(QVariant, QStringLiteral("prescriptions"))));
        QTest::qWait(600);
        // Down to the end of the page.
        const auto toTheEnd = [this] {
            auto* item = qobject_cast<QQuickItem*>(findPage("SettingsPrescriptionsTab"));
            while (item && !item->inherits("QQuickFlickable")) {
                item = item->parentItem();
            }
            QVERIFY(item);
            item->setProperty("contentY",
                              item->property("contentHeight").toDouble() - item->height());
            QTest::qWait(200);
        };
        toTheEnd();
        clickButton(QStringLiteral("Retirer la liste officielle…"));
        screenshot(QStringLiteral("fr-25-official-remove"));
        clickButton(QStringLiteral("Annuler"));
        QCOMPARE(medications.list().size(), all);

        clickButton(QStringLiteral("Retirer la liste officielle…"));
        clickButton(QStringLiteral("Retirer"));
        QCOMPARE(medications.list().size(), std::size_t(1));
        toTheEnd();
        screenshot(QStringLiteral("fr-25-official-removed"));
        clickButton(QStringLiteral("Remettre la liste officielle"));
        QCOMPARE(medications.list().size(), all);
    }

    // A backup from another computer, with its own password.
    void restoringALockedBackup()
    {
        m_env->services->completeOnboarding();
        const QString file = m_env->filesDir.filePath(QStringLiteral("autre.notamed"));
        {
            notamed::data::Database other(m_env->filesDir.filePath(QStringLiteral("autre.sqlite")));
            notamed::data::Migrator(other.connection())
                .migrate(notamed::data::Migrator::loadFromDirectory());
            const auto key = notamed::data::EncryptionKey::generate();
            other.encrypt(
                {key, notamed::data::KeyLock::create(key, QStringLiteral("secret01")).lock});
            notamed::data::writeBackup(other, m_env->filesDir.filePath(QStringLiteral("images")),
                                       file, QDateTime(QDate(2026, 12, 20), QTime(18, 0)));
        }
        start();
        setLanguage(QStringLiteral("fr"));
        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "openSettings",
                                          Q_ARG(QVariant, QStringLiteral("backups"))));
        QTest::qWait(300);
        chooseBackupToRestore(file);
        type("secret02");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-25-restore-locked"));
        type("secret01");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(500);
        screenshot(QStringLiteral("fr-25-restore-unlocked"));
        clickButton(QStringLiteral("Restaurer"));
        QTest::qWait(300);
        const QObject* tab = findPage("SettingsBackupsTab");
        QVERIFY(tab->property("restoreResult").toMap().value(QStringLiteral("ok")).toBool());
    }

    // What main.cpp shows first when the data is encrypted.
    void unlocking()
    {
        const auto key = notamed::data::EncryptionKey::generate();
        const auto created = notamed::data::KeyLock::create(key, QStringLiteral("secret01"));
        const QString keyFile = m_env->filesDir.filePath(QStringLiteral("notamed.sqlite.key"));
        notamed::app::AppServices::setInstance(nullptr); // it needs the database
        const auto open = [&](notamed::app::Unlocker& unlocker) {
            m_engine = std::make_unique<QQmlApplicationEngine>();
            connect(m_engine.get(), &QQmlEngine::warnings, this,
                    [this](const QList<QQmlError>& warnings) { m_warnings << warnings; });
            m_engine->setInitialProperties(
                {{QStringLiteral("unlocker"), QVariant::fromValue(&unlocker)}});
            m_engine->loadFromModule("NotaMed.App", "UnlockWindow");
            QVERIFY(window());
            QVERIFY(QTest::qWaitForWindowExposed(window()));
            QTest::qWait(200);
        };

        // The password: the field is ready to type in, also after a mistake.
        notamed::app::Unlocker withPassword(created.lock, keyFile);
        open(withPassword);
        type("secret02");
        screenshot(QStringLiteral("fr-23-unlock"));
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        QVERIFY(!withPassword.encryption());
        screenshot(QStringLiteral("fr-23-unlock-wrong"));
        type("secret01");
        QTest::keyClick(window(), Qt::Key_Return);
        QVERIFY(withPassword.encryption());
        QVERIFY(withPassword.encryption()->key == key);
        m_engine.reset();

        // Forgotten: the code, then a new password.
        notamed::app::Unlocker withCode(created.lock, keyFile);
        open(withCode);
        QTest::keyClick(window(), Qt::Key_Tab); // « J’ai oublié mon mot de passe »
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        QVERIFY(withCode.error().isEmpty()); // not taken for the password
        type("0000");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        screenshot(QStringLiteral("fr-23-unlock-code"));
        type(created.recoveryCode.toLower().toLatin1().constData());
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(200);
        QVERIFY(!withCode.encryption());
        type("nouveau1");
        QTest::keyClick(window(), Qt::Key_Tab);
        type("nouveau1");
        screenshot(QStringLiteral("fr-23-unlock-new-password"));
        QTest::keyClick(window(), Qt::Key_Return);
        QVERIFY(withCode.encryption());
        QVERIFY(withCode.encryption()->key == key);
        const auto saved = notamed::data::KeyLock::load(keyFile);
        QVERIFY(saved && saved->unlock(QStringLiteral("nouveau1")) == key);
        m_engine.reset();
    }

    void backupsTab()
    {
        m_env->services->completeOnboarding();
        auto* backups = m_env->services->backups();
        backups->setClock([] { return QDateTime(QDate(2026, 12, 11), QTime(9, 12)); });
        start();
        setLanguage(QStringLiteral("fr"));
        QObject* shell = findPage("AppShell");
        QVERIFY(QMetaObject::invokeMethod(shell, "navigate",
                                          Q_ARG(QVariant, QStringLiteral("settings"))));
        QTest::qWait(300);
        findPage("SettingsPage")->setProperty("tab", QStringLiteral("backups"));
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-20-backups-none"));

        // « Sauvegarder maintenant »: done, and it says so for a moment.
        const QQuickItem* button = findItem(QStringLiteral("backUpNow"));
        QVERIFY(button);
        QCOMPARE(button->property("text").toString(), QStringLiteral("Sauvegarder maintenant"));
        QTest::mouseClick(window(), Qt::LeftButton, {},
                          button->mapToScene(button->boundingRect().center()).toPoint());
        QCOMPARE(button->property("text").toString(), QStringLiteral("Sauvegardé ✓"));
        QVERIFY(backups->lastBackup().isValid());
        QTest::qWait(100);
        screenshot(QStringLiteral("fr-20-backups-done"));
        QTRY_COMPARE_WITH_TIMEOUT(button->property("text").toString(),
                                  QStringLiteral("Sauvegarder maintenant"), 5000);

        // The folder is gone (the USB stick is unplugged): said in red.
        QSettings().setValue(QStringLiteral("backup/folder"),
                             m_env->filesDir.filePath(QStringLiteral("missing/NotaMed")));
        QFile blocker(m_env->filesDir.filePath(QStringLiteral("missing")));
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();
        QVERIFY(!backups->backUpNow());
        QTest::qWait(100);
        screenshot(QStringLiteral("fr-20-backups-error"));

        // A week later, still not reached: a banner on every screen, « Voir » opens the tab.
        backups->setClock([] { return QDateTime(QDate(2026, 12, 18), QTime(9, 0)); });
        QVERIFY(!backups->backUpNow());
        QVERIFY(backups->overdue());
        QVERIFY(QMetaObject::invokeMethod(findPage("AppShell"), "navigate",
                                          Q_ARG(QVariant, QStringLiteral("patients"))));
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-21-backups-overdue"));
        clickBannerLink();
        QCOMPARE(findPage("SettingsPage")->property("tab").toString(), QStringLiteral("backups"));
    }

    void patients()
    {
        m_env->services->completeOnboarding();
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.birthDate = QDate(1950, 3, 12);
        p.phone = QStringLiteral("0555 12 34 56");
        p.insertionDate = QDate(2024, 1, 15);
        const QString id = m_env->services->patients().create(p).id.toString(QUuid::WithoutBraces);
        p.lastName = QStringLiteral("Zerrouki");
        p.firstName = QStringLiteral("Amine");
        p.birthDate = {};
        m_env->services->patients().create(p);

        start();
        openSection(QStringLiteral("patients"));
        QObject* page = findPage("PatientsPage");
        QVERIFY(page);
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-10-patients"));

        QVERIFY(QMetaObject::invokeMethod(page, "select", Q_ARG(QVariant, id)));
        QTest::qWait(300);
        QVERIFY(findPage("PatientDetail"));
        screenshot(QStringLiteral("fr-11-patient"));

        QVERIFY(QMetaObject::invokeMethod(page, "startNew"));
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-12-new-patient"));
    }

    // The keyboard path a doctor takes: type a name, Enter, Esc; and nothing typed after
    // closing a file lands in it.
    void patientsByKeyboard()
    {
        m_env->services->completeOnboarding();
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = QDate::currentDate();
        m_env->services->patients().create(p);
        p.lastName = QStringLiteral("Zerrouki");
        p.firstName = QStringLiteral("Amine");
        m_env->services->patients().create(p);

        start();
        openSection(QStringLiteral("patients"));
        QObject* shell = findPage("AppShell");
        QObject* page = findPage("PatientsPage");
        QVERIFY(page);
        QTest::qWait(100);

        // The search has the focus: typing filters, Enter opens the first patient found.
        type("zerr");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(100);
        QVERIFY(page->property("showingDetail").toBool());
        QVERIFY(findPage("PatientDetail"));

        // Esc closes the file, a second Esc clears the search.
        QTest::keyClick(window(), Qt::Key_Escape);
        QTest::qWait(100);
        QVERIFY(!page->property("showingDetail").toBool());
        QTest::keyClick(window(), Qt::Key_Escape);

        // Ctrl+N, then Esc: what is typed next goes to the search, not the closed form.
        QTest::keyClick(window(), Qt::Key_N, Qt::ControlModifier);
        QTest::qWait(100);
        QVERIFY(page->property("showingDetail").toBool());
        QTest::keyClick(window(), Qt::Key_Escape);
        QTest::qWait(100);
        QVERIFY(!page->property("showingDetail").toBool());
        type("ben");
        QVERIFY(!shell->property("hasUnsavedChanges").toBool());

        // Down enters the list, Enter opens the selected patient.
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(100);
        QVERIFY(page->property("showingDetail").toBool());
        QCOMPARE(page->property("selectedId").toString(), m_env->services->patients()
                                                              .list(QStringLiteral("benali"))
                                                              .front()
                                                              .id.toString(QUuid::WithoutBraces));
    }

    // Adding, renaming and deleting medications, by keyboard as a doctor would.
    void medications()
    {
        m_env->services->completeOnboarding();
        notamed::core::Medication m;
        m.name = QStringLiteral("Spasfon");
        m_env->services->medications().create(m);
        m.name = QStringLiteral("Augmentin 1 g");
        m_env->services->medications().create(m);
        m.name = QStringLiteral("Amoxicilline 500 mg");
        m_env->services->medications().create(m);
        m.name = QStringLiteral("Smecta");
        m_env->services->medications().create(m);
        m.name = QStringLiteral("Ventoline");
        m_env->services->medications().create(m);

        start();
        QObject* shell = findPage("AppShell");
        QVERIFY(QMetaObject::invokeMethod(shell, "navigate",
                                          Q_ARG(QVariant, QStringLiteral("medications"))));
        QTest::qWait(300);
        QVERIFY(findPage("MedicationsPage"));
        screenshot(QStringLiteral("fr-13-medications"));

        // Down enters the list, Up at the top goes back to the search.
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::qWait(100);
        screenshot(QStringLiteral("fr-13-medications-keyboard"));
        QTest::keyClick(window(), Qt::Key_Up);
        QTest::keyClick(window(), Qt::Key_Up);

        // A name that is not in the list: Enter offers to add it, Enter again saves it.
        type("doliprane");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-14-new-medication"));
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        auto names = [this] {
            QStringList list;
            for (const auto& medication : m_env->services->medications().list()) {
                list << medication.name;
            }
            return list;
        };
        QCOMPARE(names(), (QStringList{"Amoxicilline 500 mg", "Augmentin 1 g", "doliprane",
                                       "Smecta", "Spasfon", "Ventoline"}));

        // Found now: Enter opens it; renaming it takes Ctrl+A, the new name and Enter.
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        QTest::keyClick(window(), Qt::Key_A, Qt::ControlModifier);
        type("Doliprane 1000");
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        QCOMPARE(names(), (QStringList{"Amoxicilline 500 mg", "Augmentin 1 g", "Doliprane 1000",
                                       "Smecta", "Spasfon", "Ventoline"}));

        // Esc closes the dialog without saving, then clears the search.
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(300);
        type("xyz");
        QTest::keyClick(window(), Qt::Key_Escape);
        QTest::qWait(300);
        QCOMPARE(names(), (QStringList{"Amoxicilline 500 mg", "Augmentin 1 g", "Doliprane 1000",
                                       "Smecta", "Spasfon", "Ventoline"}));
        QTest::keyClick(window(), Qt::Key_Escape);
        QTest::qWait(100);
        QObject* page = findPage("MedicationsPage");
        QCOMPARE(page->property("searchText").toString(), QString());
    }

    // A consultation written entirely by keyboard: Ctrl+Tab to the consultations, then
    // symptoms, diagnosis, a medication taken from the suggestions, a new one, Ctrl+S.
    void consultation()
    {
        m_env->services->completeOnboarding();
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.birthDate = QDate(1950, 3, 12);
        p.insertionDate = QDate(2024, 1, 15);
        const QUuid patientId = m_env->services->patients().create(p).id;
        for (const char* name : {"Doliprane 1000 mg", "Doliprane 500 mg", "Spasfon"}) {
            notamed::core::Medication m;
            m.name = QString::fromLatin1(name);
            m_env->services->medications().create(m);
        }

        start();
        openSection(QStringLiteral("patients"));
        QObject* shell = findPage("AppShell");
        QObject* page = findPage("PatientsPage");
        QVERIFY(QMetaObject::invokeMethod(
            page, "select", Q_ARG(QVariant, patientId.toString(QUuid::WithoutBraces))));
        QTest::qWait(300);
        QObject* file = findPage("PatientFile");
        QVERIFY(file);
        QVERIFY(findPage("PatientDetail"));
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        QTest::qWait(200);
        QVERIFY(file->property("showingConsultations").toBool());
        QVERIFY(findPage("PatientConsultations"));
        QVERIFY(!findPage("PatientDetail"));
        screenshot(QStringLiteral("fr-14-no-consultations"));
        QVERIFY(QMetaObject::invokeMethod(file, "openConsultation", Q_ARG(QVariant, QString())));
        QTest::qWait(300);
        QVERIFY(findPage("ConsultationEditor"));
        screenshot(QStringLiteral("fr-15-new-consultation"));

        // The symptoms have the focus; Tab goes on to the diseases, then the medication.
        type("fievre, toux");
        QTest::keyClick(window(), Qt::Key_Tab);
        type("grippe");
        QTest::keyClick(window(), Qt::Key_Tab);
        type("doli");
        QTest::qWait(200);
        screenshot(QStringLiteral("fr-16-suggestions"));
        // Down twice: the second suggestion. Enter takes it and goes to the quantity.
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::keyClick(window(), Qt::Key_Down);
        QTest::keyClick(window(), Qt::Key_Return);
        type("1 comprime le soir");
        // Back in the medication from the quantity: typing goes on at its end.
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ShiftModifier);
        type("X");
        QCOMPARE(page->findChild<notamed::app::ConsultationFormController*>()
                     ->lines()
                     ->index(0)
                     .data(notamed::app::ConsultationLinesModel::MedicationNameRole)
                     .toString(),
                 QStringLiteral("Doliprane 500 mgX"));
        QTest::keyClick(window(), Qt::Key_Backspace);
        QTest::keyClick(window(), Qt::Key_Return);
        // Enter: on to the duration.
        QTest::keyClick(window(), Qt::Key_Return);
        type("5 jours");
        // Enter: a new line; this medication is not in the list yet.
        QTest::keyClick(window(), Qt::Key_Return);
        QTest::qWait(100);
        type("Smecta");
        QTest::keyClick(window(), Qt::Key_Return);
        type("3 sachets");
        QTest::qWait(200);
        screenshot(QStringLiteral("fr-17-consultation-filled"));
        QVERIFY(shell->property("hasUnsavedChanges").toBool());

        // Not saved yet: Ctrl+P does nothing, and the button is disabled.
        QObject* dialog = nullptr;
        for (QObject* child : file->findChildren<QObject*>()) {
            if (QString::fromLatin1(child->metaObject()->className())
                    .startsWith("PrescriptionDialog")) {
                dialog = child;
            }
        }
        QVERIFY(dialog);
        QVERIFY(!file->property("canPrint").toBool());
        // Pointed at, the disabled button says why.
        const QQuickItem* print = findItem(QStringLiteral("print"));
        QVERIFY(print);
        QTest::mouseMove(window(), print->mapToScene(print->boundingRect().center()).toPoint());
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-17-consultation-print-disabled"));
        QTest::keyClick(window(), Qt::Key_P, Qt::ControlModifier);
        QTest::qWait(200);
        QVERIFY(!dialog->property("visible").toBool());

        // Saved: the consultation stays open and can be printed.
        QTest::keyClick(window(), Qt::Key_S, Qt::ControlModifier);
        QTest::qWait(300);
        QVERIFY(file->property("consultationOpen").toBool());
        QVERIFY(file->property("saved").toBool());
        QVERIFY(file->property("canPrint").toBool());
        QTest::mouseMove(window(), QPoint(700, 500));
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-17-consultation-saved"));

        // The narrowest header with the list beside it: the buttons still fit.
        window()->resize(1158, 760);
        QTest::qWait(300);
        QVERIFY(page->property("wide").toBool());
        screenshot(QStringLiteral("fr-17-consultation-saved-narrow"));
        const QQuickItem* save = findItem(QStringLiteral("save"));
        QVERIFY(save);
        const QQuickItem* tabs = findItem(QStringLiteral("patientTabs"));
        QVERIFY(tabs);
        QVERIFY(print->mapToScene(QPointF(0, 0)).x() >=
                tabs->mapToScene(QPointF(tabs->width(), 0)).x());
        QVERIFY(save->mapToScene(QPointF(save->width(), 0)).x() <= window()->width() - 40);
        window()->resize(1180, 760);
        QTest::qWait(300);

        // Esc: back to the list of consultations.
        QTest::keyClick(window(), Qt::Key_Escape);
        QTest::qWait(200);
        QVERIFY(!file->property("consultationOpen").toBool());
        QVERIFY(file->property("showingConsultations").toBool());
        QVERIFY(!shell->property("hasUnsavedChanges").toBool());
        screenshot(QStringLiteral("fr-18-patient-consultations"));

        const auto consultations = m_env->services->consultations().listForPatient(patientId);
        QCOMPARE(consultations.size(), std::size_t(1));
        const auto& c = consultations.front();
        QCOMPARE(c.date, QDate::currentDate());
        QCOMPARE(c.symptoms, QStringLiteral("fievre, toux"));
        QCOMPARE(c.diseases, QStringLiteral("grippe"));
        QCOMPARE(c.lines.size(), std::size_t(2));
        QCOMPARE(c.lines[0].medicationName, QStringLiteral("Doliprane 500 mg"));
        QCOMPARE(c.lines[0].quantity, QStringLiteral("1 comprime le soir"));
        QCOMPARE(c.lines[0].duration, QStringLiteral("5 jours"));
        QCOMPARE(c.lines[1].medicationName, QStringLiteral("Smecta"));
        QCOMPARE(c.lines[1].quantity, QStringLiteral("3 sachets"));
        QCOMPARE(m_env->services->medications().list().size(), std::size_t(4)); // Smecta added

        // The next consultation can take the same medications in one click.
        QVERIFY(QMetaObject::invokeMethod(file, "openConsultation", Q_ARG(QVariant, QString())));
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-18-renew"));
        clickButton(QStringLiteral("Mêmes médicaments que le %1")
                        .arg(QDate::currentDate().toString(u"dd/MM/yyyy")));
        screenshot(QStringLiteral("fr-18-renewed"));
        auto* renewed = page->findChild<notamed::app::ConsultationFormController*>();
        QVERIFY(renewed);
        QCOMPARE(renewed->lines()->rowCount(), 2);
        QVERIFY(renewed->hasMedications());
        renewed->discard();
        QTest::keyClick(window(), Qt::Key_Escape);
        QTest::qWait(200);
        QVERIFY(!file->property("consultationOpen").toBool());

        // Reopened, Ctrl+P shows its prescription, ready to print; Esc closes it.
        notamed::core::Practice practice;
        practice.doctorName = QStringLiteral("Dr Karim Haddad");
        practice.specialty = QStringLiteral("Médecine générale");
        practice.orderNumber = QStringLiteral("16/4521");
        practice.address = QStringLiteral("12 rue Didouche Mourad\n16000 Alger");
        practice.phone = QStringLiteral("023 45 67 89");
        {
            // A round logo with a cross.
            QImage logo(300, 300, QImage::Format_ARGB32);
            logo.fill(Qt::transparent);
            QPainter painter(&logo);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setBrush(QColor(0x1D, 0x4E, 0x89));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(0, 0, 300, 300);
            painter.setBrush(Qt::white);
            painter.drawRect(125, 60, 50, 180);
            painter.drawRect(60, 125, 180, 50);
            painter.end();
            const QString path =
                QDir(m_env->services->filesDirectory()).filePath("logo-source.png");
            QVERIFY(logo.save(path));
            practice.logoFile = m_env->services->images().add(path);
        }
        m_env->services->practice().save(practice);
        QVERIFY(QMetaObject::invokeMethod(file, "openConsultation",
                                          Q_ARG(QVariant, c.id.toString(QUuid::WithoutBraces))));
        QTest::qWait(300);
        QTest::keyClick(window(), Qt::Key_P, Qt::ControlModifier);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QTest::qWait(300);
        screenshot(QStringLiteral("fr-19-prescription"));
        auto* printer = dialog->findChild<notamed::app::PrescriptionPrinter*>();
        QVERIFY(printer);
        QCOMPARE(printer->pages().size(), 1);

        // Too long for one page: after the first, asks to turn the sheet over.
        auto longer = c;
        for (int i = 0; i < 12; ++i) {
            longer.lines.push_back(c.lines[0]);
        }
        m_env->services->consultations().update(longer);
        printer->setConsultationId(printer->consultationId());
        QCOMPARE(printer->pages().size(), 2);
        {
            QPrinter pdf(QPrinter::HighResolution);
            pdf.setOutputFormat(QPrinter::PdfFormat);
            pdf.setOutputFileName(QDir(m_env->filesDir.path()).filePath("front.pdf"));
            QVERIFY(printer->printOn(pdf));
        }
        QTest::qWait(300);
        const auto* turn = dialog->findChild<QQuickItem*>(QStringLiteral("turnSheet"));
        QVERIFY(turn && turn->isVisible());
        screenshot(QStringLiteral("fr-19-prescription-turn-over"));
        m_env->services->consultations().update(c);
        QTest::keyClick(window(), Qt::Key_Escape);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(printer->pages().isEmpty());                  // the preview's files are gone
        QVERIFY(file->property("consultationOpen").toBool()); // Esc closed the dialog only

        // Changed: it prints again only once saved, and stays open behind the dialog.
        auto* consultationForm = page->findChild<notamed::app::ConsultationFormController*>();
        QVERIFY(consultationForm);
        consultationForm->setProperty("symptoms", QStringLiteral("fievre, toux persistante"));
        QVERIFY(shell->property("hasUnsavedChanges").toBool());
        QTest::keyClick(window(), Qt::Key_P, Qt::ControlModifier);
        QTest::qWait(200);
        QVERIFY(!dialog->property("visible").toBool());
        QTest::keyClick(window(), Qt::Key_S, Qt::ControlModifier);
        QVERIFY(!shell->property("hasUnsavedChanges").toBool());
        clickButton(QStringLiteral("Imprimer"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        QVERIFY(file->property("consultationOpen").toBool());
        QVERIFY(m_env->services->consultations().findById(c.id)->symptoms.endsWith(u"persistante"));

        // Enter on Cancel cancels: it never prints.
        QQuickItem* cancel = nullptr;
        for (QQuickItem* item : dialog->findChildren<QQuickItem*>()) {
            if (item->inherits("QQuickAbstractButton") &&
                item->property("text").toString() == QStringLiteral("Annuler")) {
                cancel = item;
            }
        }
        QVERIFY(cancel);
        cancel->forceActiveFocus();
        QTest::keyClick(window(), Qt::Key_Return);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(printer->error().isEmpty()); // no attempt to print
        QVERIFY(file->property("consultationOpen").toBool());

        // Saved, but without medications: nothing to print.
        notamed::core::Consultation advice;
        advice.patientId = patientId;
        advice.date = QDate::currentDate();
        advice.symptoms = QStringLiteral("Fatigue");
        const QUuid adviceId = m_env->services->consultations().create(advice).id;
        QVERIFY(QMetaObject::invokeMethod(
            file, "openConsultation", Q_ARG(QVariant, adviceId.toString(QUuid::WithoutBraces))));
        QTest::qWait(300);
        QVERIFY(!file->property("canPrint").toBool());
        QTest::keyClick(window(), Qt::Key_P, Qt::ControlModifier);
        QTest::qWait(200);
        QVERIFY(!dialog->property("visible").toBool());
        screenshot(QStringLiteral("fr-17-consultation-no-medication"));

        // Saved while typing: the text goes on where it was, in the fields and the lines.
        QVERIFY(QMetaObject::invokeMethod(file, "openConsultation", Q_ARG(QVariant, QString())));
        QTest::qWait(300);
        type("fatigue ");
        QTest::keyClick(window(), Qt::Key_S, Qt::ControlModifier);
        type("generale");
        QCOMPARE(consultationForm->property("symptoms").toString(),
                 QStringLiteral("fatigue generale"));
        QTest::keyClick(window(), Qt::Key_Tab);
        QTest::keyClick(window(), Qt::Key_Tab);
        type("Spasfon");
        QTest::keyClick(window(), Qt::Key_Return);
        type("2");
        QTest::keyClick(window(), Qt::Key_S, Qt::ControlModifier);
        type(" par jour");
        QTest::keyClick(window(), Qt::Key_S, Qt::ControlModifier);
        QTest::qWait(100);
        QVERIFY(!shell->property("hasUnsavedChanges").toBool());
        const auto typed = m_env->services->consultations().findById(
            QUuid::fromString(consultationForm->consultationId()));
        QVERIFY(typed.has_value());
        QCOMPARE(typed->symptoms, QStringLiteral("fatigue generale"));
        QCOMPARE(typed->lines.size(), std::size_t(1));
        QCOMPARE(typed->lines.front().quantity, QStringLiteral("2 par jour"));

        // Left unchanged, the way out goes back to the list without asking. Doubled, it does
        // not close the patient's file too.
        const QQuickItem* wayOut = findItem(QStringLiteral("wayOut"));
        QVERIFY(wayOut);
        doubleClick(
            wayOut->mapToScene(QPointF(wayOut->width() - 30, wayOut->height() / 2)).toPoint());
        QVERIFY(!file->property("consultationOpen").toBool());
        QVERIFY(page->property("showingDetail").toBool());

        // Ctrl+Tab back to the patient's file.
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        QTest::qWait(100);
        QVERIFY(!file->property("showingConsultations").toBool());
        QVERIFY(findPage("PatientDetail"));
        // The same button now closes the file.
        clickButton(QStringLiteral("Fermer"));
        QVERIFY(!page->property("showingDetail").toBool());

        // A patient deleted while one of their consultations is being written: nothing
        // is left to save.
        QVERIFY(QMetaObject::invokeMethod(
            page, "select", Q_ARG(QVariant, patientId.toString(QUuid::WithoutBraces))));
        QTest::qWait(300);
        QVERIFY(QMetaObject::invokeMethod(file, "openConsultation", Q_ARG(QVariant, QString())));
        QTest::qWait(300);
        type("toux");
        QVERIFY(shell->property("hasUnsavedChanges").toBool());
        QTest::keyClick(window(), Qt::Key_Tab, Qt::ControlModifier);
        auto* patientForm = page->findChild<notamed::app::PatientFormController*>();
        QVERIFY(patientForm);
        QVERIFY(patientForm->remove());
        QTest::qWait(100);
        QVERIFY(!page->property("showingDetail").toBool());
        QVERIFY(!shell->property("hasUnsavedChanges").toBool());
    }

    void cannotStart_data()
    {
        QTest::addColumn<bool>("tooNew");
        QTest::addColumn<QString>("details");
        QTest::newRow("damaged") << false << QStringLiteral("file is not a database");
        QTest::newRow("too-new") << true
                                 << QStringLiteral("Database schema version 9 is newer than this "
                                                   "application supports (7)");
    }

    // What main.cpp shows when the database cannot be opened.
    void cannotStart()
    {
        QFETCH(bool, tooNew);
        QFETCH(QString, details);
        notamed::app::AppServices::setInstance(nullptr); // it needs the database
        m_engine = std::make_unique<QQmlApplicationEngine>();
        connect(m_engine.get(), &QQmlEngine::warnings, this,
                [this](const QList<QQmlError>& warnings) { m_warnings << warnings; });
        m_engine->setInitialProperties(
            {{QStringLiteral("tooNew"), tooNew}, {QStringLiteral("details"), details}});
        m_engine->loadFromModule("NotaMed.App", "StartupError");
        QVERIFY(window());
        QVERIFY(QTest::qWaitForWindowExposed(window()));
        QTest::qWait(200);
        auto* report =
            window()->findChild<notamed::app::SupportReport*>(QStringLiteral("supportReport"));
        QVERIFY(report);
        QVERIFY(report->createIn(m_env->filesDir.path())); // not on the real desktop
        QTest::qWait(200);
        screenshot(QStringLiteral("fr-cannot-start-") +
                   QString::fromLatin1(QTest::currentDataTag()));
        clickButton(QStringLiteral("Fermer"));
        QVERIFY(!window()->isVisible());
    }

    void frenchOnly()
    {
        m_env->services->completeOnboarding();
        start();
        auto* language = m_engine->singletonInstance<notamed::app::LanguageManager*>(
            "NotaMed.App", "LanguageManager");
        QCOMPARE(language->language(), QStringLiteral("fr"));
        QCOMPARE(notamed::app::LanguageManager::supportedLanguages(),
                 QStringList{QStringLiteral("fr")});
        QCOMPARE(QGuiApplication::layoutDirection(), Qt::LeftToRight);
        QCOMPARE(QLocale().language(), QLocale::French);
    }
};

QTEST_MAIN(TestApp)
#include "tst_app.moc"
