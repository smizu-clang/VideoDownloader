#include "SettingsStore.h"

#include <QStandardPaths>
#include <QVariantMap>

AppPreferences SettingsStore::preferences() const
{
    AppPreferences result;
    result.directory = settings_.value("download/directory", QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)).toString();
    result.options.mode = settings_.value("download/mode").toInt() == static_cast<int>(DownloadMode::Audio)
        ? DownloadMode::Audio : DownloadMode::Video;
    result.options.maxHeight = settings_.value("download/height", 0).toInt();
    result.options.audioFormat = settings_.value("download/audioFormat", "best").toString();
    return result;
}

void SettingsStore::savePreferences(const AppPreferences& preferences)
{
    settings_.setValue("download/directory", preferences.directory);
    settings_.setValue("download/mode", static_cast<int>(preferences.options.mode));
    settings_.setValue("download/height", preferences.options.maxHeight);
    settings_.setValue("download/audioFormat", preferences.options.audioFormat);
}

QVector<DownloadHistoryEntry> SettingsStore::history() const
{
    QVector<DownloadHistoryEntry> result;
    for (const QVariant& value : settings_.value("history").toList()) {
        const QVariantMap entry = value.toMap();
        result.append({entry.value("url").toString(), entry.value("directory").toString(), entry.value("date").toDateTime()});
    }
    return result;
}

void SettingsStore::addHistory(const QString& url, const QString& directory)
{
    QVariantList entries = settings_.value("history").toList();
    const QVariantMap entry{{"url", url}, {"directory", directory}, {"date", QDateTime::currentDateTimeUtc()}};
    entries.prepend(entry);
    while (entries.size() > 100)
        entries.removeLast();
    settings_.setValue("history", entries);
}
