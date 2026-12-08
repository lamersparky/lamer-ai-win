#pragma once

#include <QString>
#include <QStringList>

// A folder-oriented plugin for turning groups of local text files into
// independent creative-writing requests. Files are naturally sorted so names
// such as hathwisdom1.2.txt precede hathwisdom1.10.txt.
struct WillStoryBatch
{
    QString label;
    QString content;
    QStringList fileNames;
    int firstFileNumber = 0;
    int lastFileNumber = 0;
    qint64 sourceBytes = 0;
};

class WillStoryPlugin final
{
public:
    bool openDirectory(const QString &path,
                       const QString &excludedOutputPath = QString(),
                       QString *errorMessage = nullptr);
    bool nextBatch(int maximumFiles, WillStoryBatch *batch, QString *errorMessage = nullptr);
    void close();

    bool isOpen() const;
    bool atEnd() const;
    int fileCount() const;
    int filesProcessed() const;
    int batchesProcessed() const;
    qint64 totalBytes() const;
    qint64 bytesProcessed() const;
    QString directoryPath() const;
    QString errorString() const;

    static QString defaultInstructions();

private:
    QStringList files_;
    QString directoryPath_;
    int nextFileIndex_ = 0;
    int batchesProcessed_ = 0;
    qint64 totalBytes_ = 0;
    qint64 processedBytes_ = 0;
    QString errorString_;
};
