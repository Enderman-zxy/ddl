#pragma once

#include <string>
#include <vector>

enum class CommandStatus {
  SUCCEED = 0,
  INVALID_PARAM = 1,
  CANCELED = 2,
  NOT_FOUND = 3,
  ALREADY_DONE = 4,
  ID_REUSED = 5,
  FILE_ERROR = 6
};
enum class Os { Windows, Linux };
enum class FileStatus { EMPTY, NO, LF, CRLF };

enum class MigrationAction { OVERWRITE, APPEND, CANCEL };

struct FileLoadResult {
  bool success;
  std::string error_message;
  std::vector<std::string> warnings;
};

struct CommandResult {
  CommandStatus status;
  std::string error_message;
  std::vector<std::string> warnings;
};

struct Theme {
  std::string done_color;
  std::string overdue_color;
  std::string today_color;
  std::string upcoming_color;
};