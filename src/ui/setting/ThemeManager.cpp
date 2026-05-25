#include <QStyle>
#include <QApplication>
#include <QFile>
#include <QPalette>
#include <QStyleFactory>

#include "include/ui/setting/ThemeManager.hpp"
#include "iostream"

ThemeManager *themeManager = new ThemeManager;

extern QString ReadFileText(const QString &path);

static QPalette throneBuildLightPalette() {
    QPalette p;
    p.setColor(QPalette::Window, QColor(0xF5, 0xF5, 0xF7));
    p.setColor(QPalette::WindowText, QColor(0x1c, 0x1c, 0x1e));
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, QColor(0xF2, 0xF2, 0xF7));
    p.setColor(QPalette::Text, QColor(0x1c, 0x1c, 0x1e));
    p.setColor(QPalette::PlaceholderText, QColor(0x8e, 0x8e, 0x93));
    p.setColor(QPalette::Button, QColor(0xEF, 0xEF, 0xF4));
    p.setColor(QPalette::ButtonText, QColor(0x1c, 0x1c, 0x1e));
    p.setColor(QPalette::ToolTipBase, Qt::white);
    p.setColor(QPalette::ToolTipText, QColor(0x1c, 0x1c, 0x1e));
    p.setColor(QPalette::Highlight, QColor(0x00, 0x7a, 0xff));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Mid, QColor(0xC7, 0xC7, 0xCC));
    p.setColor(QPalette::Midlight, QColor(0xE5, 0xE5, 0xEA));
    p.setColor(QPalette::Light, Qt::white);
    p.setColor(QPalette::Dark, QColor(0x60, 0x60, 0x67));
    p.setColor(QPalette::Shadow, QColor(0x00, 0x00, 0x00, 30));
    p.setColor(QPalette::Link, QColor(0x00, 0x7a, 0xff));
    return p;
}

void ThemeManager::ApplyTheme(const QString &theme, bool force) {
    if (this->system_style_name.isEmpty()) {
        this->system_style_name = qApp->style()->name();
    }

    if (this->current_theme == theme && !force) {
        return;
    }

    auto lowerTheme = theme.toLower();
    if (lowerTheme == "system") {
        qApp->setStyleSheet("");
        qApp->setStyle(system_style_name);
        qApp->setPalette(qApp->style()->standardPalette());
    } else if (lowerTheme == "light") {
        if (auto* s = QStyleFactory::create("Fusion")) {
            qApp->setStyle(s);
        }
        qApp->setStyleSheet("");
        qApp->setPalette(throneBuildLightPalette());
    } else if (lowerTheme == "qdarkstyle") {
        QFile f(":qdarkstyle/dark/darkstyle.qss");
        f.open(QFile::ReadOnly | QFile::Text);
        QTextStream ts(&f);
        qApp->setStyleSheet(ts.readAll());
    } else {
        qApp->setStyleSheet("");
        qApp->setStyle(theme);
    }

    current_theme = theme;

    emit themeChanged(theme);
}
