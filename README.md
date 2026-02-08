# NGS EST Overlay (Windows 11)

一个基于 C++17 + Win32 + GDI+ 的图片叠加工具，支持 JPG/PNG 图片在最上层窗口显示，并提供透明度、置顶、位置锁定、点击穿透与快捷键控制。

## 功能

- 打开 `PNG/JPG/JPEG` 图片
- 窗口透明度调节（整体透明度）
- 窗口置顶开关（TopMost）
- 位置锁定开关（锁定后不可拖动）
- 点击穿透开关（可透过该窗口操作下层程序）
- 图片切换（同目录内按文件名排序循环切换）
- 全局快捷键控制

## 快捷键

- `Ctrl + Alt + O`: 打开图片
- `Ctrl + Alt + Left`: 上一张图片
- `Ctrl + Alt + Right`: 下一张图片
- `Ctrl + Alt + Up`: 增加透明度（更不透明）
- `Ctrl + Alt + Down`: 降低透明度（更透明）
- `Ctrl + Alt + T`: 置顶开关
- `Ctrl + Alt + L`: 位置锁定开关
- `Ctrl + Alt + C`: 点击穿透开关
- `Ctrl + Alt + Q`: 关闭程序

## 构建

要求：

- Windows 11
- CMake 3.16+
- 支持 C++17 的编译器（Visual Studio 2022 推荐）

命令：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

生成可执行文件：

- `build/Release/ngs-est.exe`

## 运行

```powershell
.\build\Release\ngs-est.exe
```

或启动时传入图片路径：

```powershell
.\build\Release\ngs-est.exe "C:\path\to\image.png"
```
