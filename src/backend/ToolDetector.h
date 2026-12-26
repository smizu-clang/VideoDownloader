#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

enum class ToolSource { Missing, Managed, System };

struct ToolInfo
{
    QString path;
    QString version;
    ToolSource source = ToolSource::Missing;

    [[nodiscard]] bool available() const { return !path.isEmpty() && !version.isEmpty(); }
};

class ToolDetector final : public QObject
{
    Q_OBJECT

public:
    explicit ToolDetector(QObject* parent = nullptr);
    void detect();
    [[nodiscard]] static QString managedBinDirectory();

signals:
    void toolsReady(const ToolInfo& ytDlp, const ToolInfo& ffmpeg);

private:
    void probeNext();
    void completeProbe(bool success);
    static ToolInfo locate(const QString& name);

    QProcess process_;
    QTimer timeout_;
    ToolInfo ytDlp_;
    ToolInfo ffmpeg_;
    int index_ = 0;
    bool probing_ = false;
    bool timedOut_ = false;
};
