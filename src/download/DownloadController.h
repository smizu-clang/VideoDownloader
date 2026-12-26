#pragma once

#include "../backend/ToolDetector.h"
#include "DownloadArguments.h"

#include <QObject>
#include <QProcess>
#include <QTimer>

class DownloadController final : public QObject
{
    Q_OBJECT

public:
    explicit DownloadController(QObject* parent = nullptr);
    void start(const QString& url, const QString& directory, const DownloadOptions& options,
               const ToolInfo& ytDlp, const ToolInfo& ffmpeg);
    void cancel();

signals:
    void runningChanged(bool running);
    void progressChanged(int percent);
    void message(const QString& text);
    void completed(bool success, bool cancelled);

private:
    void readOutput(bool standardError, bool flush = false);
    void handleLine(const QByteArray& line);
    void finish(bool success);

    QProcess process_;
    QTimer killTimer_;
    QByteArray stdoutBuffer_;
    QByteArray stderrBuffer_;
    bool running_ = false;
    bool cancelled_ = false;
};
