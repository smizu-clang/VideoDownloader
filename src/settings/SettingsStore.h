#pragma once

#include "../download/DownloadArguments.h"

#include <QDateTime>
#include <QSettings>
#include <QVector>

struct DownloadHistoryEntry
{
    QString url;
    QString directory;
    QDateTime date;
};

struct AppPreferences
{
    QString directory;
    DownloadOptions options;
};

class SettingsStore final
{
public:
    [[nodiscard]] AppPreferences preferences() const;
    void savePreferences(const AppPreferences& preferences);
    [[nodiscard]] QVector<DownloadHistoryEntry> history() const;
    void addHistory(const QString& url, const QString& directory);

private:
    QSettings settings_;
};
