#pragma once

#include <QFile>
#include <QNetworkAccessManager>
#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <memory>

class ToolInstaller final : public QObject
{
    Q_OBJECT

public:
    explicit ToolInstaller(QObject* parent = nullptr);
    ~ToolInstaller() override;
    void install(bool ytDlp, bool ffmpeg);

signals:
    void message(const QString& text);
    void finished();

private:
    void next();
    void downloadFinished();
    void listFinished(int code, QProcess::ExitStatus status);
    void extractNext();
    void extractFinished(int code, QProcess::ExitStatus status);
    void installFile(const QString& source, const QString& name);
    void fail(const QString& reason);
    static QUrl downloadUrl(bool ytDlp);

    QNetworkAccessManager network_;
    QNetworkReply* reply_ = nullptr;
    QProcess archive_;
    QFile download_;
    std::unique_ptr<QTemporaryDir> temporary_;
    QStringList pending_;
    QStringList members_;
    QString current_;
    QString archivePath_;
    QString extractedPath_;
    bool busy_ = false;
    bool extracting_ = false;
};
