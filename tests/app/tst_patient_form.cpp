#include "PatientFormController.h"
#include "PatientListModel.h"
#include "TestEnvironment.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace cabinet::app;

class TestPatientForm : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;

    // Saves a patient through a form and returns its id.
    static QString add(const QString& lastName, const QString& firstName,
                       const QString& birthDate = {})
    {
        PatientFormController form;
        form.setProperty("lastName", lastName);
        form.setProperty("firstName", firstName);
        form.setProperty("birthDate", birthDate);
        if (!form.save()) {
            return {};
        }
        return form.patientId();
    }

private slots:
    void init() { m_env = std::make_unique<TestEnvironment>(); }
    void cleanup() { m_env.reset(); }

    void startsEmptyWithTodayAsInsertionDate()
    {
        PatientFormController form;
        QVERIFY(form.isNew());
        QVERIFY(!form.modified());
        QCOMPARE(form.property("insertionDate").toString(),
                 QDate::currentDate().toString(u"dd/MM/yyyy"));
    }

    void tracksChanges()
    {
        PatientFormController form;
        form.setProperty("lastName", QStringLiteral("Benali"));
        QVERIFY(form.modified());
        form.discard();
        QVERIFY(!form.modified());
        QCOMPARE(form.property("lastName").toString(), QString());
    }

    void savesAndLoads()
    {
        PatientFormController form;
        QSignalSpy saved(&form, &PatientFormController::saved);
        form.setProperty("lastName", QStringLiteral(" Benali "));
        form.setProperty("firstName", QStringLiteral("Fatima"));
        form.setProperty("birthDate", QStringLiteral("12/03/1950"));
        form.setProperty("phone", QStringLiteral("0555 12 34 56"));
        form.setProperty("address", QStringLiteral("12 rue Didouche\nAlger"));
        QVERIFY(form.save());
        QCOMPARE(saved.count(), 1);
        QVERIFY(!form.isNew());
        QVERIFY(!form.modified());
        QCOMPARE(form.property("lastName").toString(), QStringLiteral("Benali")); // as stored

        PatientFormController other;
        other.load(form.patientId());
        QCOMPARE(other.property("firstName").toString(), QStringLiteral("Fatima"));
        QCOMPARE(other.property("birthDate").toString(), QStringLiteral("12/03/1950"));
        QCOMPARE(other.property("address").toString(), QStringLiteral("12 rue Didouche\nAlger"));
        QVERIFY(other.age() >= 76);
    }

    void savingKeepsTheAddressBeingTyped()
    {
        PatientFormController form;
        form.setProperty("lastName", QStringLiteral("Benali"));
        form.setProperty("firstName", QStringLiteral("Fatima"));
        form.setProperty("address", QStringLiteral("12 rue "));
        QVERIFY(form.save());
        QVERIFY(!form.modified());
        QCOMPARE(form.property("address").toString(), QStringLiteral("12 rue "));
    }

    void reportsErrorsPerField()
    {
        PatientFormController form;
        form.setProperty("phone", QStringLiteral("abc"));
        QVERIFY(!form.save());
        const QVariantMap errors = form.errors();
        QVERIFY(errors.contains(QStringLiteral("lastName")));
        QVERIFY(errors.contains(QStringLiteral("firstName")));
        QVERIFY(errors.contains(QStringLiteral("phone")));
        QVERIFY(form.isNew());

        form.clearError(QStringLiteral("phone"));
        QVERIFY(!form.errors().contains(QStringLiteral("phone")));
    }

    void rejectsIncompleteDate()
    {
        PatientFormController form;
        form.setProperty("lastName", QStringLiteral("Benali"));
        form.setProperty("firstName", QStringLiteral("Fatima"));
        form.setProperty("birthDate", QStringLiteral("12/MM/1950"));
        QVERIFY(!form.save());
        QVERIFY(form.errors().contains(QStringLiteral("birthDate")));
        QVERIFY(m_env->services->patients().list().empty());
    }

    void removes()
    {
        const QString id = add(QStringLiteral("Benali"), QStringLiteral("Fatima"));
        PatientFormController form;
        form.load(id);
        QSignalSpy removed(&form, &PatientFormController::removed);
        QVERIFY(form.remove());
        QCOMPARE(removed.count(), 1);
        QVERIFY(form.isNew());
        QVERIFY(m_env->services->patients().list().empty());
    }

    void listFollowsChangesAndSearch()
    {
        PatientListModel model;
        QAbstractItemModelTester tester(&model);
        QCOMPARE(model.count(), 0);

        add(QStringLiteral("Zerrouki"), QStringLiteral("Amine"));
        const QString fatima =
            add(QStringLiteral("Benali"), QStringLiteral("Fatima"), QStringLiteral("12/03/1950"));
        QCOMPARE(model.count(), 2);
        QCOMPARE(model.patientIdAt(0), fatima); // sorted by name
        const QModelIndex first = model.index(0);
        QCOMPARE(first.data(PatientListModel::LastNameRole).toString(), QStringLiteral("Benali"));
        QCOMPARE(first.data(PatientListModel::BirthDateRole).toString(),
                 QStringLiteral("12/03/1950"));
        QVERIFY(first.data(PatientListModel::AgeRole).toInt() >= 76);
        QCOMPARE(model.index(1).data(PatientListModel::AgeRole).toInt(), -1);
        QCOMPARE(first.data(PatientListModel::InitialRole).toString(), QStringLiteral("B"));
        QCOMPARE(model.index(1).data(PatientListModel::InitialRole).toString(),
                 QStringLiteral("Z"));

        model.setSearch(QStringLiteral("zerr"));
        QCOMPARE(model.count(), 1);
        model.setSearch({});
        QCOMPARE(model.count(), 2);
        QCOMPARE(model.patientIdAt(5), QString());
    }
};

QTEST_MAIN(TestPatientForm)
#include "tst_patient_form.moc"
