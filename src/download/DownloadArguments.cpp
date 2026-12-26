#include "DownloadArguments.h"

#include <QUrl>

bool DownloadArguments::validUrl(const QString& url)
{
    const QUrl parsed(url);
    return parsed.isValid() && !parsed.host().isEmpty() &&
           (parsed.scheme() == "http" || parsed.scheme() == "https");
}

QStringList DownloadArguments::build(const QString& url, const QString& directory,
                                     const DownloadOptions& options, const QString& ffmpegPath)
{
    QStringList arguments{"--no-playlist", "--newline", "--progress",
                          "--progress-template", "download:VD_PROGRESS:%(progress._percent_str)s",
                          "--paths", directory};
    if (options.mode == DownloadMode::Audio) {
        arguments << "--extract-audio" << "--audio-format" << options.audioFormat;
    } else {
        QString format = ffmpegPath.isEmpty() ? "b" : "bv*+ba/b";
        if (options.maxHeight > 0) {
            const QString limit = QString("[height<=%1]").arg(options.maxHeight);
            format = ffmpegPath.isEmpty() ? "b" + limit : "bv*" + limit + "+ba/b" + limit;
        }
        arguments << "--format" << format;
    }
    if (!ffmpegPath.isEmpty())
        arguments << "--ffmpeg-location" << ffmpegPath;
    arguments << "--" << url;
    return arguments;
}
