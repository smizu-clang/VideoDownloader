#include "../ui/MainWindow.h"
#include "../download/DownloadController.h"
#include "../backend/ToolInstaller.h"

#include <QApplication>
#include <QFont>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName("VideoDownloader");
    application.setOrganizationName("VideoDownloader");
    application.setWindowIcon(QIcon(":/icons/VideoDownloader.png"));
    application.setDesktopFileName("videodownloader");
    QFont font = application.font();
    font.setPointSizeF(14);
    application.setFont(font);

    ToolDetector detector;
    ToolInstaller installer;
    DownloadController downloads;
    MainWindow window(detector, installer, downloads);
    window.show();
    return application.exec();
}
