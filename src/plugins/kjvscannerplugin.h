#pragma once

#include <QFile>
#include <QString>

// The first Lamer AI plugin. It reads a large text source incrementally and
// returns complete line-based sections without loading the entire file into RAM.
class KjvScannerPlugin final
{
public:
    bool openFile(const QString &path, QString *errorMessage = nullptr);
    void close();

    QString nextSection(int targetCharacters);
    QString sectionLabel(const QString &section, int sectionNumber) const;

    bool isOpen() const;
    bool atEnd() const;
    qint64 totalBytes() const;
    qint64 bytesProcessed() const;
    QString filePath() const;
    QString errorString() const;

    static QString defaultInstructions();
    static bool chunkDocumentToDirectory(const QString &sourcePath,
                                         const QString &outputDirectory,
                                         int targetCharacters,
                                         int *filesCreated = nullptr,
                                         QString *errorMessage = nullptr,
                                         int chunksPerFolder = 0);

private:
    QFile inputFile_;
    QByteArray pendingRawLine_;
    bool hasPendingLine_ = false;
    bool firstLine_ = true;
};
