#include "RecentConsultationsModel.h"
#include "TestEnvironment.h"

#include <QLocale>
#include <QTest>

#include <memory>

using cabinet::app::RecentConsultationsModel;

class TestRecentConsultations : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;

    QUuid addPatient(const QString& lastName)
    {
        cabinet::core::Patient p;
        p.lastName = lastName;
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = QDate::currentDate();
        return m_env->services->patients().create(p).id;
    }

    void addConsultation(const QUuid& patientId, int daysAgo, const QString& diseases,
                         const QString& symptoms = {})
    {
        cabinet::core::Consultation c;
        c.patientId = patientId;
        c.date = QDate::currentDate().addDays(-daysAgo);
        c.diseases = diseases;
        c.symptoms = symptoms;
        m_env->services->consultations().create(c);
    }

    static QStringList column(const RecentConsultationsModel& model, int role)
    {
        QStringList values;
        for (int row = 0; row < model.rowCount(); ++row) {
            values << model.data(model.index(row), role).toString();
        }
        return values;
    }

private slots:
    void init() { m_env = std::make_unique<TestEnvironment>(); }
    void cleanup() { m_env.reset(); }

    void namesTheDays()
    {
        const QUuid patient = addPatient(QStringLiteral("Benali"));
        addConsultation(patient, 0, QStringLiteral("Grippe"));
        addConsultation(patient, 1, QStringLiteral("Angine"));
        addConsultation(patient, 2, QStringLiteral("Asthme"));
        const RecentConsultationsModel model;
        QCOMPARE(column(model, RecentConsultationsModel::DayRole),
                 (QStringList{QStringLiteral("Today"), QStringLiteral("Yesterday"),
                              QLocale().toString(QDate::currentDate().addDays(-2),
                                                 QStringLiteral("dddd d MMMM yyyy"))}));
    }

    void showsTheDiagnosisElseTheSymptoms()
    {
        const QUuid patient = addPatient(QStringLiteral("Benali"));
        addConsultation(patient, 0, QStringLiteral("Grippe\nsaisonnière"), QStringLiteral("Toux"));
        addConsultation(patient, 1, {}, QStringLiteral("Fièvre"));
        const RecentConsultationsModel model;
        QCOMPARE(column(model, RecentConsultationsModel::SummaryRole),
                 (QStringList{QStringLiteral("Grippe saisonnière"), QStringLiteral("Fièvre")}));
        QCOMPARE(model.patientIdAt(0), patient.toString(QUuid::WithoutBraces));
        QVERIFY(model.patientIdAt(-1).isEmpty());
        QVERIFY(model.patientIdAt(2).isEmpty());
    }

    void reloadsOnChanges()
    {
        const RecentConsultationsModel model;
        QCOMPARE(model.count(), 0);
        const QUuid patient = addPatient(QStringLiteral("Benali"));
        addConsultation(patient, 0, {});
        m_env->services->notifyConsultationsChanged();
        QCOMPARE(model.count(), 1);

        // Deleting the patient deletes their consultations.
        m_env->services->patients().remove(patient);
        m_env->services->notifyPatientsChanged();
        QCOMPARE(model.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestRecentConsultations)
#include "tst_recent_consultations.moc"
