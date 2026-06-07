#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

// ---------------------------------------------------------------------------
// FileUtils
// ---------------------------------------------------------------------------
// File-system helpers: supported-format checks, cryptographic hashing,
// human-readable sizes and a *safe* move-to-backup operation.
//
// SHA-256 is provided by Qt's QCryptographicHash, so the project does not need
// OpenSSL or any third-party crypto library.
// ---------------------------------------------------------------------------
namespace FileUtils {

// Image extensions the application will try to read (lower-case, no dot).
const QStringList& supportedExtensions();

// True if the path ends with one of the supported image extensions.
bool isSupportedImage(const QString& filePath);

// Hex-encoded SHA-256 of an in-memory byte buffer.
QString sha256(const QByteArray& data);

// "1.4 MB", "812 KB", "640 B" ...
QString humanReadableSize(qint64 bytes);

// Name of the folder duplicates are moved into ("Duplicates_Backup").
QString backupFolderName();

// Move a file into backupDir, creating the folder if needed. If a file with
// the same name already exists there, a numeric suffix is appended so nothing
// is ever overwritten. Falls back to copy+remove when rename across volumes
// fails. Returns true on success; on failure errorMessage (if provided) is set.
bool moveToBackup(const QString& filePath, const QString& backupDir,
                  QString* errorMessage = nullptr);

} // namespace FileUtils
