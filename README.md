# ngs-look-overlay

PSO2 NGS character-creation reference overlay tool for Windows 11 (amd64).

## 中文

### 简介
`ngs-look-overlay` 是一个基于 C++17 + Win32 + GDI+ 的参考图叠加工具，适合 PSO2 NGS 捏人对照。

### 功能
- 打开 `PNG/JPG/JPEG` 图片
- 调节透明度（0-100）
- 可拖动透明度滑条 + 数字输入框（0-100，同步）
- 置顶开关（TopMost）
- 位置锁定开关（锁定后不可拖动）
- 点击穿透开关（窗口保持显示，鼠标操作下层程序）
- 同目录图片循环切换（按文件名排序）
- 隐藏/显示图片以外 UI（如透明度条与数字框）

### 快捷键
- `Ctrl + F12`：打开图片
- `Ctrl + Alt + Left`：上一张
- `Ctrl + Alt + Right`：下一张
- `Ctrl + Alt + Up`：增加不透明度
- `Ctrl + Alt + Down`：降低不透明度
- `Ctrl + Alt + T`：置顶开关
- `Ctrl + Alt + L`：位置锁定开关
- `Ctrl + Alt + C`：点击穿透开关
- `Ctrl + Alt + H`：隐藏/显示 UI（仅保留图片）
- `Ctrl + Alt + Q`：退出程序

## English

### Overview
`ngs-look-overlay` is a C++17 + Win32 + GDI+ image overlay tool for PSO2 NGS character creation reference matching.

### Features
- Open `PNG/JPG/JPEG` images
- Opacity control (0-100)
- Draggable opacity slider + editable numeric box (0-100, synchronized)
- Always-on-top toggle
- Position lock toggle (disable dragging)
- Click-through toggle (keep overlay visible while interacting with apps below)
- Cycle images in current folder (sorted by filename)
- Toggle non-image UI visibility (slider, numeric box)

### Hotkeys
- `Ctrl + F12`: Open image
- `Ctrl + Alt + Left`: Previous image
- `Ctrl + Alt + Right`: Next image
- `Ctrl + Alt + Up`: Increase opacity
- `Ctrl + Alt + Down`: Decrease opacity
- `Ctrl + Alt + T`: Toggle topmost
- `Ctrl + Alt + L`: Toggle position lock
- `Ctrl + Alt + C`: Toggle click-through
- `Ctrl + Alt + H`: Toggle UI visibility (image-only mode)
- `Ctrl + Alt + Q`: Quit

## 日本語

### 概要
`ngs-look-overlay` は、PSO2 NGS のキャラクリ比較用に使える C++17 + Win32 + GDI+ ベースの画像オーバーレイツールです。

### 主な機能
- `PNG/JPG/JPEG` 画像を読み込み
- 透明度調整（0-100）
- ドラッグ可能な透明度スライダー + 数値入力欄（0-100、同期）
- 最前面表示の切り替え
- 位置ロックの切り替え（ドラッグ無効化）
- クリック透過の切り替え（表示維持したまま背面アプリを操作）
- 同一フォルダ内画像の循環切替（ファイル名順）
- 画像以外 UI（スライダー・数値欄）の表示/非表示

### ショートカット
- `Ctrl + F12`：画像を開く
- `Ctrl + Alt + Left`：前の画像
- `Ctrl + Alt + Right`：次の画像
- `Ctrl + Alt + Up`：不透明度を上げる
- `Ctrl + Alt + Down`：不透明度を下げる
- `Ctrl + Alt + T`：最前面表示の切替
- `Ctrl + Alt + L`：位置ロックの切替
- `Ctrl + Alt + C`：クリック透過の切替
- `Ctrl + Alt + H`：UI の表示/非表示（画像のみ表示）
- `Ctrl + Alt + Q`：終了

## Build (Windows 11 amd64)

Requirements:
- Windows 11
- CMake 3.16+
- Visual Studio 2026 (v18) C++ toolchain

```powershell
cmake -S . -B build-vs2026 -G "Visual Studio 18 2026" -A x64
cmake --build build-vs2026 --config Release --parallel
```

Output binary:
- `build-vs2026/Release/ngs-est.exe`
