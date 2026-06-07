#include "ImageScanner.h"

#include "FileUtils.h"
#include "ImageHash.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>

ImageScanner::ImageScanner(QObject* parent)
    : QObject(parent)
{
}

void ImageScanner::requestCancel()
{
    m_cancel.store(true);
}

QStringList ImageScanner::enumerateImages(const QString& root, bool recursive) const
{
    QStringList nameFilters;
    for (const QString& ext : FileUtils::supportedExtensions())
        nameFilters << QStringLiteral("*.%1").arg(ext);

    const QDirIterator::IteratorFlags flags =
        recursive ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags;

    const QString backup = FileUtils::backupFolderName();

    QStringList files;
    QDirIterator it(root, nameFilters, QDir::Files | QDir::NoSymLinks, flags);
    while (it.hasNext()) {
        const QString path = it.next();
        // Never re-scan our own backup folder.
        if (path.split(QLatin1Char('/')).contains(backup))
            continue;
        files << path;
        if (m_cancel.load())
            break;
    }
    return files;
}

void ImageScanner::scan(ImageScanner::Options options)
{
    m_cancel.store(false);

    emit status(QStringLiteral("Looking for images..."));
    const QStringList files = enumerateImages(options.rootFolder, options.includeSubfolders);
    const int total = files.size();

    emit progress(0, total, QString());

    if (total == 0) {
        emit finishedScanning(QVector<ImageInfo>(), 0, 0);
        return;
    }

    QVector<ImageInfo> images;
    images.reserve(total);
    int unreadable = 0;

    for (int i = 0; i < total; ++i) {
        if (m_cancel.load()) {
            emit status(QStringLiteral("Scan cancelled."));
            break;
        }

        const QString& path = files.at(i);
        emit progress(i + 1, total, path);

        // 1) Read the raw bytes once.
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            ++unreadable;
            continue;
        }
        const QByteArray bytes = file.readAll();
        file.close();
        if (bytes.isEmpty()) {
            ++unreadable;
            continue;
        }

        // 2) Decode those same bytes with OpenCV (Unicode-path safe).
        const cv::Mat raw(1, bytes.size(), CV_8U,
                          const_cast<char*>(bytes.constData()));
        const cv::Mat image = cv::imdecode(raw, cv::IMREAD_COLOR);
        if (image.empty()) {
            ++unreadable; // not a usable photo (corrupt / unsupported encoding)
            continue;
        }

        // 3) Build the record: metadata + both hashes from a single read.
        const QFileInfo info(path);
        ImageInfo record;
        record.filePath = path;
        record.fileName = info.fileName();
        record.fileSize = info.size();
        record.modified = info.lastModified();
        record.width = image.cols;
        record.height = image.rows;
        record.sha256 = FileUtils::sha256(bytes);
        record.pHash = ImageHash::perceptualHash(image);
        record.valid = true;

        images.push_back(record);
    }

    emit finishedScanning(images, total, unreadable);
}
