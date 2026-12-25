#include "PracticeController.h"

#include "AppServices.h"

#include <QImage>

#include <utility>

namespace notamed::app {

namespace {

constexpr int kSaveDelayMs = 500; // after the last keystroke

} // namespace

PracticeController::PracticeController(QObject* parent)
    : QObject(parent)
{
    try {
        m_practice = AppServices::instance()->practice().get();
        m_loaded = true;
    } catch (const data::DataError& e) {
        qWarning("Cannot read the practice's details: %s", e.what());
        m_error = tr("The details could not be read. Close NotaMed and open it again.");
    }
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(kSaveDelayMs);
    connect(&m_saveTimer, &QTimer::timeout, this, &PracticeController::save);
}

PracticeController::~PracticeController()
{
    save();
}

void PracticeController::setDoctorName(const QString& value)
{
    set(&core::Practice::doctorName, value);
}

void PracticeController::setSpecialty(const QString& value)
{
    set(&core::Practice::specialty, value);
}

void PracticeController::setOrderNumber(const QString& value)
{
    set(&core::Practice::orderNumber, value);
}

void PracticeController::setAddress(const QString& value)
{
    set(&core::Practice::address, value);
}

void PracticeController::setPhone(const QString& value)
{
    set(&core::Practice::phone, value);
}

void PracticeController::setPreprintedPaper(bool value)
{
    set(&core::Practice::preprintedPaper, value);
}

void PracticeController::setHeaderSpaceMm(int value)
{
    set(&core::Practice::headerSpaceMm, value);
}

void PracticeController::setFooterSpaceMm(int value)
{
    set(&core::Practice::footerSpaceMm, value);
}

void PracticeController::setPrintDate(bool value)
{
    set(&core::Practice::printDate, value);
}

void PracticeController::setPrintTitle(bool value)
{
    set(&core::Practice::printTitle, value);
}

void PracticeController::setTextColor(const QString& value)
{
    set(&core::Practice::textColor, value);
}

bool PracticeController::save()
{
    m_saveTimer.stop();
    if (!m_loaded) {
        return false; // saving would replace the stored details with blanks
    }
    if (!m_pending) {
        return true;
    }
    QString error;
    try {
        // Stored normalized, but the fields keep what is typed (a trailing space included).
        AppServices::instance()->practice().save(m_practice);
    } catch (const data::DataError& e) {
        qWarning("Cannot save the practice's details: %s", e.what());
        error = tr("The details could not be saved.");
    }
    m_pending = !error.isEmpty(); // tried again with the next change, or on leaving
    if (error != m_error) {
        m_error = std::move(error);
        emit errorChanged();
    }
    return m_error.isEmpty();
}

QUrl PracticeController::logo() const
{
    if (m_practice.logoFile.isEmpty()) {
        return {};
    }
    return QUrl::fromLocalFile(AppServices::instance()->images().pathOf(m_practice.logoFile));
}

bool PracticeController::chooseLogo(const QUrl& file)
{
    if (!m_loaded) {
        return false;
    }
    const QString path = file.toLocalFile();
    if (QImage(path).isNull()) {
        setLogoError(tr("This file is not an image: choose a PNG or JPEG file."));
        return false;
    }
    QString copy;
    try {
        copy = AppServices::instance()->images().add(path);
    } catch (const data::FileStoreError& e) {
        qWarning("Cannot copy the logo: %s", e.what());
        switch (e.reason()) {
        case data::FileStoreError::Reason::UnsupportedType:
            setLogoError(tr("Choose a PNG or JPEG image."));
            break;
        case data::FileStoreError::Reason::TooLarge:
            setLogoError(tr("This image is too large: 10 MB at most."));
            break;
        case data::FileStoreError::Reason::Unreadable:
        case data::FileStoreError::Reason::CannotWrite:
            setLogoError(tr("The image could not be copied."));
            break;
        }
        return false;
    }
    return replaceLogo(copy);
}

void PracticeController::removeLogo()
{
    replaceLogo({});
}

bool PracticeController::replaceLogo(const QString& fileName)
{
    const QString previous = m_practice.logoFile;
    m_practice.logoFile = fileName;
    m_pending = true;
    const bool saved = save();
    // Keep the copy the database names; delete the other.
    AppServices::instance()->images().remove(saved ? previous : fileName);
    if (!saved) {
        m_practice.logoFile = previous;
    }
    setLogoError({});
    emit changed();
    return saved;
}

void PracticeController::setLogoError(const QString& error)
{
    if (error != m_logoError) {
        m_logoError = error;
        emit logoErrorChanged();
    }
}

template <typename T>
void PracticeController::set(T core::Practice::* field, const T& value)
{
    if (m_practice.*field == value) {
        return;
    }
    m_practice.*field = value;
    m_pending = true;
    emit changed();
    m_saveTimer.start();
}

} // namespace notamed::app
