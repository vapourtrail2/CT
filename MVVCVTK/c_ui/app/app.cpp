#include "c_ui/app/app.h"
#include "c_ui/MainWindow.h"
#include <QApplication>
#include <QCoreApplication>
#include <QFontDatabase>
#include <QLoggingCategory>
#include <QLocale>
#include <QPalette>
#include <QStyleFactory>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h> 
#include <Windows.h>
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

App::App() = default;

int App::run(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);// 支持 125%、150%、175% 等非整数缩放
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QLocale::setDefault(QLocale::c());
    QApplication qtApp(argc, argv);
    applyGlobalStyle();

    CTViewer mainWindow;
    HWND hwnd = reinterpret_cast<HWND>(mainWindow.winId());

    // 标题栏背景颜色
    COLORREF titleColor = RGB(32, 32, 32);
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR,
        &titleColor, sizeof(titleColor));

    // 标题栏文字颜色
    COLORREF textColor = RGB(245, 245, 245);
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR,
        &textColor, sizeof(textColor));

    mainWindow.showMaximized();

    const int exitCode = qtApp.exec();
    return exitCode;
}

void App::applyGlobalStyle() const
{
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    // 配色表
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(30, 30, 30));
    palette.setColor(QPalette::WindowText, QColor(220, 220, 220));
    palette.setColor(QPalette::Base, QColor(25, 25, 25));
    palette.setColor(QPalette::AlternateBase, QColor(45, 45, 45));
    palette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
    palette.setColor(QPalette::ToolTipText, QColor(30, 30, 30));
    palette.setColor(QPalette::Text, QColor(220, 220, 220));
    palette.setColor(QPalette::Button, QColor(45, 45, 45));
    palette.setColor(QPalette::ButtonText, QColor(220, 220, 220));
    palette.setColor(QPalette::BrightText, QColor(255, 0, 0));
    palette.setColor(QPalette::Highlight, QColor(66, 133, 244));
    palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    QApplication::setPalette(palette);

    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/SourceHanSansCN-Regular.otf"));
    }
