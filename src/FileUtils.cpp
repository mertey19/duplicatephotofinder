#include "FileUtils.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace FileUtils {

const QStringList& supportedExtensions()
{
    static const QStringList kExtensions = {
        QStringLiteral("jpg"),
        QStringLiteral("jpeg"),
        QStringLiteral("png"),
        QStringLiteral("bmp"),
        QStringLiteral("webp"),
    };
    return kExtensions;
}

bool isSupportedImage(const QString& filePath)
{
    const QString suffix = QFileInfo(filePath).suffix().toLower();
    return supportedExtensions().contains(suffix);
}

QString sha256(const QByteArray& data)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

QString humanReadableSize(qint64 bytes)
{
    constexpr double kUnit = 1024.0;
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);

    static const char* suffixes[] = { "KB", "MB", "GB", "TB" };
    double size = bytes / kUnit;
    int index = 0;
    while (size >= kUnit && index < 3) {
        size /= kUnit;
        ++index;
    }
    return QStringLiteral("%1 %2")
        .arg(size, 0, 'f', size < 10.0 ? 2 : 1)
        .arg(QLatin1String(suffixes[index]));
}

QString backupFolderName()
{
    return QStringLiteral("Duplicates_Backup");
}

bool moveToBackup(const QString& filePath, const QString& backupDir, QString* errorMessage)
{
    const auto fail = [&](const QString& message) {
        if (errorMessage)
            *errorMessage = message;
        return false;
    };

    QFileInfo info(filePath);
    if (!info.exists())
        return fail(QStringLiteral("File no longer exists"));

    QDir dir(backupDir);
    if (!dir.exists() && !dir.mkpath(QStringLiteral(".")))
        return fail(QStringLiteral("Could not create backup folder"));

    // Build a destination path that does not collide with anything already
    // present in the backup folder.
    QString destination = dir.filePath(info.fileName());
    if (QFileInfo::exists(destination)) {
        const QString base = info.completeBaseName();
        const QString suffix = info.suffix();
        int counter = 1;
        do {
            const QString candidate = suffix.isEmpty()
                ? QStringLiteral("%1_%2").arg(base).arg(counter)
                : QStringLiteral("%1_%2.%3").arg(base).arg(counter).arg(suffix);
            destination = dir.filePath(candidate);
            ++counter;
        } while (QFileInfo::exists(destination));
    }

    // Try a fast rename first; if that fails (e.g. across volumes) fall back to
    // copy + remove so the operation still succeeds.
    if (QFile::rename(filePath, destination))
        return true;

    if (!QFile::copy(filePath, destination))
        return fail(QStringLiteral("Move failed"));

    if (!QFile::remove(filePath))
        return fail(QStringLiteral("Copied to backup but could not remove the original"));

    return true;
}

} // namespace FileUtils
