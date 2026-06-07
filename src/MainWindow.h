#pragma once

#include <QList>
#include <QMainWindow>
#include <QVector>

#include "DuplicateDetector.h" // ImageInfo, DuplicateGroup, ScanStats, DetectionMode

class ImageScanner;

class QThread;
class QLayout;
class QPixmap;

class QCheckBox;
class QComboBox;
class QFrame;
class QLabel;
class QProgressBar;
class QPushButton;
class QScrollArea;
class QSlider;
class QVBoxLayout;
class QWidget;

// ---------------------------------------------------------------------------
// MainWindow
// ---------------------------------------------------------------------------
// The whole user interface. It owns a background ImageScanner (on its own
// QThread) and never performs file I/O or decoding on the GUI thread. Once a
// scan has produced the in-memory ImageInfo list, changing the detection mode
// or the similarity threshold only re-groups that cached data, so the controls
// feel instant.
// ---------------------------------------------------------------------------
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSelectFolder();
    void onStartScan();
    void onCancel();
    void onModeChanged(int index);

    void onProgress(int current, int total, const QString& currentFile);
    void onStatus(const QString& message);
    void onScanFinished(const QVector<ImageInfo>& images, int totalFound, int unreadable);

    void onMoveSelected();

private:
    // --- UI construction ---
    void buildUi();
    QFrame*  buildHeader();
    QFrame*  buildControlsCard();
    QFrame*  buildProgressArea();
    QWidget* buildSummaryRow();
    QWidget* buildResultsArea();
    QFrame*  buildActionBar();
    void connectSignals();
    void setupScannerThread();

    // --- Results rendering ---
    void regroup();
    void rebuildResults();
    QFrame*  buildGroupCard(const DuplicateGroup& group, int number);
    QWidget* buildThumbnail(const ImageInfo& info, bool isBest);
    void updateSummary(const ScanStats& stats);
    void clearLayout(QLayout* layout);

    // --- Helpers ---
    void setScanningState(bool scanning);
    void setAllChecks(bool checked);
    void refreshActionButtons();
    void updateThresholdLabel(int value);
    DetectionMode currentMode() const;
    QPixmap loadThumbnail(const QString& path, int size) const;

    // --- Background worker ---
    QThread*      m_thread  = nullptr;
    ImageScanner* m_scanner = nullptr;

    // --- State ---
    QString                 m_rootFolder;
    QVector<ImageInfo>      m_scannedImages;
    QVector<DuplicateGroup> m_groups;
    int  m_totalFound      = 0;
    int  m_unreadable      = 0;
    bool m_scanning        = false;
    bool m_cancelRequested = false;

    // --- Widgets ---
    QLabel*      m_pathLabel      = nullptr;
    QCheckBox*   m_subfolderCheck = nullptr;
    QComboBox*   m_modeCombo      = nullptr;
    QSlider*     m_thresholdSlider = nullptr;
    QLabel*      m_thresholdValue = nullptr;
    QPushButton* m_selectFolderBtn = nullptr;
    QPushButton* m_scanBtn        = nullptr;
    QPushButton* m_cancelBtn      = nullptr;

    QFrame*       m_progressFrame    = nullptr;
    QProgressBar* m_progressBar      = nullptr;
    QLabel*       m_currentFileLabel = nullptr;

    QLabel* m_summaryScanned = nullptr;
    QLabel* m_summaryGroups  = nullptr;
    QLabel* m_summarySpace   = nullptr;

    QScrollArea* m_resultsScroll    = nullptr;
    QWidget*     m_resultsContainer = nullptr;
    QVBoxLayout* m_resultsLayout    = nullptr;

    QPushButton* m_moveBtn        = nullptr;
    QPushButton* m_selectAllBtn   = nullptr;
    QPushButton* m_deselectAllBtn = nullptr;
    QLabel*      m_statusLabel    = nullptr;

    QList<QCheckBox*> m_moveChecks; // one per non-best photo, populated on rebuild
};
