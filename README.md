# ngs-look-overlay (Windows 11)

一个基于 C++17 + Win32 + GDI+ 的图片叠加工具，面向 PSO2 NGS 捏人场景，用于将参考图透明叠加在最上层窗口，方便对照调节参数。

## 功能

- 打开 `PNG/JPG/JPEG` 图片
- 调节窗口透明度（0-255）
- 置顶开关（TopMost）
- 位置锁定开关（锁定后不可拖动）
- 点击穿透开关（窗口保持显示，但鼠标操作下层程序）
- 同目录图片循环切换（按文件名排序）
- 全局快捷键控制

## 快捷键

- `Ctrl + Alt + O`: 打开图片
- `Ctrl + Alt + Left`: 上一张
- `Ctrl + Alt + Right`: 下一张
- `Ctrl + Alt + Up`: 增加不透明度
- `Ctrl + Alt + Down`: 降低不透明度
- `Ctrl + Alt + T`: 置顶开关
- `Ctrl + Alt + L`: 位置锁定开关
- `Ctrl + Alt + C`: 点击穿透开关
- `Ctrl + Alt + Q`: 关闭程序

## 构建

要求：

- Windows 11
- CMake 3.16+
- 支持 C++17 的编译器（推荐 Visual Studio 2022）

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

可执行文件：

- `build/Release/ngs-est.exe`

## 运行

```powershell
.\build\Release\ngs-est.exe
```

启动时传入图片路径：

```powershell
.\build\Release\ngs-est.exe "C:\path\to\image.png"
```
