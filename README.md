# VideoDownloader

**An open-source, cross-platform video downloader for Windows and Linux, powered by yt-dlp and FFmpeg.**

English | [日本語](#日本語)

## Overview

VideoDownloader is a cross-platform video downloading application built with C++ and Qt 6.

It uses yt-dlp as its download engine and aims to provide a simple, intuitive, and user-friendly graphical interface.

## Features

Planned features include:

- Cross-platform support for Windows and Linux
- Qt 6 graphical user interface
- Video and audio downloading powered by yt-dlp
- Media processing powered by FFmpeg
- Automatic dependency detection and management
- Download progress monitoring
- Download history and settings

*This project is currently under development.*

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
- Qt 6 Widgets

yt-dlp and FFmpeg are planned to be managed as runtime dependencies.

## Building

### Linux

```bash
cmake --preset linux-release
cmake --build --preset linux-release
```

*The application source code is currently under development.*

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

実装予定の機能：

- Windows / Linux 対応
- Qt 6 によるグラフィカルユーザーインターフェース
- yt-dlp による動画・音声のダウンロード
- FFmpeg によるメディア処理
- 依存関係の自動検出・管理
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
- Qt 6 Widgets

yt-dlp と FFmpeg は実行時依存関係として管理する予定です。

## ビルド方法

### Linux

```bash
cmake --preset linux-release
cmake --build --preset linux-release
```

※ アプリケーション本体は現在開発中です。

## ライセンス

Apache License 2.0 のもとで公開しています。詳細は [LICENSE](LICENSE) を参照してください。