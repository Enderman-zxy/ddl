# DDL Manager

English | [简体中文](README.zh-CN.md)

A simple command line tool to manage your DDLs (Deadlines).

[![build](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml/badge.svg)](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml)

⚠️ **Note** : Chinese is not supported in Windows yet, so don't use Chinese in the title or tag of the DDLs, otherwise the program may crash. Welcome to submit a pull request to add Chinese support. Thank you for your contribution.

## Download
Please download the latest release from [**release page**](https://github.com/Enderman-zxy/ddl/releases)

| OS | File |
| --- | --- |
| Linux | ddl-Linux-X64 |
| Windows | ddl-Windows-X64.exe |
| MacOS | ddl-macOS-ARM64 |

⚠️**Note**: Don't double click the executable file to run it, please run it in the terminal or command prompt, especially in Windows, otherwise the program will not work properly.

## Supported OS (Compiled but not tested on MacOS)
- Linux
- Windows
- MacOS

## Quick Start:
⚠️**Note**: If you compile the project by yourself, please use `./build/ddl` in Linux or MacOS, and `build\ddl.exe` in Windows to run the program. If you download the release from the release page, please rename it to `ddl` in Linux or MacOS, and `ddl.exe` in Windows, and put it in a directory that is in your PATH, and use `ddl` in Linux or MacOS, and `ddl.exe` in Windows to run the program instead of `./build/ddl` in Linux or MacOS, or `build\ddl.exe` in Windows.

Common explanation of the commands:
- The context in the `[]` means that they are optional.
- `""` is required for ddl title and tag title with spaces or `\`. For the titles without spaces or `\`, `""` is not required.
- `--silent` is an optional parameter that can be used in the `add`, `done`, and `remove` commands. If used, the program will not print "Succeed" when the command is executed successfully. The information of the ddl you added will still be printed in the `add` command. However, this option is not supported in the `list` command. And since the author didn't use the library CLI11 and does not have the ability to implement the `--silent` option in the middle of the command, this option should be placed at the end of the command.

### add command
In Linux or MacOS:
```bash
./build/ddl add "ddl title" --due "yyyy-mm-dd" [--tag "tag title"] [--silent]
```
In Windows:
```powershell
build\ddl.exe add "ddl title" --due "yyyy-mm-dd" [--tag "tag title"] [--silent]
```
- If the command does not have `--tag` and tag title, the default tag will be `Undetermined`.

### list command
In Linux or MacOS:
``` bash
./build/ddl list [--tag "tag title"]/[--due yyyy-mm-dd] [--sort id/deadline/status]
```
or
``` bash
./build/ddl list [--sort id/deadline/status]
```
In Windows:
``` powershell
build\ddl.exe list [--tag "tag title"]/[--due yyyy-mm-dd] [--sort id/deadline/status]
```
or
``` powershell
build\ddl.exe list [--sort id/deadline/status]
```
- `tag title` is the tag of the DDLs you want to list, for example: `math`, `cs`, `project`, etc.
- `yyyy-mm-dd` is the due date of the DDLs you want to list, for example: `2024-06-30`, `2024-07-01`, etc.
- sort can be `id`, `deadline`, or `status`. The default sort is by `id`.

### done command
In Linux or MacOS:
``` bash
./build/ddl done --id id [--silent]
```
In Windows:
``` powershell
build\ddl.exe done --id id [--silent]
```
- `id` is the id of the DDL you want to mark as done.

### remove command
In Linux or MacOS:
``` bash
./build/ddl remove --id id [--silent]
```
or
``` bash
./build/ddl remove --done [--silent]
```
In Windows:
``` powershell
build\ddl.exe remove --id id [--silent]
```
or
``` powershell
build\ddl.exe remove --done [--silent]
```
- `id` is the id of the DDL you want to remove. If the DDL is marked as done, it will be removed without confirmation. If the DDL is not marked as done, you will be asked to confirm whether to remove it or not.
- `--done` means to remove all the DDLs that have been marked as done without confirmation.

### theme command
In Linux or MacOS:
``` bash
./build/ddl theme
```
In Windows:
``` powershell
build\ddl.exe theme
```
Supported colors: red, orange, yellow, green, blue, magenta, purple, cyan, gray. The default theme is:
- done: gray
- overdue: magenta
- today: orange
- upcoming: green
If you want to add other colors, please submit a pull request, an issue, or contact me directly. Thank you for your contribution.


## File storage
All the DDLs will be saved in a file named `data.json` in the directory `~/.ddl/` in Linux or `C:\Users\<username>\.ddl\` in Windows, where `<username>` is your username in the system.
Your theme configuration will be saved in a file named `theme_config.json` in the same directory as `data.json`. This file will only be created after you run the `theme` command and set your theme. If you want to reset your theme to the default theme, please delete this file.

## Build (if you want to compile the project by yourself)
**Environment requirement**
- C++17
- GCC >= 7.0
- Clang >= 5.0
- MSVC >= VS 2017 15.7
- cmake >= 3.20

⚠️**Note**: If you use MSVC compiler to compile, although it can be compiled successfully, there are some problems in the program, with the exit code 0xC0000005. Therefore, it is recommended to use MinGW compiler in Windows. Also welcome to submit a pull request to fix the problems caused by MSVC compiler. Thank you for your contribution.
1. If you have cmake installed, you can build the project with the following command:
In Linux or MacOS:
``` bash
cmake -B build && cmake --build build
```
In Windows, if your PC has Visual Studio installed, you can build the project with the following command in PowerShell:
``` powershell
cmake -B build
cmake --build build
```
In Windows, if you do not have Visual Studio installed, you can build the project with the following command in PowerShell (make sure you have installed MinGW and added it to the PATH):
``` powershell
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

2. If you do not have cmake installed, you can build the project with the following command (not recommended):
In Linux or MacOS:
``` bash
mkdir -p build
g++ -std=c++17 src/main.cpp src/ddlManager.cpp src/FileManager.cpp src/util.cpp src/InteractionManager.cpp src/Migration.cpp src/ArgumentParser.cpp -o build/ddl
```
In Windows, if your PC has Visual Studio installed, you can build the project with the following command in PowerShell:
``` powershell
mkdir build
cl /nologo /std:c++17 /EHsc /Fe:build\ddl.exe /Fo:build\ src\main.cpp src\ddlManager.cpp src\FileManager.cpp src\util.cpp src\InteractionManager.cpp src\Migration.cpp src\ArgumentParser.cpp
build\ddl.exe
```
In Windows, if you do not have Visual Studio installed, you can build the project with the following command in PowerShell (make sure you have installed MinGW and added it to the PATH):
``` powershell
mkdir build
g++ -std=c++17 src\main.cpp src\ddlManager.cpp src\FileManager.cpp src\util.cpp src\InteractionManager.cpp src\Migration.cpp src\ArgumentParser.cpp -o build\ddl.exe
build\ddl.exe
``` 



