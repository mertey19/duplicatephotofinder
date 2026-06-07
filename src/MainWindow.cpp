#include "MainWindow.h"

#include "FileUtils.h"
#include "ImageScanner.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSlider>
#include <QThread>
#include <QVariant>
#include <QVBoxLayout>

#include <algorithm>

namespace {

// Elide a string to fit a pixel width using a given font.
QString elide(const QString& text, const QFont& font, int width,
              Qt::TextElideMode mode = Qt::ElideMiddle)
{
    if (width <= 0)
        width = 200;
    return QFontMetrics(font).elidedText(text, mode, width);
}

QFrame* verticalSeparator()
{
    auto* line = new QFrame;
    line->setObjectName(QStringLiteral("vline"));
    line->setFrameShape(QFrame::NoFrame);
    line->setFixedWidth(1);
    line->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    return line;
}

} // namespace

// ===========================================================================
// Construction / lifetime
// ===========================================================================
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Duplicate Photo Finder"));
    resize(1200, 800);
    setMinimumSize(1000, 660);

    buildUi();
    connectSignals();
    setupScannerThread();
}

MainWindow::~MainWindow()
{
    if (m_scanner)
        m_scanner->requestCancel();
    if (m_thread) {
        m_thread->quit();
        m_thread->wait();
    }
}

void MainWindow::setupScannerThread()
{
    m_thread = new QThread(this);
    m_scanner = new ImageScanner; // no parent: ownership handed to the thread
    m_scanner->moveToThread(m_thread);

    connect(m_thread, &QThread::finished, m_scanner, &QObject::deleteLater);
    connect(m_scanner, &ImageScanner::progress, this, &MainWindow::onProgress);
    connect(m_scanner, &ImageScanner::status, this, &MainWindow::onStatus);
    connect(m_scanner, &ImageScanner::finishedScanning, this, &MainWindow::onScanFinished);

    m_thread->start();
}

// ===========================================================================
// UI construction
// ===========================================================================
void MainWindow::buildUi()
{
    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralRoot"));

    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(14);

    root->addWidget(buildHeader());
    root->addWidget(buildControlsCard());
    root->addWidget(buildProgressArea());
    root->addWidget(buildSummaryRow());
    root->addWidget(buildResultsArea(), 1); // results take the remaining space
    root->addWidget(buildActionBar());

    setCentralWidget(central);
}

QFrame* MainWindow::buildHeader()
{
    auto* header = new QFrame;
    header->setObjectName(QStringLiteral("header"));

    auto* v = new QVBoxLayout(header);
    v->setContentsMargins(4, 0, 4, 0);
    v->setSpacing(2);

    auto* title = new QLabel(QStringLiteral("🔍  Duplicate Photo Finder"));
    title->setObjectName(QStringLiteral("appTitle"));

    auto* subtitle = new QLabel(QStringLiteral(
        "Find exact & visually similar photos, then safely move duplicates to a backup folder."));
    subtitle->setObjectName(QStringLiteral("appSubtitle"));

    v->addWidget(title);
    v->addWidget(subtitle);
    return header;
}

QFrame* MainWindow::buildControlsCard()
{
    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("card"));

    auto* row = new QHBoxLayout(card);
    row->setContentsMargins(18, 16, 18, 16);
    row->setSpacing(18);

    // --- Left: folder selection ---
    auto* left = new QVBoxLayout;
    left->setSpacing(8);

    m_selectFolderBtn = new QPushButton(QStringLiteral("📁  Select Folder"));
    m_selectFolderBtn->setObjectName(QStringLiteral("selectFolderBtn"));
    m_selectFolderBtn->setMinimumSize(210, 56);
    m_selectFolderBtn->setCursor(Qt::PointingHandCursor);
    left->addWidget(m_selectFolderBtn);

    m_pathLabel = new QLabel(QStringLiteral("No folder selected"));
    m_pathLabel->setObjectName(QStringLiteral("pathLabel"));
    left->addWidget(m_pathLabel);
    left->addStretch(1);
    row->addLayout(left);

    row->addWidget(verticalSeparator());

    // --- Middle: detection options ---
    auto* mid = new QVBoxLayout;
    mid->setSpacing(8);

    auto* modeCaption = new QLabel(QStringLiteral("Detection mode"));
    modeCaption->setProperty("role", "caption");
    mid->addWidget(modeCaption);

    m_modeCombo = new QComboBox;
    m_modeCombo->addItem(QStringLiteral("Visually similar (perceptual hash)"),
                         static_cast<int>(DetectionMode::VisualSimilarity));
    m_modeCombo->addItem(QStringLiteral("Exact duplicates (file hash)"),
                         static_cast<int>(DetectionMode::ExactDuplicates));
    m_modeCombo->setMinimumWidth(290);
    m_modeCombo->setCursor(Qt::PointingHandCursor);
    mid->addWidget(m_modeCombo);

    m_subfolderCheck = new QCheckBox(QStringLiteral("Include subfolders"));
    m_subfolderCheck->setChecked(true);
    mid->addWidget(m_subfolderCheck);

    auto* threshRow = new QHBoxLayout;
    threshRow->setSpacing(10);

    auto* threshCaption = new QLabel(QStringLiteral("Similarity"));
    threshCaption->setProperty("role", "caption");

    m_thresholdSlider = new QSlider(Qt::Horizontal);
    m_thresholdSlider->setMinimum(0);
    m_thresholdSlider->setMaximum(24);
    m_thresholdSlider->setValue(10);
    m_thresholdSlider->setMinimumWidth(170);
    m_thresholdSlider->setToolTip(QStringLiteral(
        "Maximum perceptual-hash difference (Hamming distance).\n"
        "Lower = stricter (only near-identical photos group together)."));

    m_thresholdValue = new QLabel;
    m_thresholdValue->setObjectName(QStringLiteral("thresholdValue"));
    m_thresholdValue->setMinimumWidth(96);

    threshRow->addWidget(threshCaption);
    threshRow->addWidget(m_thresholdSlider, 1);
    threshRow->addWidget(m_thresholdValue);
    mid->addLayout(threshRow);

    row->addLayout(mid);
    row->addStretch(1);

    row->addWidget(verticalSeparator());

    // --- Right: scan / cancel ---
    auto* right = new QVBoxLayout;
    right->setSpacing(8);

    m_scanBtn = new QPushButton(QStringLiteral("⚡  Scan"));
    m_scanBtn->setObjectName(QStringLiteral("scanBtn"));
    m_scanBtn->setMinimumSize(150, 56);
    m_scanBtn->setEnabled(false);
    m_scanBtn->setCursor(Qt::PointingHandCursor);

    m_cancelBtn = new QPushButton(QStringLiteral("✕  Cancel"));
    m_cancelBtn->setObjectName(QStringLiteral("cancelBtn"));
    m_cancelBtn->setMinimumSize(150, 56);
    m_cancelBtn->setVisible(false);
    m_cancelBtn->setCursor(Qt::PointingHandCursor);

    right->addWidget(m_scanBtn);
    right->addWidget(m_cancelBtn);
    right->addStretch(1);
    row->addLayout(right);

    updateThresholdLabel(m_thresholdSlider->value());
    return card;
}

QFrame* MainWindow::buildProgressArea()
{
    m_progressFrame = new QFrame;
    m_progressFrame->setObjectName(QStringLiteral("card"));

    auto* v = new QVBoxLayout(m_progressFrame);
    v->setContentsMargins(18, 14, 18, 14);
    v->setSpacing(8);

    m_currentFileLabel = new QLabel(QStringLiteral("Preparing..."));
    m_currentFileLabel->setProperty("role", "caption");
    v->addWidget(m_currentFileLabel);

    m_progressBar = new QProgressBar;
    m_progressBar->setObjectName(QStringLiteral("progressBar"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    v->addWidget(m_progressBar);

    m_progressFrame->setVisible(false);
    return m_progressFrame;
}

QWidget* MainWindow::buildSummaryRow()
{
    auto* container = new QWidget;
    auto* row = new QHBoxLayout(container);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(14);

    const auto makeCard = [](const QString& caption, QLabel*& valueOut, bool green) {
        auto* card = new QFrame;
        card->setObjectName(QStringLiteral("summaryCard"));
        auto* v = new QVBoxLayout(card);
        v->setContentsMargins(18, 14, 18, 14);
        v->setSpacing(4);

        valueOut = new QLabel(QStringLiteral("0"));
        valueOut->setObjectName(green ? QStringLiteral("summaryValueGreen")
                                      : QStringLiteral("summaryValue"));
        auto* cap = new QLabel(caption);
        cap->setProperty("role", "caption");

        v->addWidget(valueOut);
        v->addWidget(cap);
        return card;
    };

    row->addWidget(makeCard(QStringLiteral("Photos scanned"), m_summaryScanned, false), 1);
    row->addWidget(makeCard(QStringLiteral("Duplicate groups"), m_summaryGroups, false), 1);
    row->addWidget(makeCard(QStringLiteral("Potential space saved"), m_summarySpace, true), 1);
    return container;
}

QWidget* MainWindow::buildResultsArea()
{
    m_resultsScroll = new QScrollArea;
    m_resultsScroll->setObjectName(QStringLiteral("resultsScroll"));
    m_resultsScroll->setWidgetResizable(true);
    m_resultsScroll->setFrameShape(QFrame::NoFrame);
    m_resultsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_resultsContainer = new QWidget;
    m_resultsContainer->setObjectName(QStringLiteral("resultsContainer"));

    m_resultsLayout = new QVBoxLayout(m_resultsContainer);
    m_resultsLayout->setContentsMargins(2, 2, 2, 2);
    m_resultsLayout->setSpacing(14);

    m_resultsScroll->setWidget(m_resultsContainer);

    rebuildResults(); // shows the initial empty state
    return m_resultsScroll;
}

QFrame* MainWindow::buildActionBar()
{
    auto* bar = new QFrame;
    bar->setObjectName(QStringLiteral("actionBar"));

    auto* row = new QHBoxLayout(bar);
    row->setContentsMargins(16, 10, 16, 10);
    row->setSpacing(10);

    m_selectAllBtn = new QPushButton(QStringLiteral("Select all duplicates"));
    m_selectAllBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_selectAllBtn->setEnabled(false);
    m_selectAllBtn->setCursor(Qt::PointingHandCursor);

    m_deselectAllBtn = new QPushButton(QStringLiteral("Deselect all"));
    m_deselectAllBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_deselectAllBtn->setEnabled(false);
    m_deselectAllBtn->setCursor(Qt::PointingHandCursor);

    row->addWidget(m_selectAllBtn);
    row->addWidget(m_deselectAllBtn);

    m_statusLabel = new QLabel(QStringLiteral("Ready. Select a folder to begin."));
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    row->addWidget(m_statusLabel, 1);

    m_moveBtn = new QPushButton(QStringLiteral("🗂  Move selected to Duplicates_Backup"));
    m_moveBtn->setObjectName(QStringLiteral("moveBtn"));
    m_moveBtn->setEnabled(false);
    m_moveBtn->setMinimumHeight(44);
    m_moveBtn->setCursor(Qt::PointingHandCursor);
    row->addWidget(m_moveBtn);

    return bar;
}

void MainWindow::connectSignals()
{
    connect(m_selectFolderBtn, &QPushButton::clicked, this, &MainWindow::onSelectFolder);
    connect(m_scanBtn, &QPushButton::clicked, this, &MainWindow::onStartScan);
    connect(m_cancelBtn, &QPushButton::clicked, this, &MainWindow::onCancel);
    connect(m_moveBtn, &QPushButton::clicked, this, &MainWindow::onMoveSelected);
    connect(m_selectAllBtn, &QPushButton::clicked, this, [this] { setAllChecks(true); });
    connect(m_deselectAllBtn, &QPushButton::clicked, this, [this] { setAllChecks(false); });

    connect(m_modeCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onModeChanged);

    // Update the label live while dragging, but only re-group when the value
    // settles (slider released, or changed via keyboard) to avoid thrashing.
    connect(m_thresholdSlider, &QSlider::valueChanged, this, [this](int value) {
        updateThresholdLabel(value);
        if (!m_thresholdSlider->isSliderDown() && !m_scannedImages.isEmpty() && !m_scanning)
            regroup();
    });
    connect(m_thresholdSlider, &QSlider::sliderReleased, this, [this] {
        if (!m_scannedImages.isEmpty() && !m_scanning)
            regroup();
    });
}

// ===========================================================================
// Folder selection + scanning
// ===========================================================================
void MainWindow::onSelectFolder()
{
    const QString start = m_rootFolder.isEmpty() ? QDir::homePath() : m_rootFolder;
    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Select a folder to scan"), start);
    if (dir.isEmpty())
        return;

    m_rootFolder = dir;
    m_pathLabel->setText(elide(dir, m_pathLabel->font(), 360));
    m_pathLabel->setToolTip(dir);
    m_scanBtn->setEnabled(true);
    m_statusLabel->setText(QStringLiteral("Folder selected. Press Scan to start."));
}

void MainWindow::onStartScan()
{
    if (m_rootFolder.isEmpty() || m_scanning)
        return;

    m_cancelRequested = false;
    m_scannedImages.clear();
    m_groups.clear();
    clearLayout(m_resultsLayout);
    m_moveChecks.clear();
    updateSummary(ScanStats{});

    setScanningState(true);
    m_cancelBtn->setEnabled(true);
    m_progressBar->setRange(0, 0); // indeterminate until enumeration finishes
    m_progressBar->setValue(0);
    m_currentFileLabel->setText(QStringLiteral("Preparing scan..."));
    m_statusLabel->setText(QStringLiteral("Scanning..."));

    ImageScanner::Options options;
    options.rootFolder = m_rootFolder;
    options.includeSubfolders = m_subfolderCheck->isChecked();

    // Kick off scan() on the worker thread without blocking the UI.
    QMetaObject::invokeMethod(
        m_scanner, [this, options] { m_scanner->scan(options); }, Qt::QueuedConnection);
}

void MainWindow::onCancel()
{
    if (!m_scanning)
        return;
    m_cancelRequested = true;
    if (m_scanner)
        m_scanner->requestCancel();
    m_cancelBtn->setEnabled(false);
    m_statusLabel->setText(QStringLiteral("Cancelling..."));
}

void MainWindow::onProgress(int current, int total, const QString& currentFile)
{
    if (total > 0) {
        if (m_progressBar->maximum() != total)
            m_progressBar->setRange(0, total);
        m_progressBar->setValue(current);
    }

    if (currentFile.isEmpty())
        return;

    const QString name = QFileInfo(currentFile).fileName();
    const int width = m_currentFileLabel->width() > 0 ? m_currentFileLabel->width() : 760;
    m_currentFileLabel->setText(
        elide(QStringLiteral("Scanning %1 / %2   —   %3").arg(current).arg(total).arg(name),
              m_currentFileLabel->font(), width));
}

void MainWindow::onStatus(const QString& message)
{
    m_statusLabel->setText(message);
}

void MainWindow::onScanFinished(const QVector<ImageInfo>& images, int totalFound, int unreadable)
{
    m_scannedImages = images;
    m_totalFound = totalFound;
    m_unreadable = unreadable;

    regroup();
    setScanningState(false);

    QString message;
    if (m_cancelRequested)
        message = QStringLiteral("Scan cancelled. ");
    message += QStringLiteral("Scanned %1 photo(s)").arg(images.size());
    if (unreadable > 0)
        message += QStringLiteral(", skipped %1 unreadable").arg(unreadable);
    message += m_groups.isEmpty()
        ? QStringLiteral(" — no duplicates found.")
        : QStringLiteral(" — found %1 duplicate group(s).").arg(m_groups.size());
    m_statusLabel->setText(message);
}

// ===========================================================================
// Grouping + results rendering
// ===========================================================================
void MainWindow::regroup()
{
    m_groups = DuplicateDetector::detect(m_scannedImages, currentMode(),
                                         m_thresholdSlider->value());
    const ScanStats stats = DuplicateDetector::summarize(
        m_groups, m_totalFound, m_scannedImages.size(), m_unreadable);
    updateSummary(stats);
    rebuildResults();
    refreshActionButtons();
}

void MainWindow::rebuildResults()
{
    clearLayout(m_resultsLayout);
    m_moveChecks.clear();

    if (m_groups.isEmpty()) {
        auto* empty = new QLabel(
            m_scannedImages.isEmpty()
                ? QStringLiteral("Select a folder and press Scan to find duplicate photos.")
                : QStringLiteral("No duplicates found — every photo here looks unique. 🎉"));
        empty->setObjectName(QStringLiteral("emptyState"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setWordWrap(true);
        m_resultsLayout->addWidget(empty);
        m_resultsLayout->addStretch(1);
        return;
    }

    for (int i = 0; i < m_groups.size(); ++i)
        m_resultsLayout->addWidget(buildGroupCard(m_groups[i], i + 1));
    m_resultsLayout->addStretch(1);
}

QFrame* MainWindow::buildGroupCard(const DuplicateGroup& group, int number)
{
    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("groupCard"));

    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(16, 14, 16, 16);
    v->setSpacing(12);

    // --- header row ---
    auto* header = new QHBoxLayout;
    header->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("Group %1").arg(number));
    title->setObjectName(QStringLiteral("groupTitle"));
    header->addWidget(title);

    auto* tag = new QLabel(group.exact ? QStringLiteral("EXACT COPY")
                                       : QStringLiteral("VISUALLY SIMILAR"));
    tag->setObjectName(group.exact ? QStringLiteral("tagExact") : QStringLiteral("tagSimilar"));
    header->addWidget(tag);

    header->addStretch(1);

    auto* info = new QLabel(QStringLiteral("%1 photos   ·   save %2")
                                .arg(group.images.size())
                                .arg(FileUtils::humanReadableSize(group.wastedBytes())));
    info->setProperty("role", "caption");
    header->addWidget(info);

    v->addLayout(header);

    // --- horizontal strip of thumbnails ---
    auto* strip = new QWidget;
    auto* stripLayout = new QHBoxLayout(strip);
    stripLayout->setContentsMargins(0, 0, 0, 0);
    stripLayout->setSpacing(12);
    for (int i = 0; i < group.images.size(); ++i)
        stripLayout->addWidget(buildThumbnail(group.images[i], i == group.bestIndex));
    stripLayout->addStretch(1);

    auto* scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("thumbScroll"));
    scroll->setWidget(strip);
    scroll->setWidgetResizable(true);
    scroll->setFixedHeight(286);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    v->addWidget(scroll);

    return card;
}

QWidget* MainWindow::buildThumbnail(const ImageInfo& info, bool isBest)
{
    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("thumbCard"));
    card->setProperty("best", isBest);
    card->setFixedWidth(190);

    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(10, 10, 10, 10);
    v->setSpacing(6);

    auto* image = new QLabel;
    image->setObjectName(QStringLiteral("thumbImage"));
    image->setFixedSize(168, 150);
    image->setAlignment(Qt::AlignCenter);
    const QPixmap pixmap = loadThumbnail(info.filePath, 168);
    if (pixmap.isNull())
        image->setText(QStringLiteral("preview\nunavailable"));
    else
        image->setPixmap(pixmap);
    v->addWidget(image, 0, Qt::AlignHCenter);

    auto* name = new QLabel(elide(info.fileName, font(), 168));
    name->setObjectName(QStringLiteral("thumbName"));
    name->setToolTip(info.filePath);
    v->addWidget(name);

    auto* meta = new QLabel(QStringLiteral("%1×%2   ·   %3")
                                .arg(info.width)
                                .arg(info.height)
                                .arg(FileUtils::humanReadableSize(info.fileSize)));
    meta->setProperty("role", "caption");
    v->addWidget(meta);

    if (isBest) {
        auto* badge = new QLabel(QStringLiteral("★  BEST · KEEP"));
        badge->setObjectName(QStringLiteral("bestBadge"));
        badge->setAlignment(Qt::AlignCenter);
        v->addWidget(badge);
    } else {
        auto* check = new QCheckBox(QStringLiteral("Move to backup"));
        check->setChecked(true);
        check->setProperty("filePath", info.filePath);
        connect(check, &QCheckBox::toggled, this, [this] { refreshActionButtons(); });
        m_moveChecks.append(check);
        v->addWidget(check);
    }

    return card;
}

void MainWindow::updateSummary(const ScanStats& stats)
{
    m_summaryScanned->setText(QString::number(stats.totalScanned));
    m_summaryGroups->setText(QString::number(stats.groupCount));
    m_summarySpace->setText(FileUtils::humanReadableSize(stats.potentialSpaceSaved));
}

void MainWindow::clearLayout(QLayout* layout)
{
    if (!layout)
        return;
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* widget = item->widget())
            widget->deleteLater();
        if (QLayout* child = item->layout())
            clearLayout(child);
        delete item;
    }
}

// ===========================================================================
// Safe move-to-backup
// ===========================================================================
void MainWindow::onMoveSelected()
{
    QStringList toMove;
    for (QCheckBox* check : m_moveChecks) {
        if (check->isChecked())
            toMove << check->property("filePath").toString();
    }

    if (toMove.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("Select at least one photo to move."));
        return;
    }

    qint64 plannedBytes = 0;
    for (const QString& path : toMove)
        plannedBytes += QFileInfo(path).size();

    const QString backupName = FileUtils::backupFolderName();
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Move duplicates"),
        QStringLiteral("Move %1 selected photo(s) (%2) into \"%3\"?\n\n"
                       "The files are moved, not deleted — you can restore them anytime.")
            .arg(toMove.size())
            .arg(FileUtils::humanReadableSize(plannedBytes))
            .arg(backupName),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    const QString backupDir = QDir(m_rootFolder).filePath(backupName);

    int moved = 0;
    int failed = 0;
    qint64 freed = 0;
    QSet<QString> movedPaths;
    QString lastError;

    for (const QString& path : toMove) {
        const qint64 size = QFileInfo(path).size();
        QString error;
        if (FileUtils::moveToBackup(path, backupDir, &error)) {
            ++moved;
            freed += size;
            movedPaths.insert(path);
        } else {
            ++failed;
            lastError = error;
        }
    }

    // Drop the moved files from the in-memory set and refresh everything.
    if (!movedPaths.isEmpty()) {
        m_scannedImages.erase(
            std::remove_if(m_scannedImages.begin(), m_scannedImages.end(),
                           [&movedPaths](const ImageInfo& i) {
                               return movedPaths.contains(i.filePath);
                           }),
            m_scannedImages.end());
        regroup();
    }

    QString message = QStringLiteral("Moved %1 photo(s) (%2) to \"%3\".")
                          .arg(moved)
                          .arg(FileUtils::humanReadableSize(freed))
                          .arg(backupName);
    if (failed > 0)
        message += QStringLiteral("  %1 failed (%2).").arg(failed).arg(lastError);

    m_statusLabel->setText(message);
    QMessageBox::information(this, QStringLiteral("Done"), message);
}

// ===========================================================================
// Small helpers
// ===========================================================================
void MainWindow::setScanningState(bool scanning)
{
    m_scanning = scanning;

    m_selectFolderBtn->setEnabled(!scanning);
    m_subfolderCheck->setEnabled(!scanning);
    m_modeCombo->setEnabled(!scanning);
    m_thresholdSlider->setEnabled(!scanning && currentMode() == DetectionMode::VisualSimilarity);

    m_scanBtn->setVisible(!scanning);
    m_scanBtn->setEnabled(!scanning && !m_rootFolder.isEmpty());
    m_cancelBtn->setVisible(scanning);

    m_progressFrame->setVisible(scanning);

    refreshActionButtons();
}

void MainWindow::refreshActionButtons()
{
    bool anyChecked = false;
    for (QCheckBox* check : m_moveChecks) {
        if (check->isChecked()) {
            anyChecked = true;
            break;
        }
    }
    const bool hasChecks = !m_moveChecks.isEmpty();
    m_moveBtn->setEnabled(!m_scanning && anyChecked);
    m_selectAllBtn->setEnabled(!m_scanning && hasChecks);
    m_deselectAllBtn->setEnabled(!m_scanning && hasChecks);
}

void MainWindow::setAllChecks(bool checked)
{
    for (QCheckBox* check : m_moveChecks)
        check->setChecked(checked);
    refreshActionButtons();
}

void MainWindow::updateThresholdLabel(int value)
{
    const QString quality = value <= 4 ? QStringLiteral("Strict")
                          : value <= 12 ? QStringLiteral("Balanced")
                                        : QStringLiteral("Loose");
    m_thresholdValue->setText(QStringLiteral("%1 · %2").arg(value).arg(quality));
}

DetectionMode MainWindow::currentMode() const
{
    return static_cast<DetectionMode>(m_modeCombo->currentData().toInt());
}

void MainWindow::onModeChanged(int /*index*/)
{
    const bool visual = currentMode() == DetectionMode::VisualSimilarity;
    m_thresholdSlider->setEnabled(visual && !m_scanning);
    m_thresholdValue->setEnabled(visual);
    if (!m_scannedImages.isEmpty() && !m_scanning)
        regroup();
}

QPixmap MainWindow::loadThumbnail(const QString& path, int size) const
{
    QImageReader reader(path);
    reader.setAutoTransform(true);

    // Decode at a reduced size when the format allows it (fast, low memory).
    const QSize original = reader.size();
    if (original.isValid() && !original.isEmpty()) {
        const QSize scaled = original.scaled(size, size, Qt::KeepAspectRatio);
        reader.setScaledSize(scaled);
    }

    const QImage image = reader.read();
    if (image.isNull())
        return QPixmap();
    return QPixmap::fromImage(image);
}
