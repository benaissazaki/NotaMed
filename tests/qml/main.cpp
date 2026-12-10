#include <QGuiApplication>
#include <QObject>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QtQml/qqmlextensionplugin.h>
#include <QtQuickTest>

// QML modules are static libraries: import their plugins explicitly.
Q_IMPORT_QML_PLUGIN(Cabinet_ThemePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_StylePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_ComponentsPlugin)

// Exposed to tests as `testHelper` for application-level state QML cannot change.
class TestHelper : public QObject
{
    Q_OBJECT

public:
    Q_INVOKABLE void setRightToLeft(bool rightToLeft)
    {
        QGuiApplication::setLayoutDirection(rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
    }
};

class Setup : public QObject
{
    Q_OBJECT

public slots:
    void applicationAvailable() { QQuickStyle::setStyle(QStringLiteral("Cabinet.Style")); }

    void qmlEngineAvailable(QQmlEngine* engine)
    {
        engine->rootContext()->setContextProperty(QStringLiteral("testHelper"), &m_helper);
    }

private:
    TestHelper m_helper;
};

QUICK_TEST_MAIN_WITH_SETUP(qml, Setup)

#include "main.moc"
