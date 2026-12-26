#pragma once

#include <QStringList>

enum class DownloadMode { Video, Audio };

struct DownloadOptions
{
    DownloadMode mode = DownloadMode::Video;
    int maxHeight = 0;
    QString audioFormat = "best";
};

namespace DownloadArguments {
[[nodiscard]] bool validUrl(const QString& url);
[[nodiscard]] QStringList build(const QString& url, const QString& directory, const DownloadOptions& options,
                                const QString& ffmpegPath);
}
