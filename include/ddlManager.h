#pragma once

#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

enum class CommandStatus { SUCCEED, FAIL };
enum class FileStatus { EMPTY, NO, LF, CRLF };
enum class CommandType { ADD, LIST, DONE };

struct DDL {
  DDL() = delete;
  DDL(int id, std::string title, std::vector<int> deadline, bool tag,
      std::string tagTitle)
      : title_(title),
        deadline_(deadline),
        tag_(tag),
        tagTitle_(tagTitle),
        done_(0) {}
  DDL(int id, std::string title, std::vector<int> deadline)
      : id_(id),
        title_(title),
        deadline_(deadline),
        tag_(0),
        tagTitle_("Undetermined"),
        done_(0) {}
  int id_;
  std::string title_;
  std::vector<int> deadline_;
  bool tag_;
  std::string tagTitle_;
  bool done_ = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DDL& T) {
  os << T.id_ << "\t" << T.title_ << "\t" << T.deadline_[0] << "-"
     << T.deadline_[1] << "-" << T.deadline_[2] << "\t" << T.tagTitle_ << "\t";
  if (T.done_ == 0) {
    os << "Undone";
  } else {
    os << "Done";
  }
  return os;
}

class ddlManager {
 public:
  ddlManager() = default;
  CommandStatus addDDL(const std::vector<std::string>& strs);
  CommandStatus listDDL(const std::vector<std::string>& strs);

 private:
  std::vector<DDL> DDLs;
  std::filesystem::path getFilePath() const;
  bool checkFilePath(const std::string& path);
  int loadFromFile(const std::string& path);
  bool append(const int id, const std::string& path, const std::string& title,
              const std::string& date, const std::string& tag);
  FileStatus checkFileEnd(const std::string& path);
};

/*
add "dll_title" --due yyyy-mm-dd [--tag "tag_title"]
list [--tag "tag_title"]
*/