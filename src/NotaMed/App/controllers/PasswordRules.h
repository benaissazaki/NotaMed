#pragma once

#include <QCoreApplication>
#include <QString>

namespace notamed::app {

// What a new password must be.
class PasswordRules
{
    Q_DECLARE_TR_FUNCTIONS(notamed::app::PasswordRules)

public:
    static constexpr int kMinimumLength = 8;

    // Why `password`, typed again as `repeated`, cannot be used; "" when it can.
    [[nodiscard]] static QString problem(const QString& password, const QString& repeated)
    {
        if (password.size() < kMinimumLength) {
            return tr("The password needs at least %1 characters.").arg(kMinimumLength);
        }
        if (password != repeated) {
            return tr("The two passwords are not the same.");
        }
        return {};
    }
};

} // namespace notamed::app
