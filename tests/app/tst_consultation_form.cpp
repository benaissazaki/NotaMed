#include "ConsultationFormController.h"
#include "ConsultationLinesModel.h"
#include "ConsultationListModel.h"
#include "MedicationFormController.h"
#include "TestEnvironment.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace notamed::app;

class TestConsultationForm : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;
    QString m_patientId;

    QVariant line(ConsultationFormController& form, int row, int role)
    {
        return form.lines()->index(row).data(role);
    }

private slots:
    void init()
    {
        m_env = std::make_unique<TestEnvironment>();
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = QDate::currentDate();
        m_patientId = m_env->services->patients().create(p).id.toString(QUuid::WithoutBraces);
    }

    void cleanup() { m_env.reset(); }

    void startsTodayWithOneEmptyLine()
    {
        ConsultationFormController form;
        QAbstractItemModelTester tester(form.lines());
        form.startNew(m_patientId);
        QVERIFY(form.isNew());
        QCOMPARE(form.patientId(), m_patientId);
        QCOMPARE(form.property("date").toString(), QDate::currentDate().toString(u"dd/MM/yyyy"));
        QCOMPARE(form.lines()->rowCount(), 1);
        QVERIFY(!form.modified()); // an empty line is not a change
    }

    void savesAndAddsUnknownMedications()
    {
        MedicationFormController medication;
        medication.setProperty("name", QStringLiteral("Doliprane 1000 mg"));
        QVERIFY(medication.save());

        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setProperty("symptoms", QStringLiteral("Fièvre"));
        form.setProperty("diseases", QStringLiteral("Grippe"));
        form.setMedicationName(0, QStringLiteral("doliprane 1000 mg"));
        QVERIFY(line(form, 0, ConsultationLinesModel::KnownRole).toBool());
        form.setQuantity(0, QStringLiteral("2 comprimés"));
        form.addLine();
        form.setMedicationName(1, QStringLiteral("Spasfon"));
        QVERIFY(!line(form, 1, ConsultationLinesModel::KnownRole).toBool()); // will be added
        QVERIFY(form.modified());

        QSignalSpy saved(&form, &ConsultationFormController::saved);
        QVERIFY(form.save());
        QCOMPARE(saved.count(), 1);
        QVERIFY(!form.modified());
        QCOMPARE(m_env->services->medications().list().size(), std::size_t(2));
        // As stored: the existing medication's own name.
        QCOMPARE(line(form, 0, ConsultationLinesModel::MedicationNameRole).toString(),
                 QStringLiteral("Doliprane 1000 mg"));
        QVERIFY(line(form, 1, ConsultationLinesModel::KnownRole).toBool());

        ConsultationFormController other;
        other.load(form.consultationId());
        QCOMPARE(other.property("diseases").toString(), QStringLiteral("Grippe"));
        QCOMPARE(other.lines()->rowCount(), 2);
        QCOMPARE(line(other, 1, ConsultationLinesModel::MedicationNameRole).toString(),
                 QStringLiteral("Spasfon"));
    }

    // Saving leaves the form open: what is being typed stays as it is.
    void savingKeepsTheTextAndTheLines()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setProperty("symptoms", QStringLiteral("Fièvre "));
        form.addLine(); // the first line stays empty
        form.setMedicationName(1, QStringLiteral("Spasfon"));
        form.setQuantity(1, QStringLiteral("2 "));
        QSignalSpy reset(form.lines(), &QAbstractItemModel::modelReset);
        QVERIFY(form.save());
        QVERIFY(!form.modified());
        QCOMPARE(reset.count(), 0);
        QCOMPARE(form.property("symptoms").toString(), QStringLiteral("Fièvre "));
        QCOMPARE(form.lines()->rowCount(), 2);
        QCOMPARE(line(form, 1, ConsultationLinesModel::QuantityRole).toString(),
                 QStringLiteral("2 "));
        QVERIFY(line(form, 1, ConsultationLinesModel::KnownRole).toBool());
    }

    void knowsWhetherItHasMedications()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        QVERIFY(!form.hasMedications()); // only the empty line
        form.setMedicationName(0, QStringLiteral("  "));
        QVERIFY(!form.hasMedications());
        form.setMedicationName(0, QStringLiteral("Spasfon"));
        QVERIFY(form.hasMedications());
        QVERIFY(form.save());
        QVERIFY(form.hasMedications());
        form.removeLine(0);
        QVERIFY(!form.hasMedications());
    }

    void marksLineWithoutMedication()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setQuantity(0, QStringLiteral("2 comprimés"));
        QVERIFY(!form.save());
        QVERIFY(form.errors().contains(QStringLiteral("lines")));
        QVERIFY(!line(form, 0, ConsultationLinesModel::ErrorRole).toString().isEmpty());

        form.setMedicationName(0, QStringLiteral("Spasfon")); // fixing the line clears it
        QVERIFY(line(form, 0, ConsultationLinesModel::ErrorRole).toString().isEmpty());
        QVERIFY(!form.errors().contains(QStringLiteral("lines")));
        QVERIFY(form.save());
    }

    void rejectsIncompleteDate()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setProperty("date", QStringLiteral("DD/12/2026"));
        QVERIFY(!form.save());
        QVERIFY(form.errors().contains(QStringLiteral("date")));
    }

    void discardsAndRemovesLines()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setMedicationName(0, QStringLiteral("Spasfon"));
        form.addLine();
        form.removeLine(0);
        QCOMPARE(form.lines()->rowCount(), 1);
        form.discard();
        QVERIFY(!form.modified());
        QCOMPARE(form.lines()->rowCount(), 1); // a new consultation keeps its empty line
    }

    void blankTextIsNotAChange()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setProperty("symptoms", QStringLiteral("\n"));
        form.setProperty("diseases", QStringLiteral("  "));
        form.setMedicationName(0, QStringLiteral(" "));
        QVERIFY(!form.modified());
    }

    void missingConsultationDoesNotLoad()
    {
        ConsultationFormController form;
        QVERIFY(!form.load(QUuid::createUuidV7().toString()));
        QVERIFY(form.patientId().isEmpty());
    }

    void announcesNewMedicationsOnly()
    {
        QSignalSpy medicationsChanged(m_env->services.get(), &AppServices::medicationsChanged);
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setMedicationName(0, QStringLiteral("Spasfon"));
        QVERIFY(form.save());
        QCOMPARE(medicationsChanged.count(), 1); // Spasfon was added

        form.startNew(m_patientId);
        form.setMedicationName(0, QStringLiteral("spasfon"));
        QVERIFY(form.save());
        QCOMPARE(medicationsChanged.count(), 1); // nothing new
    }

    void renewsTheLatestPrescription()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        QVERIFY(form.renewableDate().isEmpty()); // the first consultation

        form.setProperty("date", QStringLiteral("03/02/2020"));
        form.setMedicationName(0, QStringLiteral("Glucophage 850 mg"));
        form.setQuantity(0, QStringLiteral("1 matin et soir"));
        form.addLine();
        form.setMedicationName(1, QStringLiteral("Amlor 5 mg"));
        QVERIFY(form.save());
        QVERIFY(form.renewableDate().isEmpty()); // saved: nothing to renew into

        // A later consultation without medications is passed over.
        form.startNew(m_patientId);
        form.setProperty("date", QStringLiteral("04/02/2020"));
        form.setProperty("symptoms", QStringLiteral("Contrôle"));
        QVERIFY(form.save());

        form.startNew(m_patientId);
        QCOMPARE(form.renewableDate(), QStringLiteral("03/02/2020"));
        QVERIFY(!form.modified());
        form.renew();
        QVERIFY(form.modified());
        QCOMPARE(form.lines()->rowCount(), 2);
        QCOMPARE(line(form, 0, ConsultationLinesModel::MedicationNameRole).toString(),
                 QStringLiteral("Glucophage 850 mg"));
        QCOMPARE(line(form, 0, ConsultationLinesModel::QuantityRole).toString(),
                 QStringLiteral("1 matin et soir"));
        QVERIFY(line(form, 1, ConsultationLinesModel::KnownRole).toBool());
        QVERIFY(form.save());

        // The earlier consultation is not changed by it.
        const auto all =
            m_env->services->consultations().listForPatient(QUuid::fromString(m_patientId));
        QCOMPARE(all.size(), std::size_t(3));
        QCOMPARE(all.front().lines, all.back().lines);
        QVERIFY(all.front().id != all.back().id);
    }

    void removes()
    {
        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setProperty("diseases", QStringLiteral("Grippe"));
        QVERIFY(form.save());
        QSignalSpy removed(&form, &ConsultationFormController::removed);
        QVERIFY(form.remove());
        QCOMPARE(removed.count(), 1);
        QVERIFY(m_env->services->consultations()
                    .listForPatient(QUuid::fromString(m_patientId))
                    .empty());
    }

    void listShowsThePatientsConsultations()
    {
        ConsultationListModel model;
        QAbstractItemModelTester tester(&model);
        model.setPatientId(m_patientId);
        QCOMPARE(model.count(), 0);

        ConsultationFormController form;
        form.startNew(m_patientId);
        form.setProperty("diseases", QStringLiteral("Grippe\nsaisonnière"));
        form.setMedicationName(0, QStringLiteral("Spasfon"));
        form.addLine();
        form.setMedicationName(1, QStringLiteral("Smecta"));
        QVERIFY(form.save());

        QCOMPARE(model.count(), 1);
        const QModelIndex first = model.index(0);
        QCOMPARE(first.data(ConsultationListModel::DateRole).toString(),
                 QDate::currentDate().toString(u"dd/MM/yyyy"));
        QCOMPARE(first.data(ConsultationListModel::DiseasesRole).toString(),
                 QStringLiteral("Grippe saisonnière"));
        QCOMPARE(first.data(ConsultationListModel::MedicationsRole).toString(),
                 QStringLiteral("Spasfon, Smecta"));

        // A medication renamed elsewhere shows its new name.
        MedicationFormController medication;
        medication.load(
            m_env->services->medications().findByName(QStringLiteral("Smecta"))->id.toString());
        medication.setProperty("name", QStringLiteral("Smecta 3 g"));
        QVERIFY(medication.save());
        QCOMPARE(model.index(0).data(ConsultationListModel::MedicationsRole).toString(),
                 QStringLiteral("Spasfon, Smecta 3 g"));

        // ... and one given at a consultation cannot be deleted.
        QVERIFY(!medication.remove());
        QVERIFY(medication.errors().contains(QStringLiteral("form")));
    }
};

QTEST_MAIN(TestConsultationForm)
#include "tst_consultation_form.moc"
