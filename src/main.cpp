#include "DuplicateDetector.h" // ImageInfo (for qRegisterMetaType)
#include "MainWindow.h"

#include <QApplication>
#include <QIcon>
#include <QMetaType>
#include <QStyleFactory>
#include <QVector>

// ---------------------------------------------------------------------------
// Modern dark theme. Kept here as a single stylesheet so the widget code stays
// focused on behaviour rather than appearance.
// ---------------------------------------------------------------------------
static const char* kStyleSheet = R"qss(
* { font-family: "Segoe UI", "Inter", Arial, sans-serif; }

QWidget { background-color: #0E0F13; color: #E6E8EC; font-size: 14px; }
#centralRoot { background-color: #0E0F13; }

QToolTip {
    background-color: #1B1F2A; color: #E6E8EC;
    border: 1px solid #2A2F3C; border-radius: 6px; padding: 6px;
}

/* ---- Header ---- */
#header { background: transparent; }
#appTitle { font-size: 26px; font-weight: 800; color: #FFFFFF; }
#appSubtitle { font-size: 13px; color: #9AA0AB; }

/* ---- Cards ---- */
#card, #summaryCard, #groupCard, #actionBar {
    background-color: #161922;
    border: 1px solid #242833;
    border-radius: 14px;
}
#actionBar { border-radius: 12px; }
#vline { background-color: #242833; }

/* ---- Muted text ---- */
QLabel[role="caption"] { color: #9AA0AB; font-size: 12px; }
#pathLabel { color: #C7CCD6; font-size: 12px; }
#statusLabel { color: #AEB6C2; font-size: 13px; }
#emptyState { color: #8A92A0; font-size: 15px; padding: 48px; }

/* ---- Buttons (base / secondary) ---- */
QPushButton {
    background-color: #232838; color: #E6E8EC;
    border: 1px solid #2E3445; border-radius: 10px; padding: 8px 16px;
}
QPushButton:hover { background-color: #2B3145; }
QPushButton:pressed { background-color: #1F2430; }
QPushButton:disabled { color: #5C6470; background-color: #181B24; border-color: #20242E; }

/* ---- Primary buttons ---- */
#selectFolderBtn, #scanBtn {
    border: none; color: #FFFFFF; font-size: 15px; font-weight: 700; border-radius: 12px;
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #7C5CFF, stop:1 #5B7CFA);
}
#selectFolderBtn:hover, #scanBtn:hover {
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #8C6EFF, stop:1 #6B8CFF);
}
#scanBtn:disabled { background: #20242E; color: #5C6470; }

#cancelBtn {
    border: none; color: #FFFFFF; font-size: 15px; font-weight: 700; border-radius: 12px;
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #FF6B6B, stop:1 #E03131);
}
#cancelBtn:hover {
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #FF8787, stop:1 #F03E3E);
}

#moveBtn {
    border: none; color: #07130D; font-size: 14px; font-weight: 800;
    border-radius: 12px; padding: 10px 18px;
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #20C997, stop:1 #12B886);
}
#moveBtn:hover {
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #38D9A9, stop:1 #20C997);
}
#moveBtn:disabled { background: #1A2A24; color: #4A5A52; }

/* ---- ComboBox ---- */
QComboBox {
    background-color: #1B1F2A; border: 1px solid #2A2F3C; border-radius: 8px;
    padding: 7px 12px; color: #E6E8EC;
}
QComboBox:hover { border-color: #3A4150; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
    background-color: #1B1F2A; border: 1px solid #2A2F3C;
    selection-background-color: #7C5CFF; color: #E6E8EC; outline: none;
}

/* ---- CheckBox ---- */
QCheckBox { spacing: 8px; color: #C7CCD6; }
QCheckBox::indicator {
    width: 18px; height: 18px; border-radius: 5px;
    border: 1px solid #3A4150; background: #1B1F2A;
}
QCheckBox::indicator:hover { border-color: #7C5CFF; }
QCheckBox::indicator:checked { background-color: #7C5CFF; border-color: #7C5CFF; }

/* ---- Slider ---- */
QSlider::groove:horizontal { height: 6px; background: #2A2F3C; border-radius: 3px; }
QSlider::sub-page:horizontal {
    height: 6px; border-radius: 3px;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7C5CFF, stop:1 #5B7CFA);
}
QSlider::sub-page:horizontal:disabled { background: #2A2F3C; }
QSlider::handle:horizontal {
    background: #FFFFFF; width: 16px; height: 16px; margin: -6px 0; border-radius: 8px;
}
QSlider::handle:horizontal:hover { background: #E6E8EC; }
#thresholdValue { color: #C7CCD6; font-size: 12px; font-weight: 600; }

/* ---- ProgressBar ---- */
#progressBar {
    background-color: #1B1F2A; border: 1px solid #2A2F3C; border-radius: 8px;
    height: 18px; text-align: center; color: #E6E8EC; font-size: 11px;
}
#progressBar::chunk {
    border-radius: 7px;
    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7C5CFF, stop:1 #20C997);
}

/* ---- Summary cards ---- */
#summaryValue { font-size: 30px; font-weight: 800; color: #FFFFFF; }
#summaryValueGreen { font-size: 30px; font-weight: 800; color: #2ECC71; }

/* ---- Group cards ---- */
#groupTitle { font-size: 16px; font-weight: 700; color: #FFFFFF; }
#tagExact, #tagSimilar { font-size: 11px; font-weight: 700; border-radius: 8px; padding: 3px 9px; }
#tagExact { color: #FFD8A8; background-color: rgba(255, 146, 43, 0.16); }
#tagSimilar { color: #A5D8FF; background-color: rgba(76, 154, 255, 0.16); }

/* ---- Thumbnails ---- */
#thumbCard { background-color: #1B1F2A; border: 1px solid #2A2F3C; border-radius: 10px; }
#thumbCard[best="true"] { border: 2px solid #2ECC71; background-color: #15241B; }
#thumbImage {
    background-color: #0E0F13; border: 1px solid #242833; border-radius: 8px;
    color: #5C6470; font-size: 11px;
}
#thumbName { color: #E6E8EC; font-size: 12px; font-weight: 600; }
#bestBadge {
    color: #07130D; background-color: #2ECC71; border-radius: 6px;
    padding: 4px 6px; font-size: 11px; font-weight: 800;
}

/* ---- Scroll areas ---- */
QScrollArea { background: transparent; border: none; }
#resultsContainer, #thumbScroll { background: transparent; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #2E3445; border-radius: 5px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #3A4150; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #2E3445; border-radius: 5px; min-width: 30px; }
QScrollBar::handle:horizontal:hover { background: #3A4150; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

/* ---- Dialogs ---- */
QMessageBox { background-color: #161922; }
QMessageBox QLabel { color: #E6E8EC; }
)qss";

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    // ImageInfo travels from the worker thread to the GUI thread inside a
    // QVector through a queued signal, so it must be a registered meta type.
    qRegisterMetaType<QVector<ImageInfo>>("QVector<ImageInfo>");

    app.setApplicationName(QStringLiteral("Duplicate Photo Finder"));
    app.setOrganizationName(QStringLiteral("Portfolio"));
    app.setWindowIcon(QIcon(QStringLiteral(":/app_icon.ico")));
    app.setStyleSheet(QString::fromUtf8(kStyleSheet));

    MainWindow window;
    window.show();

    return app.exec();
}
