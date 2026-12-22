# DDL(Deadline) 管理器

[English](README.md) | 简体中文

一个简单的命令行工具，用于管理你的 DDL（Deadline）

[![build](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml/badge.svg)](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml)

⚠️ **注意** : 在 Linux 和 MacOS 中完全支持中文。但是在 Windows 中，如果你的 Windows 用户名包含中文字符，程序可能无法正常工作。（由于使用了 CLI11 库且 ensure_utf8，所以 ddl 的标题和标签中可以包含中文字符）

## 下载
请从 [**release 页面**](https://github.com/Enderman-zxy/ddl/releases) 下载最新的 release
| 操作系统 | 文件 |
| --- | --- |
| Linux | ddl-Linux-X64 |
| Windows | ddl-Windows-X64.exe |
| MacOS | ddl-macOS-ARM64 |
**注意**: 不要双击可执行文件来运行它，请在终端或命令提示符中运行它，尤其是在 Windows 中，否则程序将无法正常工作。

## 支持的操作系统（已编译，但未在 MacOS 上测试）
- Linux
- Windows
- MacOS

## 快速开始
⚠️**注意**: 如果你自己编译项目，请在 Linux 或 MacOS 中使用 `./build/ddl`，在 Windows 中使用 `build\ddl.exe` 来运行程序。如果你从 release 页面下载了 release，请在 Linux 或 MacOS 中将其重命名为 `ddl`，在 Windows 中将其重命名为 `ddl.exe`，并将其放在 PATH 中的目录中，然后在 Linux 或 MacOS 中使用 `ddl`，在 Windows 中使用 `ddl.exe` 来运行程序，而不是在 Linux 或 MacOS 中使用 `./build/ddl`，或在 Windows 中使用 `build\ddl.exe`。

命令的常见说明：
- `[]` 中的内容表示它们是可选的。
- `""` 是在 DDL 标题和标签中包含空格或 `\` 时所必需的。对于没有空格或 `\` 的标题，则不需要 `""`。
- `--silent` 或 `-q` 是一个可选参数，可用于 `add`、`done` 和 `remove` 命令。如果使用，程序在命令成功执行时将不会打印 "Succeed"。在 `add` 命令中，你添加的 ddl 的信息仍然会被打印出来。但是，这个选项在 `list` 命令中不支持。
- 以下命令中的中文如“标题”“标签”仅用于说明，实际使用时请使用英文。

### add 命令
在 Linux 或 MacOS 中：
```bash
./build/ddl add "ddl 标题" --due "yyyy-mm-dd" [--tag "标签"] [--silent]/[-q]
```
在 Windows 中：
```powershell
build\ddl.exe add "ddl 标题" --due "yyyy-mm-dd" [--tag "标签"] [--silent]/[-q]
```
- 如果命令没有 `--tag` 和标签，则默认标签将为 `Undetermined`。

### list 命令
在 Linux 或 MacOS 中：
``` bash
./build/ddl list [--tag "标签"]/[--due yyyy-mm-dd] [--sort id/deadline/status]
```
或者
``` bash
./build/ddl list [--sort id/deadline/status]
```
在 Windows 中：
``` powershell
build\ddl.exe list [--tag "标签"]
```
或者
``` powershell
build\ddl.exe list [--sort id/deadline/status]
```
- `标签` 是你想要列出的 DDL 的标签，例如：`math`、`cs`、`project` 等。
- `yyyy-mm-dd` 是你想要列出的 DDL 的截止日期，例如：`2024-06-30`、`2024-07-01` 等。
- sort 可以是 `id`、`deadline` 或 `status`。默认排序方式是按 `id` 排序。

### done 命令
在 Linux 或 MacOS 中：
``` bash
./build/ddl done --id id [--silent]/[-q]
```
在 Windows 中：
```powershell
build\ddl.exe done --id id [--silent]/[-q]
```
- `id` 是你想要标记为已完成的 DDL 的 id。

### remove 命令
在 Linux 或 MacOS 中：
``` bash
./build/ddl remove --id id [--silent]/[-q]
```
或者
``` bash
./build/ddl remove --done [--silent]/[-q]
```
在 Windows 中：
```powershell
build\ddl.exe remove --id id
```
或者
```powershell
build\ddl.exe remove --done
```
- `id` 是你想要删除的 DDL 的 id。如果这个 DDL 已经被标记为完成，删除时将不会提示确认。如果这个 DDL 没有被标记为完成，删除时将会提示确认。
- `--done` 是删除所有已完成的 DDL 的选项（没有提示确认）。

### theme 命令
在 Linux 或 MacOS 中：
``` bash
./build/ddl theme
```
在 Windows 中：
```powershell
build\ddl.exe theme
```
支持的颜色：红、橙、黄、绿、蓝、品红、紫、青、灰。默认主题：
- 已完成: 灰色
- 逾期: 品红色
- 今天: 橙色
- 未来: 绿色

如果你想要添加其他颜色，请提交 pull request、issue 或直接联系我。感谢你的贡献。

### change 命令
在 Linux 或 MacOS 中：
``` bash
./build/ddl change --id id [--title "新标题"] [--due "新截止日期"] [--tag "新标签"] [--silent]/[-q]
```
在 Windows 中：
```powershell
build\ddl.exe change --id id [--title "新标题"] [--due "新截止日期"] [--tag "新标签"] [--silent]/[-q]
```
- title、due 和 tag 是可选的，但至少需要其中一个。它们可以以任意顺序组合在一起。


## 文件存储
所有的 DDL 将会被保存在 Linux 的 `~/.ddl/data.json` 文件中，或者 Windows 的 `C:\Users\<username>\.ddl\data.json` 文件中，其中 `<username>` 是你在系统中的用户名。
你的主题配置将会被保存在与 `data.json` 相同目录下的 `theme_config.json` 文件中。这个文件只有在你运行 `theme` 命令并设置了主题后才会被创建。如果你想要将主题重置为默认主题，请删除这个文件。

## 构建（如果你想自己编译项目）
**环境要求**
- C++17
- GCC >= 7.0
- Clang >= 5.0
- MSVC >= VS 2017 15.7
- cmake >= 3.20

⚠️**注意**: 如果在 Windows 中使用 MSVC 编译器进行编译，虽然可以成功，但程序中会出现一些问题，退出码为 0xC0000005。因此建议在 Windows 中使用 MinGW 编译器进行编译。同时也欢迎提交 pull request 来修复 MSVC 编译器导致的问题。感谢你的贡献。

1. 如果你已经安装了 cmake，你可以使用以下命令来构建项目：
在 Linux 或 MacOS 中：
``` bash
cmake -B build && cmake --build build
```
在 Windows 中，如果你安装了 Visual Studio，你可以在 PowerShell 中使用以下命令来构建项目：
```powershell
cmake -B build
cmake --build build
```
如果你没有安装 Visual Studio，你可以在 PowerShell 中使用以下命令来构建项目（确保你已经安装了 MinGW 并将其添加到 PATH 中）：
```powershell
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

2. 如果你没有安装 cmake，你可以使用以下命令来构建项目 （不推荐）：
在 Linux 或 MacOS 中：
``` bash
mkdir -p build
g++ -std=c++17 src/main.cpp src/ddlManager.cpp src/FileManager.cpp src/util.cpp src/InteractionManager.cpp src/Migration.cpp -o build/ddl
```
在 Windows 中，如果你安装了 Visual Studio，你可以在 PowerShell 中使用以下命令来构建项目：
```powershell
mkdir build
cl /nologo /std:c++17 /EHsc /Fe:build\ddl.exe /Fo:build\ src\main.cpp src\ddlManager.cpp src\FileManager.cpp src\util.cpp src\InteractionManager.cpp src\Migration.cpp
build\ddl.exe
```
如果你没有安装 Visual Studio，你可以在 PowerShell 中使用以下命令来构建项目（确保你已经安装了 MinGW 并将其添加到 PATH 中）：
```powershell
mkdir build
g++ -std=c++17 src\main.cpp src\ddlManager.cpp src\FileManager.cpp src\util.cpp src\InteractionManager.cpp src\Migration.cpp -o build\ddl.exe
build\ddl.exe
```