# DDL Manager
A simple command line tool to manage your DDLs (Deadlines).

[![build](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml/badge.svg)](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml)

**Note** : Chinese is not supported yet, so don't use Chinese in the title or tag of the DDLs, otherwise the program may crash.

## Download
Please download the latest release from [**release page**](https://github.com/Enderman-zxy/ddl/releases)

| OS | File |
| --- | --- |
| Linux | ddl-Linux-X64 |
| Windows | ddl-Windows-X64.exe |
| MacOS | ddl-macOS-ARM64 |

**Note**: Don't double click the executable file to run it, please run it in the terminal or command prompt, especially in Windows, otherwise the program will not work properly.

## Environment
- C++17
- GCC 13.3.0
- cmake > 3.20
## Supported OS (Compiled but not tested on Windows and MacOS)
- Linux
- Windows
- MacOS
## Build
**Note**: Using MSVC compiler in Windows may cause some problems, so it is recommended to use MinGW compiler in Windows. Also welcome to submit a pull request to fix the problems caused by MSVC compiler. Thank you for your contribution.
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

2. If you do not have cmake installed, you can build the project with the following command:
In Linux or MacOS:
``` bash
mkdir -p build
g++ -std=c++17 src/main.cpp src/ddlManager.cpp src/FileManager.cpp src/util.cpp -o build/ddl
```
In Windows, if your PC has Visual Studio installed, you can build the project with the following command in PowerShell:
``` powershell
mkdir build
cl /nologo /std:c++17 /EHsc /Fe:build\ddl.exe /Fo:build\ src\main.cpp src\ddlManager.cpp src\FileManager.cpp src\util.cpp
build\ddl.exe
```
In Windows, if you do not have Visual Studio installed, you can build the project with the following command in PowerShell (make sure you have installed MinGW and added it to the PATH):
``` powershell
mkdir build
g++ -std=c++17 src\main.cpp src\ddlManager.cpp src\FileManager.cpp src\util.cpp -o build\ddl.exe
``` 

## File storage
All the DDLs will be saved in a file named `data.tsv` in the directory `~/.ddl/` in Linux or `C:\Users\<username>\.ddl\` in Windows, where `<username>` is your username in the system.

## Basic commands:
**Note**: If you compile the project by yourself, please use `./build/ddl` in Linux or MacOS, and `build\ddl.exe` in Windows to run the program. If you download the release from the release page, please rename it to `ddl` in Linux or MacOS, and `ddl.exe` in Windows, and put it in a directory that is in your PATH, and use `ddl` in Linux or MacOS, and `ddl.exe` in Windows to run the program instead of `./build/ddl` in Linux or MacOS, or `build\ddl.exe` in Windows.
### add command
In Linux or MacOS:
```bash
./build/ddl add "ddl title" --due "yyyy-mm-dd" [--tag "tag title"]
```
In Windows:
```powershell
build\ddl.exe add "ddl title" --due "yyyy-mm-dd" [--tag "tag title"]
```
Explanation of the command:

- The context in the `[]` means that they are optional.

- `""` is required for ddl title and tag title with spaces or `\`.
For the titles without spaces or `\`, `""` is not required.

- If the command does not have `--tag` and tag title, the default tag will be `Undetermined`.

- `yyyy-mm-dd` is the due date of the DDL, format: year-month-day.

- `tag title` is the tag of the DDL, for example: `math`, `cs`, `project`, etc.


For example, to add a DDL with title `finish homework`, due date `2024-06-30`, and tag `math`, the command is:
in Linux or MacOS:
``` bash
./build/ddl add "finish homework" --due "2024-06-30" --tag "math"
```
in Windows:
``` powershell
build\ddl.exe add "finish homework" --due "2024-06-30" --tag "math"
```
and to add a DDL with title `finish homework`, due date `2024-06-30`, and default tag `Undetermined`, the command is:
in Linux or MacOS:
``` bash
./build/ddl add "finish homework" --due "2024-06-30"
```
in Windows:
``` powershell
build\ddl.exe add "finish homework" --due "2024-06-30"
```
After the DDL is added, the program will print the DDL information, with the format:
```
<id>\t<title>\t<due date>\t<tag>\t<status>
```
where `\t` is Tab, `<id>` is the id of the DDL, `<title>` is the title of the DDL, `<due date>` is the due date of the DDL, `<tag>` is the tag of the DDL, and `<status>` is the status of the DDL, which can be `undone` or `done`.
For example, the output of the first command is:
```
1	finish homework	2024-06-30	math	Undone
```

### list command
In Linux or MacOS:
``` bash
./build/ddl list [--tag "tag title"]
```
In Windows:
``` powershell
build\ddl.exe list [--tag "tag title"]
```
Explanation of the command:
- The context in the `[]` means that they are optional.
- - `""` is required for tag title with spaces or `\`. For the titles without spaces or `\`, `""` is not required.
- `tag title` is the tag of the DDLs you want to list, for example: `math`, `cs`, `project`, etc.
For example, to list all the DDLs with tag `math`, the command is:
in Linux or MacOS:
``` bash
./build/ddl list --tag "math"
```
in Windows:
``` powershell
build\ddl.exe list --tag "math"
```
and to list all the DDLs, the command is:
in Linux or MacOS:
``` bash
./build/ddl list
```
in Windows:
``` powershell
build\ddl.exe list
```

After the DDLs are listed, the program will print the DDL information, with the format:
```
<id>\t<title>\t<due date>\t<tag>\t<status>\t<"Overdue/Today/Upcoming">
```
where `\t` is Tab, `<id>` is the id of the DDL, `<title>` is the title of the DDL, `<due date>` is the due date of the DDL, `<tag>` is the tag of the DDL, `<status>` is the status of the DDL, which can be `undone` or `done`, and `<"Overdue/Today/Upcoming">` is the status of the DDL in terms of time, which can be `Overdue`, `Today`, or `Upcoming`.  
When the file `data.tsv` is empty, the program will print `The DDL list is empty`
When the file `data.tsv` does not exist, the program will print `The file does not exist. Please run add option first.\n`;

### done command
In Linux or MacOS:
``` bash
./build/ddl done --id id
```
In Windows:
``` powershell
build\ddl.exe done --id id
```
Explanation of the command:
- `id` is the id of the DDL you want to mark as done.
For example, to mark the DDL with id `1` as done, the command is:
in Linux or MacOS:
``` bash
./build/ddl done --id 1
```
in Windows:
``` powershell
build\ddl.exe done --id 1
```
After the DDL is marked as done, the program will print the DDL information, with the format:
```
<id>\t<title>\t<due date>\t<tag>\t<status>
```
For example, the output of the command is:
```
1	finish homework	2024-06-30	math	Done
```