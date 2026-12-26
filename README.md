# VideoDownloader

**An open-source, cross-platform video downloader for Windows and Linux, powered by yt-dlp and FFmpeg.**

English | [日本語](#日本語)

## Overview

VideoDownloader is a cross-platform video downloading application built with C++ and Qt 6.

It uses yt-dlp as its download engine and aims to provide a simple, intuitive, and user-friendly graphical interface.

## Features

Available features include:

- Cross-platform support for Windows and Linux
- Qt 6 graphical user interface
- Video and audio downloading powered by yt-dlp
- Media processing powered by FFmpeg
- Managed tool detection and installation
- Download progress monitoring
- Download history and settings

The project is under development. Windows runtime behavior has yet to be verified.

## Technology Stack

| Component | Technology |
|---|---|
| Programming Language | C++26 |
| GUI Framework | Qt 6 Widgets |
| Build System | CMake |
| Build Tool | Ninja |
| Download Engine | yt-dlp |
| Media Processing | FFmpeg |

## Requirements

- A C++26-compatible compiler
- CMake 3.25 or later
- Ninja
- Qt 6.5 or later with Widgets, Network and Test (for tests)

The Linux presets use `clang++-23`. The Windows presets use `clang-cl` from an MSVC developer environment with the Windows SDK. Use a Qt build compatible with the selected compiler and architecture. Ensure CMake can find Qt, for example by setting `CMAKE_PREFIX_PATH` to its installation prefix.

The application detects managed tools first, then tools on `PATH`. If tools are missing, use **Install missing tools** to download them into the application data directory. FFmpeg installation requires `tar` with ZIP or XZ support. Managed downloads currently target x86-64 and ARM64 on Windows and Linux.

yt-dlp comes from its [releases](https://github.com/yt-dlp/yt-dlp/releases). FFmpeg builds come from [FFmpeg-Builds](https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases), a distributor linked by [FFmpeg](https://ffmpeg.org/download.html). These tools have their own licenses. Audio extraction requires FFmpeg.

## Building

### Linux

```bash
cmake --preset linux-release
cmake --build --preset linux-release
./build/linux-release/VideoDownloader
```

### Windows

Run these commands in an MSVC developer command prompt with `clang-cl`, CMake, Ninja and Qt available.

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
.\build\windows-release\VideoDownloader.exe
```

Debug presets are available as `linux-debug` and `windows-debug`. Enter a URL and save directory, choose video or audio options, then select **Download**. The history contains completed downloads.

The interface uses larger text, translucent panels and gradient lighting inspired by glass. The effect is drawn by Qt Widgets and does not use native macOS Liquid Glass.

### Tests

```bash
ctest --test-dir build/linux-release --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py'
```

Configure with `-DBUILD_TESTING=OFF` to omit Qt Test.

### Packaging

To include Qt runtime files in a package, configure with `VIDEODOWNLOADER_DEPLOY_QT` enabled. Build and package on the target operating system.

```bash
cmake --preset linux-release -DVIDEODOWNLOADER_DEPLOY_QT=ON
cmake --build --preset linux-release
cpack --config build/linux-release/CPackConfig.cmake -B build/packages
```

On Windows use the corresponding Windows preset and configuration path. Packages exclude yt-dlp and FFmpeg, which the application manages at runtime.

### Windows installer and winget

Run the **Windows package** GitHub Actions workflow with a release tag matching the CMake project version, currently `v0.1.0`. It builds and tests an x64 installer with Inno Setup and uploads the installer and three winget manifests as a workflow artifact. The workflow does not publish a GitHub release or submit to winget.

The application version comes from `project(VERSION ...)` in `CMakeLists.txt`. The generator uses that version for `PackageVersion` and the release tag, and computes `InstallerSha256` from the actual installer. `ManifestVersion` is independently set to `1.12.0`, the supported schema selected for these manifests.

Publish the installer with the matching filename on the corresponding GitHub release, then validate the extracted manifest directory on Windows before submitting it to `microsoft/winget-pkgs`.

```powershell
winget validate --manifest .\manifests\s\smizu-clang\VideoDownloader\0.1.0
```

For a local Windows build, configure with `-DVIDEODOWNLOADER_DEPLOY_QT=ON`, install to a staging directory with `cmake --install`, and compile `packaging/windows/VideoDownloader.iss` with Inno Setup using `AppVersion` and `StageDir` definitions. The manifest generator is `packaging/winget/generate_manifest.py`.

### Release packages for winget and Ubuntu PPA

Run **Prepare release packages** in GitHub Actions. Supply the matching release tag, public maintainer name and email, and PPA revision. The workflow first runs the Linux and Windows test suite, then builds and tests the Ubuntu package and prepares the Windows installer. Successful runs provide both artifacts. The Windows job validates the manifests against the winget schemas and also runs `winget validate` when available.

The PPA target is Ubuntu 26.04 LTS (`resolute`). The source artifact uses Debian source format `3.0 (quilt)` and a version such as `0.1.0-1~ppa1~resolute1`. Increase the PPA revision for another upload of the same upstream version. The source files are unsigned. The maintainer must sign the source upload with their Launchpad identity before submitting it to their PPA. Publish the matching Windows installer to the GitHub release before submitting the winget manifests. The workflow does not upload to Launchpad or submit a winget pull request.

To prepare a source tree locally, use your public maintainer details in place of the example.

```bash
python3 packaging/ppa/prepare_source.py --output build/ppa --tag v0.1.0 --maintainer-name 'Your Name' --maintainer-email 'you@example.com'
cd build/ppa/videodownloader-0.1.0
dpkg-buildpackage -S -us -uc -sa
```

The application icon is in `resources/VideoDownloader.svg`. Run `python3 packaging/generate_icons.py` from the repository root to regenerate the PNG and ICO files.

## Project Structure

```text
VideoDownloader/
├── .github/
│   └── workflows/
├── packaging/
├── resources/
├── src/
│   ├── app/
│   ├── backend/
│   ├── download/
│   ├── settings/
│   ├── ui/
│   └── utils/
├── tests/
├── CMakeLists.txt
├── CMakePresets.json
├── LICENSE
├── README.md
└── .gitignore
```

## License

This project is licensed under the Apache License 2.0. See the [LICENSE](LICENSE) file for details.

---

# 日本語

**yt-dlp と FFmpeg を利用した、Windows / Linux 対応のオープンソース動画ダウンローダーです。**

## 概要

VideoDownloader は、C++ と Qt 6 を使用して開発するクロスプラットフォームの動画ダウンロードアプリケーションです。

yt-dlp をダウンロードエンジンとして利用し、シンプルで直感的に操作できるGUIの提供を目指しています。

## 主な機能

実装済みの機能：

- Windows / Linux 対応
- Qt 6 によるグラフィカルユーザーインターフェース
- yt-dlp による動画・音声のダウンロード
- FFmpeg によるメディア処理
- 依存ツールの検出とアプリ管理版の取得
- ダウンロード進捗の表示
- ダウンロード履歴・設定管理

※ 現在開発中です。

## 技術スタック

| 項目 | 技術 |
|---|---|
| プログラミング言語 | C++26 |
| GUIフレームワーク | Qt 6 Widgets |
| ビルドシステム | CMake |
| ビルドツール | Ninja |
| ダウンロードエンジン | yt-dlp |
| メディア処理 | FFmpeg |

## 必要環境

- C++26 対応コンパイラ
- CMake 3.25 以上
- Ninja
- Qt 6.5 以上の Widgets、Network、Test（テスト用）

Linux の preset は `clang++-23` を使用します。Windows の preset は Windows SDK を含む MSVC 開発環境の `clang-cl` を使用します。コンパイラとアーキテクチャに対応した Qt を用意してください。Qt を検出できない場合は、インストール先を `CMAKE_PREFIX_PATH` に設定してください。

yt-dlp と FFmpeg はアプリ管理版を優先し、次に `PATH` を確認します。未検出の場合は **Install missing tools** でアプリのデータディレクトリに取得できます。FFmpeg の展開には ZIP または XZ に対応した `tar` が必要です。取得機能の対象は Windows / Linux の x86-64 と ARM64 です。

取得元は [yt-dlp のリリース](https://github.com/yt-dlp/yt-dlp/releases)と、[FFmpeg の配布ページ](https://ffmpeg.org/download.html)から案内される [FFmpeg-Builds](https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases) です。各ツールには独自のライセンスがあります。音声抽出には FFmpeg が必要です。

## ビルド方法

### Linux

```bash
cmake --preset linux-release
cmake --build --preset linux-release
./build/linux-release/VideoDownloader
```

### Windows

`clang-cl`、CMake、Ninja、Qt を利用できる MSVC 開発者コマンドプロンプトで実行します。

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
.\build\windows-release\VideoDownloader.exe
```

Debug 用の `linux-debug` と `windows-debug` も利用できます。URL と保存先を入力し、動画または音声の設定を選んで **Download** を押します。完了したダウンロードは履歴から選択できます。

### パッケージ作成

Qt の実行時ファイルを含める場合は `VIDEODOWNLOADER_DEPLOY_QT` を有効にします。対象 OS 上でビルドとパッケージ作成を実行してください。

```bash
cmake --preset linux-release -DVIDEODOWNLOADER_DEPLOY_QT=ON
cmake --build --preset linux-release
cpack --config build/linux-release/CPackConfig.cmake -B build/packages
```

Windows では Windows 用 preset とパスを使用します。yt-dlp と FFmpeg は実行時に管理するため、パッケージには含みません。

### テスト

```bash
ctest --test-dir build/linux-release --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py'
```

`-DBUILD_TESTING=OFF` で Qt Test を省略できます。UI は Qt Widgets で半透明のパネルと光のグラデーションを描画します。

### Windows インストーラーと winget

GitHub Actions の **Windows package** を、CMake のアプリバージョンに対応するタグ（現在 `v0.1.0`）で手動実行します。x64 インストーラーと winget の 3 ファイルが artifact に保存されます。リリース公開と winget への申請は自動実行しません。

`PackageVersion` は `CMakeLists.txt` の `project(VERSION ...)` と一致します。`InstallerSha256` は生成したインストーラーから計算します。YAML 仕様の `ManifestVersion` は別に `1.12.0` を指定しています。

インストーラーを対応する GitHub Release に同じファイル名で公開した後、Windows で検証します。

```powershell
winget validate --manifest .\manifests\s\smizu-clang\VideoDownloader\0.1.0
```

### winget と Ubuntu PPA の配布物を準備する

GitHub Actions の **Prepare release packages** を実行し、リリースタグ、公開するメンテナー名とメール、PPA revision を入力します。Linux と Windows のテスト成功後、Ubuntu パッケージのビルドとテストを行い、Windows インストーラーと winget マニフェストを生成します。成功すると両方の artifact を取得できます。

PPA の対象は Ubuntu 26.04 LTS（`resolute`）です。ソース形式は `3.0 (quilt)`、バージョン例は `0.1.0-1~ppa1~resolute1` です。同じアプリバージョンを再投稿する場合は PPA revision を増やしてください。生成物は未署名です。Launchpad への投稿前にメンテナーの登録済み ID で署名してください。winget 申請前には Windows インストーラーを対応する GitHub Release に公開してください。

このワークフローは配布物を作成します。Launchpad への投稿と winget への申請は実行しません。アイコンは `resources/VideoDownloader.svg` にあり、`python3 packaging/generate_icons.py` で PNG と ICO を再生成できます。

## ライセンス

Apache License 2.0 のもとで公開しています。詳細は [LICENSE](LICENSE) を参照してください。
