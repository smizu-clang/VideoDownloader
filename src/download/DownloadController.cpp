#include "DownloadController.h"

#include <QFileInfo>
#include <QRegularExpression>

DownloadController::DownloadController(QObject* parent)
    : QObject(parent)
{
    killTimer_.setSingleShot(true);
    connect(&killTimer_, &QTimer::timeout, &process_, &QProcess::kill);
    connect(&process_, &QProcess::readyReadStandardOutput, this, [this] { readOutput(false); });
    connect(&process_, &QProcess::readyReadStandardError, this, [this] { readOutput(true); });
    connect(&process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        finish(status == QProcess::NormalExit && code == 0);
    });
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            emit message(process_.errorString());
            finish(false);
        }
    });
}

void DownloadController::start(const QString& url, const QString& directory, const DownloadOptions& options,
                               const ToolInfo& ytDlp, const ToolInfo& ffmpeg)
{
    if (running_)
        return;
    if (!DownloadArguments::validUrl(url)) {
        emit message(tr("Enter a valid HTTP or HTTPS URL."));
        return;
    }
    const QFileInfo folder(directory);
    if (!folder.isDir() || !folder.isWritable()) {
        emit message(tr("Choose an existing writable output directory."));
        return;
    }
    if (!ytDlp.available()) {
        emit message(tr("yt-dlp is unavailable."));
        return;
    }
    if (options.mode == DownloadMode::Audio && !ffmpeg.available()) {
        emit message(tr("FFmpeg is required for audio extraction."));
        return;
    }

    const QStringList arguments = DownloadArguments::build(url, directory, options, ffmpeg.available() ? ffmpeg.path : QString());

    stdoutBuffer_.clear();
    stderrBuffer_.clear();
    cancelled_ = false;
    running_ = true;
    emit progressChanged(0);
    emit runningChanged(true);
    process_.setProgram(ytDlp.path);
    process_.setArguments(arguments);
    process_.start();
}

void DownloadController::cancel()
{
    if (!running_ || cancelled_)
        return;
    cancelled_ = true;
    process_.terminate();
    killTimer_.start(3000);
}

void DownloadController::readOutput(bool standardError, bool flush)
{
    QByteArray& buffer = standardError ? stderrBuffer_ : stdoutBuffer_;
    buffer += standardError ? process_.readAllStandardError() : process_.readAllStandardOutput();
    qsizetype newline;
    while ((newline = buffer.indexOf('\n')) >= 0) {
        handleLine(buffer.left(newline));
        buffer.remove(0, newline + 1);
    }
    if (flush || buffer.size() > 65536) {
        if (!buffer.isEmpty())
            handleLine(buffer);
        buffer.clear();
    }
}

void DownloadController::handleLine(const QByteArray& line)
{
    const QString text = QString::fromUtf8(line).trimmed();
    if (text.startsWith("VD_PROGRESS:")) {
        static const QRegularExpression percentPattern(R"((\d+(?:\.\d+)?)\s*%)");
        const auto match = percentPattern.match(text);
        if (match.hasMatch())
            emit progressChanged(qBound(0, qRound(match.captured(1).toDouble()), 100));
    } else if (!text.isEmpty()) {
        emit message(text);
    }
}

void DownloadController::finish(bool success)
{
    if (!running_)
        return;
    killTimer_.stop();
    readOutput(false, true);
    readOutput(true, true);
    running_ = false;
    emit runningChanged(false);
    emit completed(success && !cancelled_, cancelled_);
}
