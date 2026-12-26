#include "MainWindow.h"
#include "GlassSurface.h"

#include "../download/DownloadController.h"
#include "../backend/ToolInstaller.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace {
class GlassComboBox final : public QComboBox
{
public:
    using QComboBox::QComboBox;

protected:
    void paintEvent(QPaintEvent* event) override
    {
        QComboBox::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(isEnabled() ? QColor("#c6d8ee") : QColor("#8495ac"));
        const QPointF center(width() - 17, height() / 2.0);
        QPolygonF arrow;
        arrow << center + QPointF(-5, -2) << center + QPointF(5, -2) << center + QPointF(0, 3);
        painter.drawPolygon(arrow);
    }
};

QVBoxLayout* addPanel(QVBoxLayout* parent, const QString& title)
{
    auto* panel = new QFrame;
    panel->setObjectName("glassPanel");
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(22, 18, 22, 20);
    layout->setSpacing(12);
    auto* heading = new QLabel(title, panel);
    heading->setObjectName("sectionTitle");
    layout->addWidget(heading);
    parent->addWidget(panel);
    return layout;
}

QString describeTool(const QString& name, const ToolInfo& info)
{
    if (!info.available())
        return name + QObject::tr(": unavailable");
    const QString source = info.source == ToolSource::Managed ? QObject::tr("managed") : QObject::tr("system");
    const QString version = name == "FFmpeg" ? info.version.section(' ', 0, 2) : info.version;
    return name + ": " + version + " (" + source + ")";
}
}

MainWindow::MainWindow(ToolDetector& detector, ToolInstaller& installer, DownloadController& downloads, QWidget* parent)
    : QMainWindow(parent), detector_(detector), installer_(installer), downloads_(downloads)
{
    setWindowTitle(tr("VideoDownloader"));
    resize(960, 820);
    setMinimumSize(700, 700);

    auto* content = new GlassSurface(this);
    content->setStyleSheet(GlassSurface::styleSheet());
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(16);
    auto* title = new QLabel(tr("VideoDownloader"), content);
    title->setObjectName("title");
    layout->addWidget(title);
    auto* subtitle = new QLabel(tr("Download videos and audio in your workspace"), content);
    subtitle->setObjectName("subtitle");
    layout->addWidget(subtitle);
    auto* optionsPanel = addPanel(layout, tr("Download settings"));
    form_ = new QFormLayout;
    auto* form = form_;
    form->setHorizontalSpacing(20);
    form->setVerticalSpacing(12);
    url_ = new QLineEdit(content);
    url_->setPlaceholderText(tr("https://"));
    form->addRow(tr("Video URL"), url_);

    auto* folderRow = new QHBoxLayout;
    directory_ = new QLineEdit(content);
    QString initialFolder = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (!QDir(initialFolder).exists())
        initialFolder = QDir::homePath();
    directory_->setText(QDir::toNativeSeparators(initialFolder));
    browse_ = new QPushButton(tr("Browse…"), content);
    folderRow->addWidget(directory_);
    folderRow->addWidget(browse_);
    form->addRow(tr("Save to"), folderRow);
    mode_ = new GlassComboBox(content);
    mode_->addItem(tr("Video"), static_cast<int>(DownloadMode::Video));
    mode_->addItem(tr("Audio"), static_cast<int>(DownloadMode::Audio));
    quality_ = new GlassComboBox(content);
    quality_->addItem(tr("Best available"), 0);
    for (const int height : {2160, 1440, 1080, 720, 480, 360})
        quality_->addItem(QString::number(height) + "p", height);
    audioFormat_ = new GlassComboBox(content);
    for (const QString& format : {QString("best"), QString("mp3"), QString("m4a"), QString("opus")})
        audioFormat_->addItem(format, format);
    form->addRow(tr("Mode"), mode_);
    form->addRow(tr("Maximum video height"), quality_);
    form->addRow(tr("Audio format"), audioFormat_);
    const AppPreferences preferences = settings_.preferences();
    if (QDir(preferences.directory).exists())
        directory_->setText(QDir::toNativeSeparators(preferences.directory));
    mode_->setCurrentIndex(mode_->findData(static_cast<int>(preferences.options.mode)));
    if (const int index = quality_->findData(preferences.options.maxHeight); index >= 0)
        quality_->setCurrentIndex(index);
    if (const int index = audioFormat_->findData(preferences.options.audioFormat); index >= 0)
        audioFormat_->setCurrentIndex(index);
    optionsPanel->addLayout(form);

    auto* toolsPanel = addPanel(layout, tr("Media tools"));
    auto* toolRow = new QHBoxLayout;
    tools_ = new QLabel(content);
    tools_->setWordWrap(true);
    refresh_ = new QPushButton(tr("Detect tools"), content);
    install_ = new QPushButton(tr("Install missing tools"), content);
    toolRow->addWidget(tools_, 1);
    toolRow->addWidget(refresh_);
    toolRow->addWidget(install_);
    toolsPanel->addLayout(toolRow);

    auto* activityPanel = addPanel(layout, tr("Activity"));
    layout->setStretchFactor(activityPanel->parentWidget(), 1);
    auto* actionRow = new QHBoxLayout;
    start_ = new QPushButton(tr("Download"), content);
    start_->setObjectName("primary");
    cancel_ = new QPushButton(tr("Cancel"), content);
    history_ = new QPushButton(tr("History"), content);
    actionRow->addWidget(start_);
    actionRow->addWidget(cancel_);
    actionRow->addWidget(history_);
    actionRow->addStretch();
    activityPanel->addLayout(actionRow);
    progress_ = new QProgressBar(content);
    progress_->setValue(0);
    activityPanel->addWidget(progress_);
    log_ = new QPlainTextEdit(content);
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(1000);
    log_->setMinimumHeight(90);
    activityPanel->addWidget(log_, 1);
    setCentralWidget(content);

    connect(browse_, &QPushButton::clicked, this, [this] {
        const QString selected = QFileDialog::getExistingDirectory(this, tr("Choose save directory"), directory_->text());
        if (!selected.isEmpty())
            directory_->setText(QDir::toNativeSeparators(selected));
    });
    connect(refresh_, &QPushButton::clicked, this, &MainWindow::detectTools);
    connect(install_, &QPushButton::clicked, this, [this] {
        installing_ = true;
        updateControls();
        installer_.install(!ytDlp_.available(), !ffmpeg_.available());
    });
    connect(&installer_, &ToolInstaller::message, log_, &QPlainTextEdit::appendPlainText);
    connect(&installer_, &ToolInstaller::finished, this, [this] {
        installing_ = false;
        detectTools();
    });
    connect(mode_, &QComboBox::currentIndexChanged, this, [this] { updateControls(); });
    connect(&detector_, &ToolDetector::toolsReady, this, [this](const ToolInfo& ytDlp, const ToolInfo& ffmpeg) {
        ytDlp_ = ytDlp;
        ffmpeg_ = ffmpeg;
        detecting_ = false;
        tools_->setText(describeTool("yt-dlp", ytDlp_) + " | " + describeTool("FFmpeg", ffmpeg_));
        updateControls();
    });
    connect(start_, &QPushButton::clicked, this, [this] {
        const DownloadOptions options{static_cast<DownloadMode>(mode_->currentData().toInt()),
                                      quality_->currentData().toInt(), audioFormat_->currentData().toString()};
        activeUrl_ = url_->text().trimmed();
        activeDirectory_ = QDir::fromNativeSeparators(directory_->text());
        downloads_.start(activeUrl_, activeDirectory_, options, ytDlp_, ffmpeg_);
    });
    connect(cancel_, &QPushButton::clicked, &downloads_, &DownloadController::cancel);
    connect(history_, &QPushButton::clicked, this, &MainWindow::showHistory);
    connect(&downloads_, &DownloadController::runningChanged, this, [this](bool running) {
        running_ = running;
        updateControls();
    });
    connect(&downloads_, &DownloadController::progressChanged, progress_, &QProgressBar::setValue);
    connect(&downloads_, &DownloadController::message, log_, &QPlainTextEdit::appendPlainText);
    connect(&downloads_, &DownloadController::completed, this, [this](bool success, bool cancelled) {
        if (success)
            settings_.addHistory(activeUrl_, activeDirectory_);
        log_->appendPlainText(cancelled ? tr("Download cancelled.") : success ? tr("Download completed.") : tr("Download failed."));
        if (closing_)
            close();
    });
    detectTools();
}

void MainWindow::detectTools()
{
    detecting_ = true;
    tools_->setText(tr("Detecting tools…"));
    updateControls();
    detector_.detect();
}

void MainWindow::updateControls()
{
    const bool audio = mode_->currentData().toInt() == static_cast<int>(DownloadMode::Audio);
    form_->setRowVisible(quality_, !audio);
    form_->setRowVisible(audioFormat_, audio);
    start_->setEnabled(!running_ && !detecting_ && !installing_ && ytDlp_.available() && (!audio || ffmpeg_.available()));
    cancel_->setEnabled(running_);
    refresh_->setEnabled(!running_ && !detecting_ && !installing_);
    install_->setEnabled(!running_ && !detecting_ && !installing_ && (!ytDlp_.available() || !ffmpeg_.available()));
    url_->setEnabled(!running_);
    directory_->setEnabled(!running_);
    browse_->setEnabled(!running_);
    history_->setEnabled(!running_);
    mode_->setEnabled(!running_);
    quality_->setEnabled(!running_ && !audio);
    audioFormat_->setEnabled(!running_ && audio);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (running_) {
        closing_ = true;
        downloads_.cancel();
        event->ignore();
        return;
    }
    savePreferences();
    QMainWindow::closeEvent(event);
}

void MainWindow::savePreferences()
{
    settings_.savePreferences({QDir::fromNativeSeparators(directory_->text()),
                              {static_cast<DownloadMode>(mode_->currentData().toInt()),
                               quality_->currentData().toInt(), audioFormat_->currentData().toString()}});
}

void MainWindow::showHistory()
{
    const auto entries = settings_.history();
    if (entries.isEmpty()) {
        log_->appendPlainText(tr("No download history yet."));
        return;
    }
    QStringList labels;
    for (const auto& entry : entries)
        labels << entry.date.toLocalTime().toString(Qt::ISODate) + "  " + entry.url;
    bool selected = false;
    const QString label = QInputDialog::getItem(this, tr("Download history"), tr("Select a download"), labels, 0, false, &selected);
    const qsizetype index = labels.indexOf(label);
    if (selected && index >= 0) {
        url_->setText(entries[index].url);
        directory_->setText(QDir::toNativeSeparators(entries[index].directory));
    }
}
