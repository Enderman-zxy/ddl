# DDL Manager
A simple command line tool to manage your DDLs (Deadlines).
[![build](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml/badge.svg)](https://github.com/Enderman-zxy/ddl/actions/workflows/ci.yml)
## Environment
- C++17
- GCC 13.3.0
- cmake > 3.20
## Supported OS (Compiled but not tested on Windows and MacOS)
- Linux
- Windows
- MacOS
## Build
``` bash
cmake -B build && cmake --build build
```
## Useage
All the DDLs will be saved in a file named `data.tsv` in the directory `~/.ddl/` in Linux or `C:\Users\<username>\.ddl\` in Windows, where `<username>` is your username in the system.

Basic commands:
### add command
``` bash
./build/ddl add "ddl title" --due "yyyy-mm-dd" <--tag "tag title">
```
Explanation of the command:

- The context in the `<>` means that they are optional.

- `""` is required for ddl title and tag title with spaces.
For the titles without spaces, `""` is not required.

- If the command does not have `--tag` and tag title, the default tag will be `Undetermined`.

- `yyyy-mm-dd` is the due date of the DDL, format: year-month-day.

- `tag title` is the tag of the DDL, for example: `math`, `cs`, `project`, etc.


For example, to add a DDL with title `finish homework`, due date `2024-06-30`, and tag `math`, the command is:
``` bash
./build/ddl add "finish homework" --due "2024-06-30" --tag "math"
```
and to add a DDL with title `finish homework`, due date `2024-06-30`, and default tag `Undetermined`, the command is:
``` bash
./build/ddl add "finish homework" --due "2024-06-30"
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
``` bash
./build/ddl list <--tag "tag title">
```
Explanation of the command:
- The context in the `<>` means that they are optional.
- - `""` is required for tag title with spaces. For the titles without spaces, `""` is not required.
- `tag title` is the tag of the DDLs you want to list, for example: `math`, `cs`, `project`, etc.
For example, to list all the DDLs with tag `math`, the command is:
``` bash
./build/ddl list --tag "math"
```
and to list all the DDLs, the command is:
``` bash
./build/ddl list
```
After the DDLs are listed, the program will print the DDL information, with the format:
```
<id>\t<title>\t<due date>\t<tag>\t<status>\t<"Overdue/Today/Upcoming">
```
where `\t` is Tab, `<id>` is the id of the DDL, `<title>` is the title of the DDL, `<due date>` is the due date of the DDL, `<tag>` is the tag of the DDL, `<status>` is the status of the DDL, which can be `undone` or `done`, and `<"Overdue/Today/Upcoming">` is the status of the DDL in terms of time, which can be `Overdue`, `Today`, or `Upcoming`.  
When the file `data.tsv` is empty, the program will print `The DDL list is empty`
When the file `data.tsv` does not exist, the program will print `The file does not exist. Please run add option first.\n`;

### done command
``` bash
./build/ddl done --id id
```
Explanation of the command:
- `id` is the id of the DDL you want to mark as done.
For example, to mark the DDL with id `1` as done, the command is:
``` bash
./build/ddl done --id 1
```
After the DDL is marked as done, the program will print the DDL information, with the format:
```
<id>\t<title>\t<due date>\t<tag>\t<status>
```
For example, the output of the command is:
```
1	finish homework	2024-06-30	math	Done
```