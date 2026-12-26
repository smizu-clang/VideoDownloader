#include "ToolDetector.h"

#include <QDir>
#include <QStandardPaths>

ToolDetector::ToolDetector(QObject* parent)
    : QObject(parent)
{
    timeout_.setSingleShot(true);
    connect(&timeout_, &QTimer::timeout, this, [this] {
        timedOut_ = true;
        process_.kill();
    });
    connect(&process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        completeProbe(!timedOut_ && status == QProcess::NormalExit && code == 0);
    });
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            completeProbe(false);
    });
}

ToolInfo ToolDetector::locate(const QString& name)
{
    const QDir bin(managedBinDirectory());
    const QStringList managedDirs{bin.absolutePath(), QDir(bin.filePath("..")).absolutePath()};
    QString path = QStandardPaths::findExecutable(name, managedDirs);
    if (!path.isEmpty())
        return {path, {}, ToolSource::Managed};

    path = QStandardPaths::findExecutable(name);
    if (!path.isEmpty())
        return {path, {}, ToolSource::System};
    return {};
}

QString ToolDetector::managedBinDirectory()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("tools/bin");
}

void ToolDetector::detect()
{
    if (probing_)
        return;
    probing_ = true;
    index_ = 0;
    ytDlp_ = locate("yt-dlp");
    ffmpeg_ = locate("ffmpeg");
    probeNext();
}

void ToolDetector::probeNext()
{
    while (index_ < 2) {
        const ToolInfo& tool = index_ == 0 ? ytDlp_ : ffmpeg_;
        if (tool.path.isEmpty()) {
            ++index_;
            continue;
        }
        timedOut_ = false;
        process_.setProgram(tool.path);
        process_.setArguments(index_ == 0 ? QStringList{"--version"} : QStringList{"-version"});
        timeout_.start(10000);
        process_.start();
        return;
    }
    probing_ = false;
    emit toolsReady(ytDlp_, ffmpeg_);
}

void ToolDetector::completeProbe(bool success)
{
    timeout_.stop();
    ToolInfo& tool = index_ == 0 ? ytDlp_ : ffmpeg_;
    const QByteArray output = process_.readAllStandardOutput() + process_.readAllStandardError();
    if (success)
        tool.version = QString::fromUtf8(output).trimmed().section('\n', 0, 0).trimmed();
    if (tool.version.isEmpty() && tool.source == ToolSource::Managed) {
        const QString systemPath = QStandardPaths::findExecutable(index_ == 0 ? "yt-dlp" : "ffmpeg");
        if (!systemPath.isEmpty() && systemPath != tool.path) {
            tool = {systemPath, {}, ToolSource::System};
            probeNext();
            return;
        }
    }
    if (tool.version.isEmpty())
        tool = {};
    ++index_;
    probeNext();
}
