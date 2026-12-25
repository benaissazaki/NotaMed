#pragma once

#include "core/domain/Practice.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace notamed::app {

// The practice's details for prescriptions, as edited in Settings. Saved on their own
// shortly after each change, and when the controller goes away: there is no Save button
// to forget.
class PracticeController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString doctorName READ doctorName WRITE setDoctorName NOTIFY changed FINAL)
    Q_PROPERTY(QString specialty READ specialty WRITE setSpecialty NOTIFY changed FINAL)
    Q_PROPERTY(QString orderNumber READ orderNumber WRITE setOrderNumber NOTIFY changed FINAL)
    Q_PROPERTY(QString address READ address WRITE setAddress NOTIFY changed FINAL)
    Q_PROPERTY(QString phone READ phone WRITE setPhone NOTIFY changed FINAL)
    Q_PROPERTY(
        bool preprintedPaper READ preprintedPaper WRITE setPreprintedPaper NOTIFY changed FINAL)
    Q_PROPERTY(bool printDate READ printDate WRITE setPrintDate NOTIFY changed FINAL)
    Q_PROPERTY(bool printTitle READ printTitle WRITE setPrintTitle NOTIFY changed FINAL)
    Q_PROPERTY(int headerSpaceMm READ headerSpaceMm WRITE setHeaderSpaceMm NOTIFY changed FINAL)
    Q_PROPERTY(int maxHeaderSpaceMm READ maxHeaderSpaceMm CONSTANT FINAL)
    Q_PROPERTY(int footerSpaceMm READ footerSpaceMm WRITE setFooterSpaceMm NOTIFY changed FINAL)
    Q_PROPERTY(int maxFooterSpaceMm READ maxFooterSpaceMm CONSTANT FINAL)
    // Of the text printed, as "#rrggbb".
    Q_PROPERTY(QString textColor READ textColor WRITE setTextColor NOTIFY changed FINAL)
    // The logo's copy, to show; empty for none.
    Q_PROPERTY(QUrl logo READ logo NOTIFY changed FINAL)
    // "" unless the last image chosen could not be used.
    Q_PROPERTY(QString logoError READ logoError NOTIFY logoErrorChanged FINAL)
    // "" unless the last save failed.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged FINAL)

public:
    explicit PracticeController(QObject* parent = nullptr);
    ~PracticeController() override;
    PracticeController(const PracticeController&) = delete;
    PracticeController& operator=(const PracticeController&) = delete;
    PracticeController(PracticeController&&) = delete;
    PracticeController& operator=(PracticeController&&) = delete;

    [[nodiscard]] QString doctorName() const { return m_practice.doctorName; }
    [[nodiscard]] QString specialty() const { return m_practice.specialty; }
    [[nodiscard]] QString orderNumber() const { return m_practice.orderNumber; }
    [[nodiscard]] QString address() const { return m_practice.address; }
    [[nodiscard]] QString phone() const { return m_practice.phone; }
    [[nodiscard]] bool preprintedPaper() const { return m_practice.preprintedPaper; }
    [[nodiscard]] bool printDate() const { return m_practice.printDate; }
    [[nodiscard]] bool printTitle() const { return m_practice.printTitle; }
    [[nodiscard]] int headerSpaceMm() const { return m_practice.headerSpaceMm; }
    [[nodiscard]] static int maxHeaderSpaceMm() { return core::kMaxHeaderSpaceMm; }
    [[nodiscard]] int footerSpaceMm() const { return m_practice.footerSpaceMm; }
    [[nodiscard]] static int maxFooterSpaceMm() { return core::kMaxFooterSpaceMm; }
    [[nodiscard]] QString textColor() const { return m_practice.textColor; }
    [[nodiscard]] QString error() const { return m_error; }
    [[nodiscard]] QUrl logo() const;
    [[nodiscard]] QString logoError() const { return m_logoError; }

    void setDoctorName(const QString& value);
    void setSpecialty(const QString& value);
    void setOrderNumber(const QString& value);
    void setAddress(const QString& value);
    void setPhone(const QString& value);
    void setPreprintedPaper(bool value);
    void setHeaderSpaceMm(int value);
    void setFooterSpaceMm(int value);
    void setPrintDate(bool value);
    void setPrintTitle(bool value);
    void setTextColor(const QString& value);

    // Saves the pending change now, if any. Returns false when it cannot be saved.
    Q_INVOKABLE bool save();
    // Uses a copy of the image `file` (PNG or JPEG) as the logo, in place of the last one.
    // Saved at once. Returns false, with `logoError` set, when the image cannot be used.
    Q_INVOKABLE bool chooseLogo(const QUrl& file);
    Q_INVOKABLE void removeLogo();

signals:
    void changed();
    void errorChanged();
    void logoErrorChanged();

private:
    template <typename T>
    void set(T core::Practice::* field, const T& value);
    // Makes `fileName` (in the images store, "" for none) the logo, and deletes the
    // previous one once saved.
    bool replaceLogo(const QString& fileName);
    void setLogoError(const QString& error);

    core::Practice m_practice;
    bool m_loaded = false;  // read from the database: only then may it be saved over
    bool m_pending = false; // changed since the last save, or the last save failed
    QTimer m_saveTimer;
    QString m_error;
    QString m_logoError;
};

} // namespace notamed::app
