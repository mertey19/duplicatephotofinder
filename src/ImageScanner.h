#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include <atomic>

#include "DuplicateDetector.h" // ImageInfo

// ---------------------------------------------------------------------------
// ImageScanner
// ---------------------------------------------------------------------------
// A worker object that performs the heavy part of a scan on a background
// thread. The MainWindow creates one of these, moves it onto a QThread and
// drives it through queued signals, so the UI never blocks.
//
// For every readable photo the scanner reads the file *once* and derives both
// the SHA-256 (from the raw bytes) and the perceptual hash + resolution (by
// decoding those same bytes with cv::imdecode). Reading the bytes ourselves
// instead of handing a path to cv::imread also avoids OpenCV's well-known
// failure on non-ASCII paths on Windows.
// ---------------------------------------------------------------------------
class ImageScanner : public QObject {
    Q_OBJECT

public:
    struct Options {
        QString rootFolder;
        bool    includeSubfolders = true;
    };

    explicit ImageScanner(QObject* parent = nullptr);

public slots:
    // Runs on the worker thread. Emits progress/status updates while working
    // and finishedScanning() when done.
    void scan(ImageScanner::Options options);

    // Thread-safe: may be called from the GUI thread to abort an active scan.
    void requestCancel();

signals:
    void progress(int current, int total, const QString& currentFile);
    void status(const QString& message);
    void finishedScanning(const QVector<ImageInfo>& images, int totalFound, int unreadable);

private:
    QStringList enumerateImages(const QString& root, bool recursive) const;

    std::atomic<bool> m_cancel{false};
};
