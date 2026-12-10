#include "core/text/SearchNormalizer.h"

namespace cabinet::core {

namespace {

constexpr char16_t kTatweel = u'ـ';
constexpr char16_t kAlefWasla = u'ٱ';
constexpr char16_t kAlef = u'ا';
constexpr char16_t kTaMarbuta = u'ة';
constexpr char16_t kHa = u'ه';
constexpr char16_t kAlefMaksura = u'ى';
constexpr char16_t kYa = u'ي';
constexpr char16_t kArabicIndicZero = u'٠';
constexpr char16_t kArabicIndicNine = u'٩';
constexpr char16_t kExtendedArabicIndicZero = u'۰';
constexpr char16_t kExtendedArabicIndicNine = u'۹';

// Latin letters with a stroke or without a dot have no canonical decomposition.
QChar latinBase(char16_t c)
{
    switch (c) {
    case u'ı':
        return QChar(u'i');
    case u'Ł':
        return QChar(u'L');
    case u'ł':
        return QChar(u'l');
    case u'Ø':
        return QChar(u'O');
    case u'ø':
        return QChar(u'o');
    case u'Đ':
        return QChar(u'D');
    case u'đ':
        return QChar(u'd');
    case u'Ħ':
        return QChar(u'H');
    case u'ħ':
        return QChar(u'h');
    default:
        return {};
    }
}

} // namespace

QString normalizeForSearch(QStringView text)
{
    // Canonical decomposition splits accented Latin letters (é -> e + ◌́) and Arabic
    // hamza/madda letters (أ -> ا + ◌ٔ, آ -> ا + ◌ٓ, ؤ -> و + ◌ٔ, ئ -> ي + ◌ٔ) into a base letter
    // and a combining mark; dropping non-spacing marks then removes accents, hamza,
    // madda and tashkeel in one pass.
    const QString decomposed = text.toString().normalized(QString::NormalizationForm_D);

    QString result;
    result.reserve(decomposed.size());
    for (const QChar ch : decomposed) {
        if (ch.category() == QChar::Mark_NonSpacing) {
            continue;
        }
        const char16_t c = ch.unicode();
        if (c == kTatweel) {
            continue;
        }
        if (c == kAlefWasla) {
            result += QChar(kAlef);
        } else if (c == kTaMarbuta) {
            result += QChar(kHa);
        } else if (c == kAlefMaksura) {
            result += QChar(kYa);
        } else if (c >= kArabicIndicZero && c <= kArabicIndicNine) {
            result += QChar(u'0' + (c - kArabicIndicZero));
        } else if (c >= kExtendedArabicIndicZero && c <= kExtendedArabicIndicNine) {
            result += QChar(u'0' + (c - kExtendedArabicIndicZero));
        } else if (const QChar base = latinBase(c); !base.isNull()) {
            result += base;
        } else {
            result += ch;
        }
    }
    return result.toCaseFolded().simplified();
}

QString initialOf(QStringView searchText)
{
    if (searchText.isEmpty() || !searchText.front().isLetter()) {
        return QStringLiteral("#");
    }
    return QString(searchText.front().toUpper());
}

} // namespace cabinet::core
