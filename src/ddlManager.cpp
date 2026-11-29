#include "../include/ddlManager.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>

namespace {

std::tm local_tm(std::time_t t = std::time(nullptr)) {
  std::tm tm{};
#if defined(_MSC_VER)
  localtime_s(&tm, &t)
#else
  localtime_r(&t, &tm);
#endif
      return tm;
}

Date fetchCurrentDate() {
  std::tm tm = local_tm();
  int year = tm.tm_year + 1900;
  int month = tm.tm_mon + 1;
  int day = tm.tm_mday;
  return Date(year, month, day);
}

/**
 * @brief 把日期由字符串转换为年月日
 * @param 日期字符串
 * @return vector<int>，包含年、月、日三个值
 */
Date getNumberDate(const std::string& date) {
  int yyyy = 0;
  int mm = 0;
  int dd = 0;
  for (size_t i = 0; i < 4; i++) {
    yyyy *= 10;
    yyyy += (date[i] - '0');
  }
  for (size_t i = 5; i < 7; i++) {
    mm *= 10;
    mm += (date[i] - '0');
  }
  for (size_t i = 8; i < 10; i++) {
    dd *= 10;
    dd += (date[i] - '0');
  }
  return Date(yyyy, mm, dd);
}

/**
 * @brief 检查日期是否合法
 * @param 日期字符串
 * @return 是则返回true，否则返回false
 */
bool checkDate(const std::string& date) {
  if (date.size() != 10) return false;
  if (date[4] != '-' || date[7] != '-') return false;
  for (size_t i = 0; i < date.size(); i++) {
    if (i != 4 && i != 7) {
      if (!(date[i] >= '0' && date[i] <= '9')) return false;
    }
  }
  Date numberDate = getNumberDate(date);
  int yyyy = numberDate.year_;
  int mm = numberDate.month_;
  int dd = numberDate.mday_;
  if (mm < 1 || mm > 12 || dd < 1) return false;
  const bool leap_year = (yyyy % 4 == 0 && yyyy % 100 != 0) || yyyy % 400 == 0;
  const int days_in_month[] = {
      31, leap_year ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return dd <= days_in_month[mm - 1];
}

bool hasTAB(const std::string& s) {
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '\t') {
      return true;
    }
  }
  return false;
}

// 检查文件中的一行
bool checkLine(const std::vector<std::string>& strs) {
  if (strs.size() != 5) {
    return false;
  }
  std::string s_id = strs[0];
  for (int i = 0; i < s_id.size(); i++) {
    if (!(s_id[i] >= '0' && s_id[i] <= '9')) {
      return false;
    }
  }
  std::string date = strs[2];
  if (!checkDate(date)) {
    return false;
  }
  std::string done = strs[4];
  if (done.size() != 1) {
    return false;
  }
  if (!(done[0] >= '0' && done[0] <= '1')) {
    return false;
  }
  return true;
}

// 把数据分开
std::vector<std::string> splitTsv(const std::string& line) {
  std::vector<std::string> fields;
  size_t start = 0;
  while (true) {
    size_t pos = line.find('\t', start);
    if (pos == std::string::npos) {
      fields.emplace_back(line.substr(start));
      break;
    }
    fields.emplace_back(line.substr(start, pos - start));
    start = pos + 1;
  }
  return fields;
}

// 检查Add指令的标题、操作、日期
bool checkAddCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() < 3) {
    std::cout << "ERROR: Lack Param\n";
    std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (strs.size() == 4 && strs[3] == "--tag") {
    std::cout << "ERROR: Lack Param\n";
    std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (strs.size() == 4 && strs[3] != "--tag") {
    std::cout << "ERROR: Invalid Param\n";
    std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (strs.size() > 5) {
    std::cout << "ERROR: invalid Param\n";
    return false;
  }
  std::string title = strs[0];
  std::string option1 = strs[1];
  std::string date = strs[2];
  if (hasTAB(title)) {
    std::cout << "ERROR: " << title
              << " contains TAB, which is not a valid option\n";
    std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (option1 != "--due") {
    std::cout << "ERROR: " << option1 << " is not a valid option\n";
    std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (!checkDate(date)) {
    std::cout << "ERROR: " << date << " is not a valid date\n";
    std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  return true;
}

bool checkTagOptionValidity(const std::string& option,
                            const std::string& tag_title,
                            CommandType command_type) {
  if (option != "--tag") {
    std::cout << "ERROR: " << option << " is not a valid option\n";
    if (command_type == CommandType::ADD) {
      std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                   "\"tag title\"]\n";
      return false;
    }
    if (command_type == CommandType::LIST) {
      std::cout << "Usage: ./ddl list [--tag \"tag title\"]\n";
      return false;
    }
  }
  if (hasTAB(tag_title)) {
    std::cout << "ERROR: " << tag_title
              << " contains TAB, which is not a valid tag\n";
    if (command_type == CommandType::ADD) {
      std::cout << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                   "\"tag title\"]\n";
      return false;
    }
    if (command_type == CommandType::LIST) {
      std::cout << "Usage: ./ddl list [--tag \"tag title\"]\n";
      return false;
    }
  }
  return true;
}

}  // namespace

// 得到目标文件路径
std::filesystem::path ddlManager::getFilePath() const {
  const char* home = std::getenv("HOME");
  if (!home) home = std::getenv("USERPROFILE");
  return std::filesystem::path(home) / ".ddl" / "data.tsv";
}
// 检查文件是否存在
bool ddlManager::checkFilePath(const std::string& path) {
  std::filesystem::path filePath = static_cast<std::filesystem::path>(path);
  if (std::filesystem::exists(filePath)) {
    return true;
  }
  return false;
}

/**
 * @brief 读取data.tsv并检查id复用问题
 * @return 下一个加入的ddl的id
 */
int ddlManager::loadFromFile(const std::string& path) {
  std::fstream tsv_data(path, std::ios::in);
  if (!tsv_data) return -1;
  std::string line;
  int next_id = 1;
  int line_number = 1;
  std::map<int, std::vector<int>> reuse_checker;
  while (std::getline(tsv_data, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty()) continue;
    auto fields = splitTsv(line);
    if (checkLine(fields)) {
      int id = std::stoi(fields[0]);
      if (reuse_checker.find(id) != reuse_checker.end()) {
        reuse_checker[id].push_back(line_number);
      } else {
        reuse_checker[id] = {line_number};
      }
      if (fields[3] == "Undetemined") {
        DDLs.push_back(DDL(id, fields[1], getNumberDate(fields[2])));
      } else {
        DDLs.push_back(
            DDL(id, fields[1], getNumberDate(fields[2]), 1, fields[3]));
      }

      next_id++;
    } else {
      std::cout << "The line " << line_number << " is error. It is skipped.\n";
    }
    line_number++;
  }
  bool reused = false;
  for (const auto& c : reuse_checker) {
    if (c.second.size() > 1) {
      std::cout << "Warning: The " << c.first << "is reused in line ";
      for (size_t i = 0; i < c.second.size(); i++) {
        if (i != 0) std::cout << ", ";
        std::cout << c.second[i];
      }
      std::cout << "\n";
      reused = true;
    }
  }
  if (reused == true) {
    std::cout << "If you want to change the id, please change the file in "
              << getFilePath() << " by yourself.\n";
  }
  return next_id;
}

FileStatus ddlManager::checkFileEnd(const std::string& path) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);

  std::streamoff size = in.tellg();
  if (size <= 0) return FileStatus::EMPTY;

  in.seekg(size - 1);
  char last = 0;

  if (!in.get(last)) return FileStatus::NO;

  if (last != '\n') return FileStatus::NO;

  if (size >= 2) {
    in.seekg(size - 2);
    char prev = 0;
    if (in.get(prev) && prev == '\r') return FileStatus::CRLF;
  }
  return FileStatus::LF;
}

bool ddlManager::append(const int id, const std::string& path,
                        const std::string& title, const std::string& date,
                        const std::string& tag) {
  FileStatus res = checkFileEnd(path);
  std::ofstream out(path, std::ios::app);
  if (!out) return false;
  if (res == FileStatus::NO) {
    const char* home = std::getenv("HOME");
    if (!home) {  // Windows
      out << "\r\n";
    } else {
      out << "\n";
    }
  }
  out << id << "\t" << title << "\t" << date << "\t" << tag << "\t" << 0;
  if (res == FileStatus::LF) out << "\n";
  if (res == FileStatus::CRLF) out << "\r\n";
  if (res == FileStatus::EMPTY || res == FileStatus::NO) {
    const char* home = std::getenv("HOME");
    if (!home) {  // Windows
      out << "\r\n";
    } else {
      out << "\n";
    }
  }
  return true;
}

CommandStatus ddlManager::addDDL(const std::vector<std::string>& strs) {
  if (!checkAddCommandValidity(strs)) {
    return CommandStatus::FAIL;
  }
  std::string title = strs[0];
  std::string option1 = strs[1];
  std::string date = strs[2];
  if (strs.size() == 3) {
    std::string path = static_cast<std::string>(getFilePath());
    int id = 1;
    bool id_is_reused = false;
    if (!checkFilePath(path)) {
      std::cout << "data.tsv does not exist. It will be build automatically\n";
      std::filesystem::create_directory(path);
    } else {
      id = loadFromFile(path);
    }
    if (id == -1) {
      std::cout << "Fail to read file\n";
      return CommandStatus::FAIL;
    }
    if (!append(id, path, title, date, "Undetermined")) {
      std::cout << "Fail to add the ddl in the file\n";
      return CommandStatus::FAIL;
    }
    std::cout << "The DDL is added successfully.";
    std::cout << id << "\t" << title << "\t" << date << "\t" << "Undetermined"
              << "\t" << 0 << "\n";
    return CommandStatus::SUCCEED;
  } else {
    std::string option2 = strs[3];
    std::string tag_title = strs[4];
    if (checkTagOptionValidity(option2, tag_title, CommandType::ADD)) {
      std::string path = static_cast<std::string>(getFilePath());
      int id = 1;
      if (!checkFilePath(path)) {
        std::cout
            << "data.tsv does not exist. It will be build automatically\n";
        std::filesystem::create_directories(
            static_cast<std::filesystem::path>(path).parent_path());
      } else {
        id = loadFromFile(path);
      }
      if (id == -1) {
        std::cout << "Fail to read file\n";
        return CommandStatus::FAIL;
      }
      if (!append(id, path, title, date, tag_title)) {
        std::cout << "Fail to add the ddl in the file\n";
        return CommandStatus::FAIL;
      }
      std::cout << "The DDL is added successfully\n";
      std::cout << id << "\t" << title << "\t" << date << "\t" << tag_title
                << "\t" << 0 << "\n";
      return CommandStatus::SUCCEED;
    } else {
      return CommandStatus::FAIL;
    }
  }
}

CommandStatus ddlManager::listDDL(const std::vector<std::string>& strs) {
  if (strs.size() == 0) {
    std::string path = getFilePath();
    if (!checkFilePath(path)) {
      std::cout << "The file does not exist. Please run add option first.\n";
      return CommandStatus::FAIL;
    }
    int id = loadFromFile(path);
    if (id == -1) {
      std::cout << "Fail to read file\n";
      return CommandStatus::FAIL;
    }
    Date now = fetchCurrentDate();
    for (int i = 0; i < DDLs.size(); i++) {
      std::cout << DDLs[i];
      if (DDLs[i].deadline_ < now) {
        std::cout << "\t**Overdue";
      } else if (DDLs[i].deadline_ == now) {
        std::cout << "\t*Today";
      } else {
        std::cout << "\tUpcoming";
      }
      std::cout << "\n";
    }
    if (DDLs.size() == 0) {
      std::cout << "The DDL list is empty\n";
    }
    return CommandStatus::SUCCEED;
  } else if (strs.size() == 1) {
    if (strs[0] == "--tag") {
      std::cout << "ERROR: Lack Param\n";
      std::cout << "Usage: ./ddl list [--tag \"tag title\"]\n";
    } else {
      std::cout << "ERROR: Invalid Param\n";
      std::cout << "Usage: ./ddl list [--tag \"tag title\"]\n";
    }
    return CommandStatus::FAIL;
  } else if (strs.size() == 2) {
    std::string option = strs[0];
    std::string tag_title = strs[1];
    if (checkTagOptionValidity(option, tag_title, CommandType::LIST)) {
      std::string path = getFilePath();
      if (!checkFilePath(path)) {
        std::cout
            << "ERROE: The file does not exist. Please run add option first.\n";
        return CommandStatus::FAIL;
      }
      int id = loadFromFile(path);
      if (id == -1) {
        std::cout << "Fail to read file\n";
        return CommandStatus::FAIL;
      }
      bool has_output = false;
      Date now = fetchCurrentDate();
      // std::cout << now.year_ << " " << now.month_ << " " << now.mday_ <<
      // "\n";
      for (int i = 0; i < DDLs.size(); i++) {
        if (DDLs[i].tagTitle_ == tag_title) {
          std::cout << DDLs[i];
          if (DDLs[i].deadline_ < now) {
            std::cout << "\t**Overdue";
          } else if (DDLs[i].deadline_ == now) {
            std::cout << "\t*Today";
          } else {
            std::cout << "\tUpcoming";
          }
          std::cout << "\n";
          has_output = true;
        }
      }
      if (!has_output) {
        std::cout << "There is no ddls with a tag \"" << tag_title << "\"\n";
      }
      return CommandStatus::SUCCEED;
    } else {
      return CommandStatus::FAIL;
    }
  } else {
    std::cout << "ERROR: Invalid Param\n";
    std::cout << "Usage: ./ddl list [--tag \"tag title\"]\n";
    return CommandStatus::FAIL;
  }
}