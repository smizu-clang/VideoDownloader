#pragma once

#include "../backend/ToolDetector.h"
#include "../settings/SettingsStore.h"

#include <QMainWindow>

class QCloseEvent;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class DownloadController;
class ToolInstaller;

class MainWindow final : public QMainWindow
{
public:
    MainWindow(ToolDetector& detector, ToolInstaller& installer, DownloadController& downloads, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void updateControls();
    void detectTools();
    void savePreferences();
    void showHistory();

    ToolDetector& detector_;
    ToolInstaller& installer_;
    DownloadController& downloads_;
    SettingsStore settings_;
    QString activeUrl_;
    QString activeDirectory_;
    ToolInfo ytDlp_;
    ToolInfo ffmpeg_;
    QLineEdit* url_;
    QLineEdit* directory_;
    QFormLayout* form_;
    QComboBox* mode_;
    QComboBox* quality_;
    QComboBox* audioFormat_;
    QLabel* tools_;
    QPlainTextEdit* log_;
    QProgressBar* progress_;
    QPushButton* start_;
    QPushButton* cancel_;
    QPushButton* refresh_;
    QPushButton* install_;
    QPushButton* browse_;
    QPushButton* history_;
    bool detecting_ = false;
    bool installing_ = false;
    bool running_ = false;
    bool closing_ = false;
};
