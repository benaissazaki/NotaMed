#include "HiddenInput.h"

#include <QTextStream>

#ifdef Q_OS_WIN
#include <qt_windows.h>

#include <array>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace notamed::import {

#ifdef Q_OS_WIN

QString readHiddenLine()
{
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(input, &mode) == 0) {
        return QTextStream(stdin).readLine(); // not a terminal
    }
    // Read as Unicode: the console's own encoding would lose the accents.
    std::array<wchar_t, 1024> buffer{};
    DWORD length = 0;
    SetConsoleMode(input, (mode | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT) &
                              ~static_cast<DWORD>(ENABLE_ECHO_INPUT));
    const BOOL read =
        ReadConsoleW(input, buffer.data(), static_cast<DWORD>(buffer.size()), &length, nullptr);
    SetConsoleMode(input, mode);
    QString line =
        read != 0 ? QString::fromWCharArray(buffer.data(), static_cast<int>(length)) : QString();
    while (line.endsWith(u'\n') || line.endsWith(u'\r')) {
        line.chop(1);
    }
    return line;
}

#else

QString readHiddenLine()
{
    termios shown{};
    const bool terminal = tcgetattr(STDIN_FILENO, &shown) == 0;
    if (terminal) {
        termios hidden = shown;
        hidden.c_lflag &= ~static_cast<tcflag_t>(ECHO);
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &hidden);
    }
    const QString line = QTextStream(stdin).readLine();
    if (terminal) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &shown);
    }
    return line;
}

#endif

} // namespace notamed::import
