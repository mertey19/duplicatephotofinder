#pragma once

#include <QDateTime>
#include <QMetaType>
#include <QString>
#include <QVector>

#include <cstdint>

// ---------------------------------------------------------------------------
// Shared data model + duplicate-grouping algorithm.
//
// These plain structs are produced by ImageScanner (one ImageInfo per readable
// photo) and consumed by the DuplicateDetector, which groups them and by the
// MainWindow, which renders them. Keeping the model here avoids a circular
// dependency between the scanner and the detector.
// ---------------------------------------------------------------------------

// How duplicates are decided.
enum class DetectionMode {
    VisualSimilarity, // perceptual hash + Hamming distance (finds resized/recompressed copies)
    ExactDuplicates,  // identical file bytes (SHA-256)
};

// Everything we know about a single scanned photo.
struct ImageInfo {
    QString   filePath;
    QString   fileName;
    qint64    fileSize = 0;
    QDateTime modified;
    int       width  = 0;
    int       height = 0;
    QString   sha256;       // exact-duplicate key
    uint64_t  pHash = 0;    // perceptual hash for visual similarity
    bool      valid = false;

    qint64 pixelCount() const { return static_cast<qint64>(width) * height; }
};

// A set of two or more photos considered duplicates of each other.
struct DuplicateGroup {
    QVector<ImageInfo> images;     // sorted best-first (index 0 == suggested keep)
    int  bestIndex = 0;            // index of the photo recommended to keep
    bool exact = false;           // true when every member is byte-identical

    qint64 wastedBytes() const;    // bytes reclaimable if all but the best are removed
};

// Aggregate numbers shown in the "before/after" summary cards.
struct ScanStats {
    int    totalImagesFound = 0;   // candidate image files discovered
    int    totalScanned     = 0;   // successfully decoded photos
    int    unreadable       = 0;   // files skipped (unreadable / corrupt)
    int    groupCount       = 0;   // number of duplicate groups
    int    duplicateFiles   = 0;   // redundant photos (group size - 1, summed)
    qint64 potentialSpaceSaved = 0;
};

namespace DuplicateDetector {

// Group images into duplicate sets. In VisualSimilarity mode, `threshold` is
// the maximum perceptual-hash Hamming distance (0 = identical, larger = looser).
// In ExactDuplicates mode the threshold is ignored.
QVector<DuplicateGroup> detect(const QVector<ImageInfo>& images,
                               DetectionMode mode, int threshold);

// Index of the photo to keep, using the rule:
//   higher resolution -> larger file size -> newest modified date.
int chooseBest(const QVector<ImageInfo>& images);

// Compute the summary numbers for a set of groups.
ScanStats summarize(const QVector<DuplicateGroup>& groups,
                    int totalFound, int totalScanned, int unreadable);

} // namespace DuplicateDetector

// Allow ImageInfo (and therefore QVector<ImageInfo>) to travel across threads
// through queued signal/slot connections.
Q_DECLARE_METATYPE(ImageInfo)
