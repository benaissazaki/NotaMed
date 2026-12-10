#include "core/money/DecimalInput.h"

#include <QRegularExpression>

namespace cabinet::core {

namespace {

// Large enough for any amount or quantity the application accepts, small enough that
// scaling never overflows.
constexpr int kMaxIntegerDigits = 13;

qint64 powerOfTen(int exponent)
{
    qint64 result = 1;
    for (int i = 0; i < exponent; ++i) {
        result *= 10;
    }
    return result;
}

} // namespace

std::optional<qint64> parseDecimal(const QString& text, int decimals)
{
    QString compact = text;
    compact.remove(QRegularExpression(QStringLiteral("[\\s\\x{00A0}\\x{202F}]")));
    compact.replace(u',', u'.');

    static const QRegularExpression pattern(QStringLiteral("^(\\d+)(?:\\.(\\d*))?$"));
    const QRegularExpressionMatch match = pattern.match(compact);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    QString integerPart = match.captured(1);
    QString fraction = match.captured(2);
    while (integerPart.size() > 1 && integerPart.front() == u'0') {
        integerPart.remove(0, 1);
    }
    if (integerPart.size() > kMaxIntegerDigits || fraction.size() > decimals) {
        return std::nullopt;
    }
    fraction = fraction.leftJustified(decimals, u'0');
    return (integerPart.toLongLong() * powerOfTen(decimals)) +
           (decimals > 0 ? fraction.toLongLong() : 0);
}

QString formatDecimal(qint64 value, int decimals)
{
    const qint64 scale = powerOfTen(decimals);
    const bool negative = value < 0;
    const qint64 magnitude = negative ? -value : value;
    QString text = QString::number(magnitude / scale);
    QString fraction = QString::number(magnitude % scale).rightJustified(decimals, u'0');
    while (fraction.endsWith(u'0')) {
        fraction.chop(1);
    }
    if (!fraction.isEmpty()) {
        text += u',' + fraction;
    }
    return negative ? u'-' + text : text;
}

} // namespace cabinet::core
