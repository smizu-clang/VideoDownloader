#include "backend/ToolDetector.h"
#include "backend/ToolInstaller.h"
#include "download/DownloadArguments.h"
#include "download/DownloadController.h"
#include "settings/SettingsStore.h"
#include "ui/MainWindow.h"

#include <QLabel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class VideoDownloaderTests final : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(temporary_.isValid());
        QCoreApplication::setOrganizationName("VideoDownloaderTests");
        QCoreApplication::setApplicationName("VideoDownloaderTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temporary_.path());
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QSettings settings;
        settings.clear();
    }

    void urls()
    {
        QVERIFY(DownloadArguments::validUrl("https://example.com/watch?v=1"));
        QVERIFY(DownloadArguments::validUrl("http://example.com/video"));
        QVERIFY(!DownloadArguments::validUrl("file:///tmp/video"));
        QVERIFY(!DownloadArguments::validUrl("https://"));
        QVERIFY(!DownloadArguments::validUrl("--help"));
    }

    void videoArguments()
    {
        const auto args = DownloadArguments::build("https://example.com/v", "C:/My Videos",
                                                   {DownloadMode::Video, 720, "best"}, "C:/Tools/ffmpeg.exe");
        QCOMPARE(args.at(args.indexOf("--paths") + 1), QString("C:/My Videos"));
        QCOMPARE(args.at(args.indexOf("--format") + 1), QString("bv*[height<=720]+ba/b[height<=720]"));
        QCOMPARE(args.at(args.indexOf("--ffmpeg-location") + 1), QString("C:/Tools/ffmpeg.exe"));
        QCOMPARE(args.at(args.size() - 2), QString("--"));
        QCOMPARE(args.last(), QString("https://example.com/v"));

        const auto withoutFfmpeg = DownloadArguments::build("https://example.com/v", "/tmp", {}, {});
        QCOMPARE(withoutFfmpeg.at(withoutFfmpeg.indexOf("--format") + 1), QString("b"));
        QVERIFY(!withoutFfmpeg.contains("--ffmpeg-location"));
    }

    void audioArguments()
    {
        const auto args = DownloadArguments::build("https://example.com/v", "/tmp",
                                                   {DownloadMode::Audio, 0, "mp3"}, "/usr/bin/ffmpeg");
        QVERIFY(args.contains("--extract-audio"));
        QCOMPARE(args.at(args.indexOf("--audio-format") + 1), QString("mp3"));
        QVERIFY(!args.contains("--format"));
    }

    void preferencesAndHistory()
    {
        SettingsStore store;
        store.savePreferences({temporary_.path(), {DownloadMode::Audio, 720, "mp3"}});
        const auto preferences = store.preferences();
        QCOMPARE(preferences.directory, temporary_.path());
        QCOMPARE(preferences.options.mode, DownloadMode::Audio);
        QCOMPARE(preferences.options.maxHeight, 720);
        QCOMPARE(preferences.options.audioFormat, QString("mp3"));
        store.addHistory("https://example.com/1", temporary_.path());
        store.addHistory("https://example.com/2", temporary_.path());
        const auto history = store.history();
        QCOMPARE(history.size(), 2);
        QCOMPARE(history.first().url, QString("https://example.com/2"));
        QVERIFY(history.first().date.isValid());
    }

    void glassWindow()
    {
        ToolDetector detector;
        ToolInstaller installer;
        DownloadController downloads;
        MainWindow window(detector, installer, downloads);
        window.show();
        QCoreApplication::processEvents();
        const auto* title = window.findChild<QLabel*>("title");
        QVERIFY(title);
        QVERIFY(title->font().pointSizeF() >= 24);
        const QPixmap preview = window.grab();
        QVERIFY(!preview.isNull());
        const QString previewPath = qEnvironmentVariable("VIDEO_DOWNLOADER_UI_PREVIEW");
        if (!previewPath.isEmpty())
            QVERIFY(preview.save(previewPath));
    }

private:
    QTemporaryDir temporary_;
};

QTEST_MAIN(VideoDownloaderTests)
#include "VideoDownloaderTests.moc"
