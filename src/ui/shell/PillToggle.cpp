#include "include/ui/shell/PillToggle.h"

PillToggle::PillToggle(const QString& text, QWidget* parent) : QPushButton(text, parent) {
    setObjectName("PillToggle");
    setCheckable(true);
    setFlat(true);
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(28);
    setStyleSheet(
        "QPushButton#PillToggle {"
        "  border: 1px solid rgba(0,0,0,0.18);"
        "  border-radius: 14px;"
        "  padding: 4px 14px;"
        "  background: palette(button);"
        "  color: palette(button-text);"
        "}"
        "QPushButton#PillToggle:hover {"
        "  border-color: rgba(0,0,0,0.32);"
        "}"
        "QPushButton#PillToggle:checked {"
        "  background: #34c759;"
        "  color: white;"
        "  border-color: #2ca94c;"
        "}"
        "QPushButton#PillToggle:checked:hover {"
        "  background: #2cb84e;"
        "}"
    );
}
