#include "ToolInstaller.h"

#include "ToolDetector.h"

#include <QDir>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSysInfo>
#include <QUrl>

ToolInstaller::ToolInstaller(QObject* parent)
    : QObject(parent)
{
    connect(&archive_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        if (extracting_)
            extractFinished(code, status);
        else
            listFinished(code, status);
    });
    connect(&archive_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            fail(tr("The tar program is required to unpack FFmpeg."));
    });
}

ToolInstaller::~ToolInstaller()
{
    if (reply_) {
        reply_->disconnect(this);
        reply_->abort();
    }
    archive_.disconnect(this);
    if (archive_.state() != QProcess::NotRunning) {
        archive_.kill();
        archive_.waitForFinished();
    }
}

QUrl ToolInstaller::downloadUrl(bool ytDlp)
{
    const QString arch = QSysInfo::currentCpuArchitecture();
    const bool arm = arch == "arm64" || arch == "aarch64";
    if (!arm && arch != "x86_64")
        return {};
#ifdef Q_OS_WIN
    const QString ytAsset = arm ? "yt-dlp_arm64.exe" : "yt-dlp.exe";
    const QString platform = arm ? "winarm64" : "win64";
    const QString extension = ".zip";
#elif defined(Q_OS_LINUX)
    const QString ytAsset = arm ? "yt-dlp_linux_aarch64" : "yt-dlp_linux";
    const QString platform = arm ? "linuxarm64" : "linux64";
    const QString extension = ".tar.xz";
#else
    return {};
#endif
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    if (ytDlp)
        return QUrl("https://github.com/yt-dlp/yt-dlp/releases/latest/download/" + ytAsset);
    return QUrl("https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/latest/ffmpeg-n8.1-latest-" +
                platform + "-gpl-8.1" + extension);
#endif
}

void ToolInstaller::install(bool ytDlp, bool ffmpeg)
{
    if (busy_ || (!ytDlp && !ffmpeg))
        return;
    busy_ = true;
    pending_.clear();
    if (ytDlp)
        pending_ << "yt-dlp";
    if (ffmpeg)
        pending_ << "ffmpeg";
    temporary_ = std::make_unique<QTemporaryDir>();
    if (!temporary_->isValid()) {
        fail(tr("Could not create a temporary directory."));
        return;
    }
    next();
}

void ToolInstaller::next()
{
    if (pending_.isEmpty()) {
        busy_ = false;
        temporary_.reset();
        emit finished();
        return;
    }
    current_ = pending_.takeFirst();
    const QUrl url = downloadUrl(current_ == "yt-dlp");
    if (!url.isValid() || url.isEmpty()) {
        fail(tr("No build is available for this architecture."));
        return;
    }
    download_.setFileName(temporary_->filePath(current_ + ".download"));
    if (!download_.open(QIODevice::WriteOnly)) {
        fail(download_.errorString());
        return;
    }
    emit message(tr("Downloading %1…").arg(current_));
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(120000);
    reply_ = network_.get(request);
    connect(reply_, &QNetworkReply::readyRead, this, [this] {
        const QByteArray data = reply_->readAll();
        if (download_.write(data) != data.size())
            reply_->abort();
    });
    connect(reply_, &QNetworkReply::finished, this, &ToolInstaller::downloadFinished);
}

void ToolInstaller::downloadFinished()
{
    QNetworkReply* reply = reply_;
    reply_ = nullptr;
    const auto error = reply->error();
    const QString errorText = reply->errorString();
    const QByteArray remaining = reply->readAll();
    const bool written = download_.write(remaining) == remaining.size();
    const bool flushed = download_.flush();
    download_.close();
    reply->deleteLater();
    if (error != QNetworkReply::NoError || !written || !flushed) {
        fail(error != QNetworkReply::NoError ? errorText : tr("Could not write the download."));
        return;
    }
    if (current_ == "yt-dlp") {
        installFile(download_.fileName(), "yt-dlp");
        if (busy_)
            next();
        return;
    }
    archivePath_ = download_.fileName();
    extracting_ = false;
    archive_.setStandardOutputFile({});
    archive_.setProgram("tar");
    archive_.setArguments({"-tf", archivePath_});
    archive_.start();
}

void ToolInstaller::listFinished(int code, QProcess::ExitStatus status)
{
    if (status != QProcess::NormalExit || code != 0) {
        fail(tr("Could not read the FFmpeg archive."));
        return;
    }
    const auto lines = QString::fromUtf8(archive_.readAllStandardOutput()).split('\n');
    members_.clear();
    for (const QString& line : lines) {
        const QString member = line.trimmed();
#ifdef Q_OS_WIN
        if (member.endsWith("/bin/ffmpeg.exe") || member.endsWith("/bin/ffprobe.exe"))
#else
        if (member.endsWith("/bin/ffmpeg") || member.endsWith("/bin/ffprobe"))
#endif
            members_ << member;
    }
    if (members_.size() != 2) {
        fail(tr("The archive does not contain the expected FFmpeg tools."));
        return;
    }
    extractNext();
}

void ToolInstaller::extractNext()
{
    if (members_.isEmpty()) {
        extracting_ = false;
        next();
        return;
    }
    extracting_ = true;
    extractedPath_ = temporary_->filePath("extracted-" + members_.first().section('/', -1));
    archive_.setStandardOutputFile(extractedPath_);
    archive_.setArguments({"-xOf", archivePath_, members_.first()});
    archive_.start();
}

void ToolInstaller::extractFinished(int code, QProcess::ExitStatus status)
{
    if (status != QProcess::NormalExit || code != 0) {
        fail(tr("Could not unpack the FFmpeg tools."));
        return;
    }
    const QString name = members_.takeFirst().section('/', -1);
    installFile(extractedPath_, name);
    if (busy_)
        extractNext();
}

void ToolInstaller::installFile(const QString& source, const QString& name)
{
    QString filename = name;
#ifdef Q_OS_WIN
    if (!filename.endsWith(".exe"))
        filename += ".exe";
#endif
    const QDir bin(ToolDetector::managedBinDirectory());
    if (!QDir().mkpath(bin.absolutePath())) {
        fail(tr("Could not create the managed tools directory."));
        return;
    }
    QFile input(source);
    QSaveFile output(bin.filePath(filename));
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) {
        fail(tr("Could not open the tool for installation."));
        return;
    }
    while (!input.atEnd()) {
        const QByteArray chunk = input.read(1024 * 1024);
        if (chunk.isEmpty() || output.write(chunk) != chunk.size()) {
            fail(tr("Could not copy the tool."));
            return;
        }
    }
    if (!output.commit()) {
        fail(output.errorString());
        return;
    }
#ifndef Q_OS_WIN
    QFile installed(bin.filePath(filename));
    if (!installed.setPermissions(installed.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther)) {
        fail(tr("Could not make the tool executable."));
        return;
    }
#endif
    emit message(tr("Installed %1.").arg(filename));
}

void ToolInstaller::fail(const QString& reason)
{
    download_.close();
    busy_ = false;
    extracting_ = false;
    temporary_.reset();
    emit message(reason);
    emit finished();
}
