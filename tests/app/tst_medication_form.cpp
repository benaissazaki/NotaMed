#include "MedicationFormController.h"
#include "MedicationListModel.h"
#include "TestEnvironment.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace notamed::app;

class TestMedicationForm : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;

    static QString add(const QString& name)
    {
        MedicationFormController form;
        form.setProperty("name", name);
        return form.save() ? form.medicationId() : QString();
    }

private slots:
    void init() { m_env = std::make_unique<TestEnvironment>(); }
    void cleanup() { m_env.reset(); }

    void savesAndRenames()
    {
        MedicationFormController form;
        QVERIFY(form.isNew());
        QVERIFY(!form.modified());
        QSignalSpy saved(&form, &MedicationFormController::saved);

        form.setProperty("name", QStringLiteral(" Doliprane "));
        QVERIFY(form.modified());
        QVERIFY(form.save());
        QCOMPARE(saved.count(), 1);
        QVERIFY(!form.isNew());
        QCOMPARE(form.property("name").toString(), QStringLiteral("Doliprane"));

        MedicationFormController other;
        other.load(form.medicationId());
        other.setProperty("name", QStringLiteral("Doliprane 1000 mg"));
        QVERIFY(other.save());
        QCOMPARE(m_env->services->medications().list().front().name,
                 QStringLiteral("Doliprane 1000 mg"));
    }

    void reportsMissingAndDuplicateNames()
    {
        add(QStringLiteral("Spasfon"));
        MedicationFormController form;
        QVERIFY(!form.save());
        QVERIFY(form.errors().contains(QStringLiteral("name")));

        form.setProperty("name", QStringLiteral("SPASFON"));
        QVERIFY(!form.save());
        const QString duplicate = form.errors().value(QStringLiteral("name")).toString();
        QVERIFY(!duplicate.isEmpty());
        form.clearError(QStringLiteral("name"));
        QVERIFY(form.errors().isEmpty());
    }

    void removes()
    {
        MedicationFormController form;
        form.load(add(QStringLiteral("Spasfon")));
        QSignalSpy removed(&form, &MedicationFormController::removed);
        QVERIFY(form.remove());
        QCOMPARE(removed.count(), 1);
        QVERIFY(form.isNew());
        QVERIFY(m_env->services->medications().list().empty());
    }

    void listFollowsChangesAndSearch()
    {
        MedicationListModel model;
        QAbstractItemModelTester tester(&model);
        add(QStringLiteral("Spasfon"));
        const QString doliprane = add(QStringLiteral("Doliprane"));
        QCOMPARE(model.count(), 2);
        QCOMPARE(model.medicationIdAt(0), doliprane);
        QCOMPARE(model.index(0).data(MedicationListModel::NameRole).toString(),
                 QStringLiteral("Doliprane"));

        QCOMPARE(model.index(0).data(MedicationListModel::InitialRole).toString(),
                 QStringLiteral("D"));

        add(QStringLiteral("éfferalgan"));
        add(QStringLiteral("5-FU"));
        QCOMPARE(model.index(0).data(MedicationListModel::InitialRole).toString(),
                 QStringLiteral("#"));
        QCOMPARE(model.index(2).data(MedicationListModel::InitialRole).toString(),
                 QStringLiteral("E"));

        model.setSearch(QStringLiteral("spas"));
        QCOMPARE(model.count(), 1);
        QCOMPARE(model.medicationIdAt(1), QString());
    }
};

QTEST_MAIN(TestMedicationForm)
#include "tst_medication_form.moc"
