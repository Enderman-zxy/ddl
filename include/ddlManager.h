#pragma once

#include <filesystem>
#include <ostream>
#include <string>
#include <tuple>
#include <vector>

enum class CommandStatus { SUCCEED, FAIL };
enum class FileStatus { EMPTY, NO, LF, CRLF };
enum class CommandType { ADD, LIST, DONE };

struct Date {
  Date() = delete;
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

inline std::ostream& operator<<(std::ostream& os, const Date& T) {
  if (T.year_ < 10)
    os << "000" << T.year_ << "-";
  else if (T.year_ < 100)
    os << "00" << T.year_ << "-";
  else if (T.year_ < 1000)
    os << "0" << T.year_ << "-";
  else
    os << T.year_ << "-";

  if (T.month_ < 10)
    os << "0" << T.month_ << "-";
  else
    os << T.month_ << "-";

  if (T.mday_ < 10)
    os << "0" << T.mday_;
  else
    os << T.mday_;
  
  return os;
}

struct DDL {
  DDL() = delete;
  DDL(int id, std::string title, Date deadline, bool tag, std::string tagTitle)
      : title_(title),
        deadline_(deadline),
        tag_(tag),
        tagTitle_(tagTitle),
        done_(0) {}
  DDL(int id, std::string title, Date deadline)
      : id_(id),
        title_(title),
        deadline_(deadline),
        tag_(0),
        tagTitle_("Undetermined"),
        done_(0) {}
  int id_;
  std::string title_;
  Date deadline_;
  bool tag_;
  std::string tagTitle_;
  bool done_ = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DDL& T) {
  os << T.id_ << "\t" << T.title_ << "\t" << T.deadline_ << "\t" << T.tagTitle_
     << "\t";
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