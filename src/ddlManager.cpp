#include "../include/ddlManager.h"

#include <ctime>
#include <filesystem>
#include <iostream>

#include "../include/FileManager.h"
#include "../include/util.h"

namespace {

std::tm local_tm(std::time_t t = std::time(nullptr)) {
  std::tm tm{};
#if defined(_MSC_VER)
  localtime_s(&tm, &t);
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

bool hasTAB(const std::string& s) {
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '\t') {
      return true;
    }
  }
  return false;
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

CommandStatus ddlManager::addDDL(const std::vector<std::string>& strs) {
  if (!checkAddCommandValidity(strs)) {
    return CommandStatus::FAIL;
  }
  std::string title = strs[0];
  std::string option1 = strs[1];
  std::string date = strs[2];
  if (strs.size() == 3) {
    std::string path = static_cast<std::string>(getFilePath());
    FileManager file_manager(path);
    std::vector<DDL> DDLs;
    if (!file_manager.checkFilePath()) {
      std::cout << "data.tsv does not exist. It will be build automatically\n";
      std::filesystem::create_directories(
          static_cast<std::filesystem::path>(path).parent_path());
    } else {
      if (!file_manager.loadFromFile(DDLs)) {
        std::cout << "Fail to load the file\n";
        return CommandStatus::FAIL;
      }
    }
    int next_id = 1;
    if (DDLs.size() != 0) {
      next_id = DDLs[0].id_;
      for (size_t i = 1; i < DDLs.size(); i++) {
        if (DDLs[i].id_ > next_id) {
          next_id = DDLs[i].id_;
        }
      }
      next_id++;
    }
    if (!file_manager.append(next_id, title, date, "Undetermined")) {
      std::cout << "Fail to add the ddl in the file\n";
      return CommandStatus::FAIL;
    }
    std::cout << "The DDL is added successfully.\n";
    std::cout << next_id << "\t" << title << "\t" << date << "\t"
              << "Undetermined"
              << "\t" << 0 << "\n";
    return CommandStatus::SUCCEED;
  } else {
    std::string option2 = strs[3];
    std::string tag_title = strs[4];
    if (checkTagOptionValidity(option2, tag_title, CommandType::ADD)) {
      std::string path = static_cast<std::string>(getFilePath());
      FileManager file_manager(path);
      std::vector<DDL> DDLs;
      if (!file_manager.checkFilePath()) {
        std::cout
            << "data.tsv does not exist. It will be build automatically\n";
        std::filesystem::create_directories(
            static_cast<std::filesystem::path>(path).parent_path());
      } else {
        if (!file_manager.loadFromFile(DDLs)) {
          std::cout << "Fail to load the file\n";
          return CommandStatus::FAIL;
        }
      }
      int next_id = DDLs.size() + 1;
      if (!file_manager.append(next_id, title, date, tag_title)) {
        std::cout << "Fail to add the ddl in the file\n";
        return CommandStatus::FAIL;
      }
      std::cout << "The DDL is added successfully\n";
      std::cout << next_id << "\t" << title << "\t" << date << "\t" << tag_title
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
    FileManager file_manager(path);
    if (!file_manager.checkFilePath()) {
      std::cout << "The file does not exist. Please run add option first.\n";
      return CommandStatus::FAIL;
    }
    std::vector<DDL> DDLs;
    if (!file_manager.loadFromFile(DDLs)) {
      std::cout << "Fail to load the file\n";
      return CommandStatus::FAIL;
    }
    Date now = fetchCurrentDate();
    for (size_t i = 0; i < DDLs.size(); i++) {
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
      FileManager file_manager(path);
      if (!file_manager.checkFilePath()) {
        std::cout
            << "ERROR: The file does not exist. Please run add option first.\n";
        return CommandStatus::FAIL;
      }
      std::vector<DDL> DDLs;
      if (!file_manager.loadFromFile(DDLs)) {
        std::cout << "Fail to load the file\n";
        return CommandStatus::FAIL;
      }
      bool has_output = false;
      Date now = fetchCurrentDate();
      for (size_t i = 0; i < DDLs.size(); i++) {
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