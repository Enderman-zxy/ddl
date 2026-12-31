#pragma once

#include <optional>
#include <string>
#include <vector>

/**
 * @brief 基本数据结构的定义
 */

enum class CommandStatus {
  SUCCEED = 0,
  INVALID_PARAM = 1,
  CANCELED = 2,
  NOT_FOUND = 3,
  ALREADY_DONE = 4,
  ID_REUSED = 5,
  FILE_ERROR = 6,
  FAIL = 7
};

enum class Os { Windows, Linux };
enum class FileStatus { Empty, No, LF, CRLF };
enum class MigrationAction { OverWrite, Append, Cancel };
enum class SortBy { ID, Deadline, Status };
enum class DDLState { Overdue, Today, Upcoming, Done };

struct Date {
  Date() : year_(0), month_(0), mday_(0) {};
  Date(int year, int month, int day) : year_(year), month_(month), mday_(day) {}
  int year_;
  int month_;
  int mday_;

  auto tied() const { return std::tie(year_, month_, mday_); }

  bool operator==(const Date& o) const { return tied() == o.tied(); }
  bool operator!=(const Date& o) const { return tied() != o.tied(); }
  bool operator<(const Date& o) const { return tied() < o.tied(); }
  bool operator>(const Date& o) const { return tied() > o.tied(); }
  bool operator<=(const Date& o) const { return tied() <= o.tied(); }
  bool operator>=(const Date& o) const { return tied() >= o.tied(); }
};

struct FileOperationResult {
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

struct AddOptions {
  std::string title;
  std::string due_date;
  std::string tag_title;
};

struct ListOptions {
  std::optional<std::string> due_date;
  std::optional<std::string> tag_title;
  SortBy sort_by = SortBy::ID;
};

struct DoneOptions {
  int id;
};

struct UndoneOptions {
  int id;
};

struct RemoveOptions {
  int id = -1;
  bool remove_done = 0;
};

struct ChangeOptions {
  int id = -1;
  std::optional<std::string> new_title;
  std::optional<std::string> new_due_date;
  std::optional<std::string> new_tag_title;
};
