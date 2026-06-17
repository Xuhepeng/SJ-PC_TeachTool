#include "ui/app_theme.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>

namespace
{
QString buildStyleSheet()
{
    return QStringLiteral(R"(
QMainWindow, QWidget {
    background-color: #07101a;
    color: #dbeeff;
    font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif;
    font-size: 10pt;
}

QMainWindow {
    background-color: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 #06111c,
        stop: 0.4 #08131f,
        stop: 1 #0d2030
    );
}

QToolBar {
    background: rgba(4, 13, 22, 0.94);
    border: none;
    border-bottom: 1px solid rgba(66, 153, 210, 0.24);
    spacing: 0px;
    padding: 8px 10px;
}

QStatusBar {
    background: rgba(4, 14, 24, 0.95);
    color: #8ecfff;
    border-top: 1px solid rgba(67, 165, 255, 0.28);
}

QTabWidget::pane {
    border: 1px solid rgba(57, 118, 170, 0.44);
    border-radius: 14px;
    top: -1px;
    background: rgba(7, 18, 30, 0.84);
}

QTabBar::tab {
    background: transparent;
    color: #8aafca;
    border: 1px solid transparent;
    border-top-left-radius: 10px;
    border-top-right-radius: 10px;
    padding: 10px 14px;
    margin-right: 4px;
}

QTabBar::tab:hover {
    color: #d8f4ff;
    background: rgba(17, 46, 71, 0.62);
}

QTabBar::tab:selected {
    color: #e9fbff;
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 rgba(17, 92, 141, 0.88),
        stop: 1 rgba(31, 134, 182, 0.80)
    );
    border-color: rgba(110, 209, 248, 0.38);
}

QGroupBox {
    background: rgba(8, 21, 34, 0.74);
    border: 1px solid rgba(51, 105, 153, 0.46);
    border-radius: 14px;
    margin-top: 13px;
    padding: 16px 12px 12px 12px;
}

QGroupBox::title {
    subcontrol-origin: margin;
    left: 14px;
    padding: 0 8px;
    color: #79dfff;
    font-weight: 600;
    background: rgba(8, 21, 34, 0.82);
}

QPushButton {
    min-height: 28px;
    padding: 6px 12px;
    border-radius: 9px;
    border: 1px solid rgba(78, 153, 204, 0.42);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(18, 43, 64, 0.92),
        stop: 1 rgba(10, 27, 42, 0.95)
    );
    color: #dcf5ff;
    font-weight: 600;
}

QPushButton:hover {
    border-color: rgba(118, 219, 255, 0.72);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(20, 61, 89, 0.98),
        stop: 1 rgba(12, 37, 59, 0.98)
    );
}

QPushButton:pressed {
    padding-top: 7px;
    background: rgba(8, 21, 34, 1.0);
}

QPushButton#accentButton {
    border-color: rgba(104, 219, 255, 0.72);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 rgba(18, 108, 158, 0.94),
        stop: 1 rgba(29, 152, 203, 0.88)
    );
    color: #f5fdff;
}

QPushButton#dangerButton {
    border-color: rgba(255, 152, 120, 0.95);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 0,
        stop: 0 rgba(140, 32, 32, 0.98),
        stop: 1 rgba(210, 75, 40, 0.98)
    );
    color: white;
    font-weight: 700;
    letter-spacing: 0.5px;
}

QPushButton#dangerButton:hover {
    border-color: rgba(255, 193, 168, 1.0);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 0,
        stop: 0 rgba(166, 38, 38, 1.0),
        stop: 1 rgba(233, 98, 57, 1.0)
    );
}

QLabel#connectionChip {
    border-radius: 11px;
    padding: 5px 12px;
    min-width: 148px;
    font-weight: 700;
    background: rgba(13, 29, 42, 0.95);
    border: 1px solid rgba(84, 124, 157, 0.50);
}

QLabel#connectionChip[connectionState="connected"] {
    color: #7dffcd;
    border-color: rgba(81, 255, 191, 0.55);
    background: rgba(7, 47, 41, 0.92);
}

QLabel#connectionChip[connectionState="disconnected"] {
    color: #ffd0bb;
    border-color: rgba(255, 157, 120, 0.52);
    background: rgba(53, 24, 22, 0.92);
}

QLineEdit, QComboBox, QTextEdit, QTableWidget, QAbstractScrollArea {
    background: rgba(8, 19, 31, 0.96);
    color: #e4f6ff;
    border: 1px solid rgba(57, 125, 179, 0.55);
    border-radius: 9px;
    selection-background-color: rgba(32, 156, 211, 0.55);
    selection-color: #f6fdff;
}

QTextEdit {
    font-family: "Cascadia Mono", "Consolas", "Microsoft YaHei UI";
}

QLineEdit, QComboBox {
    min-height: 28px;
    padding: 0 10px;
}

QComboBox::drop-down {
    width: 26px;
    border: none;
    background: transparent;
}

QComboBox QAbstractItemView {
    padding: 4px;
}

QTableWidget {
    gridline-color: rgba(65, 128, 178, 0.28);
    alternate-background-color: rgba(14, 31, 49, 0.94);
}

QHeaderView::section {
    background: rgba(13, 45, 69, 0.98);
    color: #a8deff;
    border: none;
    border-right: 1px solid rgba(86, 170, 230, 0.20);
    border-bottom: 1px solid rgba(86, 170, 230, 0.32);
    padding: 8px 10px;
    font-weight: 700;
}

QTableCornerButton::section {
    background: rgba(13, 45, 69, 0.98);
    border: none;
    border-right: 1px solid rgba(86, 170, 230, 0.20);
    border-bottom: 1px solid rgba(86, 170, 230, 0.32);
}

QCheckBox {
    spacing: 6px;
}

QCheckBox::indicator {
    width: 16px;
    height: 16px;
    border-radius: 4px;
    border: 1px solid rgba(86, 170, 230, 0.60);
    background: rgba(8, 18, 28, 0.96);
}

QCheckBox::indicator:checked {
    background: rgba(34, 205, 255, 0.92);
    border-color: rgba(150, 243, 255, 0.95);
}

QSplitter::handle {
    background: rgba(27, 61, 92, 0.92);
}

QWidget#topBarPanel {
    background: rgba(6, 17, 28, 0.80);
    border: 1px solid rgba(62, 122, 170, 0.18);
    border-radius: 14px;
}

QLabel#toolbarLabel {
    color: #f1fbff;
    font-weight: 600;
}

QScrollBar:vertical {
    background: rgba(8, 18, 28, 0.72);
    width: 12px;
    margin: 4px 0 4px 0;
    border-radius: 6px;
}

QScrollBar::handle:vertical {
    background: rgba(58, 136, 196, 0.82);
    min-height: 28px;
    border-radius: 6px;
}

QScrollBar::handle:vertical:hover {
    background: rgba(98, 206, 255, 0.90);
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical,
QScrollBar:horizontal, QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
    border: none;
}
)");
}
}

namespace AppTheme
{
void apply(QApplication &app)
{
    app.setStyle(QStringLiteral("Fusion"));

    QFont uiFont(QStringLiteral("Microsoft YaHei UI"), 10);
    uiFont.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(uiFont);

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#07111d")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#dcefff")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#091522")));
    palette.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#102233")));
    palette.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#091522")));
    palette.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#dcefff")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#dcefff")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#102335")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#dcefff")));
    palette.setColor(QPalette::BrightText, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#1aaee5")));
    palette.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#f7fdff")));
    palette.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#6c8da7")));
    app.setPalette(palette);

    app.setStyleSheet(buildStyleSheet());
}
}
