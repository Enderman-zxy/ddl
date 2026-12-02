#include "../include/ddlManager.h"

#include <ctime>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "../include/FileManager.h"
#include "../include/util.h"

namespace {

std::tm local_tm(std::time_t t = std::time(nullptr)) {
  std::tm tm{};
#if defined(_WIN32)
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

// 检查Add指令的标题、操作、日期
bool checkAddCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() < 3) {
    std::cerr << "ERROR: Lack Param\n";
    std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (strs.size() == 4 && strs[3] == "--tag") {
    std::cerr << "ERROR: Lack Param\n";
    std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (strs.size() == 4 && strs[3] != "--tag") {
    std::cerr << "ERROR: Invalid Param\n";
    std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (strs.size() > 5) {
    std::cerr << "ERROR: invalid Param\n";
    return false;
  }
  std::string title = strs[0];
  std::string option1 = strs[1];
  std::string date = strs[2];
  if (hasInvalidCharacters(title)) {
    std::cerr << "ERROR: The title contains invalid characters\n";
    std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (option1 != "--due") {
    std::cerr << "ERROR: " << option1 << " is not a valid option\n";
    std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  if (!checkDate(date)) {
    std::cerr << "ERROR: " << date << " is not a valid date\n";
    std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                 "\"tag title\"]\n";
    return false;
  }
  return true;
}

bool checkTagOptionValidity(const std::string& option,
                            const std::string& tag_title,
                            CommandType command_type) {
  if (option != "--tag") {
    std::cerr << "ERROR: " << option << " is not a valid option\n";
    if (command_type == CommandType::ADD) {
      std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                   "\"tag title\"]\n";
      return false;
    }
    if (command_type == CommandType::LIST) {
      std::cerr << "Usage: ./ddl list [--tag \"tag title\"]\n";
      return false;
    }
  }
  if (tag_title.size() == 0) {
    std::cerr << "ERROR: The tag title is empty\n";
    if (command_type == CommandType::ADD) {
      std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                   "\"tag title\"]\n";
      return false;
    }
    if (command_type == CommandType::LIST) {
      std::cerr << "Usage: ./ddl list [--tag \"tag title\"]\n";
      return false;
    }
  }
  if (hasInvalidCharacters(tag_title)) {
    std::cerr << "ERROR: The tag title contains invalid characters\n";
    if (command_type == CommandType::ADD) {
      std::cerr << "Usage: ./ddl add \"your title\" --due yyyy-mm-dd [--tag "
                   "\"tag title\"]\n";
      return false;
    }
    if (command_type == CommandType::LIST) {
      std::cerr << "Usage: ./ddl list [--tag \"tag title\"]\n";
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
    FileManager file_manager{};
    std::vector<DDL> DDLs;
    if (!file_manager.checkJsonFilePath()) {
      std::cout << "data.json does not exist. It will be build automatically\n";
      file_manager.createDirectory();
    } else {
      if (!file_manager.loadFromFileJSON(DDLs)) {
        std::cerr << "ERROR: Fail to load the file\n";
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
    DDLs.push_back(
        DDL(next_id, title, getNumberDate(date), "Undetermined", false));
    if (!file_manager.saveAllToJSON(DDLs)) {
      std::cerr << "ERROR: Fail to add the ddl in the file\n";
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
      FileManager file_manager{};
      std::vector<DDL> DDLs;
      if (!file_manager.checkJsonFilePath()) {
        std::cout
            << "data.json does not exist. It will be build automatically\n";
        file_manager.createDirectory();
      } else {
        if (!file_manager.loadFromFileJSON(DDLs)) {
          std::cerr << "ERROR: Fail to load the file\n";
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
      DDLs.push_back(
          DDL(next_id, title, getNumberDate(date), tag_title, false));
      if (!file_manager.saveAllToJSON(DDLs)) {
        std::cerr << "ERROR: Fail to add the ddl in the file\n";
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
    FileManager file_manager{};
    if (!file_manager.checkJsonFilePath()) {
      std::cerr
          << "ERROR: The file does not exist. Please run add option first.\n";
      return CommandStatus::FAIL;
    }
    std::vector<DDL> DDLs;
    if (!file_manager.loadFromFileJSON(DDLs)) {
      std::cerr << "ERROR: Fail to load the file\n";
      return CommandStatus::FAIL;
    }
    Date now = fetchCurrentDate();
    for (size_t i = 0; i < DDLs.size(); i++) {
      std::cout << DDLs[i];
      if (!DDLs[i].done_) {
        if (DDLs[i].deadline_ < now) {
          std::cout << "\t**Overdue";
        } else if (DDLs[i].deadline_ == now) {
          std::cout << "\t*Today";
        } else {
          std::cout << "\tUpcoming";
        }
      }
      std::cout << "\n";
    }
    if (DDLs.size() == 0) {
      std::cout << "The DDL list is empty\n";
    }
    return CommandStatus::SUCCEED;
  } else if (strs.size() == 1) {
    if (strs[0] == "--tag") {
      std::cerr << "ERROR: Lack Param\n";
      std::cerr << "Usage: ./ddl list [--tag \"tag title\"]\n";
    } else {
      std::cerr << "ERROR: Invalid Param\n";
      std::cerr << "Usage: ./ddl list [--tag \"tag title\"]\n";
    }
    return CommandStatus::FAIL;
  } else if (strs.size() == 2) {
    std::string option = strs[0];
    std::string tag_title = strs[1];
    if (checkTagOptionValidity(option, tag_title, CommandType::LIST)) {
      FileManager file_manager{};
      if (!file_manager.checkJsonFilePath()) {
        std::cerr
            << "ERROR: The file does not exist. Please run add option first.\n";
        return CommandStatus::FAIL;
      }
      std::vector<DDL> DDLs;
      if (!file_manager.loadFromFileJSON(DDLs)) {
        std::cerr << "Fail to load the file\n";
        return CommandStatus::FAIL;
      }
      bool has_output = false;
      Date now = fetchCurrentDate();
      for (size_t i = 0; i < DDLs.size(); i++) {
        if (DDLs[i].tagTitle_ == tag_title) {
          std::cout << DDLs[i];
          if (!DDLs[i].done_) {
            if (DDLs[i].deadline_ < now) {
              std::cout << "\t**Overdue";
            } else if (DDLs[i].deadline_ == now) {
              std::cout << "\t*Today";
            } else {
              std::cout << "\tUpcoming";
            }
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
    std::cerr << "ERROR: Invalid Param\n";
    std::cerr << "Usage: ./ddl list [--tag \"tag title\"]\n";
    return CommandStatus::FAIL;
  }
}

CommandStatus ddlManager::doneDDL(const std::vector<std::string>& strs) {
  if (strs.size() != 2) {
    std::cerr << "ERROR: Invalid Param\n";
    std::cerr << "Usage: ./ddl done --id id\n";
    return CommandStatus::FAIL;
  }
  std::string option = strs[0];
  std::string id_str = strs[1];

  if (option != "--id") {
    std::cerr << "ERROR: Invalid Param\n";
    std::cerr << "Usage: ./ddl done --id id\n";
    return CommandStatus::FAIL;
  }

  int id = 0;
  try {
    id = std::stoi(id_str);
  } catch (const std::invalid_argument& e) {
    std::cerr << "ERROR: Invalid id\n";
    std::cerr << "Usage: ./ddl done --id id\n";
    return CommandStatus::FAIL;
  } catch (const std::out_of_range& e) {
    std::cerr << "ERROR: Invalid id\n";
    std::cerr << "Usage: ./ddl done --id id\n";
    return CommandStatus::FAIL;
  }
  FileManager file_manager{};
  if (!file_manager.checkJsonFilePath()) {
    std::cerr
        << "ERROR: The file does not exist. Please run add option first.\n";
    return CommandStatus::FAIL;
  }
  std::vector<DDL> DDLs;
  if (!file_manager.loadFromFileJSON(DDLs)) {
    std::cerr << "ERROR: Fail to load the file\n";
    return CommandStatus::FAIL;
  }
  std::vector<int> id_reuse_checker;
  for (size_t i = 0; i < DDLs.size(); i++) {
    if (DDLs[i].id_ == id) {
      id_reuse_checker.push_back(i);
    }
  }
  if (id_reuse_checker.size() > 1) {
    std::cerr << "Since the id " << id
              << " is reused in the file, the \"done\" command is refused\n";
    return CommandStatus::FAIL;
  }
  if (id_reuse_checker.size() == 0) {
    std::cerr << "ERROR: The id " << id << " does not exist\n";
    return CommandStatus::FAIL;
  }
  if (DDLs[id_reuse_checker[0]].done_) {
    std::cerr << "The DDL with id " << id << " is already done\n";
    return CommandStatus::FAIL;
  }
  DDLs[id_reuse_checker[0]].done_ = true;

  if (!file_manager.saveAllToJSON(DDLs)) {
    std::cerr << "Fail to save the file\n";
    return CommandStatus::FAIL;
  }
  std::cout << "The DDL with id " << id << " is marked as done successfully\n";
  return CommandStatus::SUCCEED;
}

CommandStatus ddlManager::removeDDL(const std::vector<std::string>& strs) {
  if (strs.size() > 2) {
    std::cerr << "ERROR: Invalid Param\n";
    std::cerr << "Usage: ./ddl remove --id id\n";
    std::cerr << "or: ./ddl remove --done\n";
    return CommandStatus::FAIL;
  }
  if (strs.size() == 0) {
    std::cerr << "ERROR: Lack Param\n";
    std::cerr << "Usage: ./ddl remove --id id\n";
    std::cerr << "or: ./ddl remove --done\n";
    return CommandStatus::FAIL;
  }
  if (strs.size() == 1) {
    if (strs[0] == "--id") {
      std::cerr << "ERROR: Lack Param\n";
      std::cerr << "Usage: ./ddl remove --id id\n";
      std::cerr << "or: ./ddl remove --done\n";
      return CommandStatus::FAIL;
    }
    if (strs[0] != "--done") {
      std::cerr << "ERROR: Invalid Param\n";
      std::cerr << "Usage: ./ddl remove --id id\n";
      std::cerr << "or: ./ddl remove --done\n";
      return CommandStatus::FAIL;
    }
    if (strs[0] == "--done") {
      FileManager file_manager{};
      if (!file_manager.checkJsonFilePath()) {
        std::cerr
            << "ERROR: The file does not exist. Please run add option first.\n";
        return CommandStatus::FAIL;
      }
      std::vector<DDL> DDLs;
      if (!file_manager.loadFromFileJSON(DDLs)) {
        std::cerr << "ERROR: Fail to load the file\n";
        return CommandStatus::FAIL;
      }
      if (DDLs.size() == 0) {
        std::cout << "Nothing to remove. The DDL list is empty\n";
        return CommandStatus::SUCCEED;
      }
      bool has_done = false;
      for (size_t i = 0; i < DDLs.size(); i++) {
        if (DDLs[i].done_) {
          DDLs.erase(DDLs.begin() + i);
          i--;
          has_done = true;
        }
      }
      if (!file_manager.saveAllToJSON(DDLs)) {
        std::cerr << "Fail to save the file\n";
        return CommandStatus::FAIL;
      }
      if (has_done) {
        std::cout << "All the done DDLs are removed successfully\n";
        return CommandStatus::SUCCEED;
      } else {
        std::cout << "There is no done DDLs to remove\n";
        return CommandStatus::SUCCEED;
      }
    }
  }
  if (strs.size() == 2) {
    std::string option = strs[0];
    std::string id_str = strs[1];
    if (option != "--id") {
      std::cerr << "ERROR: Invalid Param\n";
      std::cerr << "Usage: ./ddl remove --id id\n";
      std::cerr << "or: ./ddl remove --done\n";
      return CommandStatus::FAIL;
    }
    int id = 0;
    try {
      id = std::stoi(id_str);
    } catch (const std::invalid_argument& e) {
      std::cerr << "ERROR: Invalid id\n";
      std::cerr << "Usage: ./ddl remove --id id\n";
      std::cerr << "or: ./ddl remove --done\n";
      return CommandStatus::FAIL;
    } catch (const std::out_of_range& e) {
      std::cerr << "ERROR: Invalid id\n";
      std::cerr << "Usage: ./ddl remove --id id\n";
      std::cerr << "or: ./ddl remove --done\n";
      return CommandStatus::FAIL;
    }
    FileManager file_manager{};
    if (!file_manager.checkJsonFilePath()) {
      std::cerr
          << "ERROR: The file does not exist. Please run add option first.\n";
      return CommandStatus::FAIL;
    }
    std::vector<DDL> DDLs;
    if (!file_manager.loadFromFileJSON(DDLs)) {
      std::cerr << "ERROR: Fail to load the file\n";
      return CommandStatus::FAIL;
    }
    std::vector<int> id_reuse_checker;
    for (size_t i = 0; i < DDLs.size(); i++) {
      if (DDLs[i].id_ == id) {
        id_reuse_checker.push_back(i);
      }
    }
    if (id_reuse_checker.size() > 1) {
      std::cerr
          << "Since the id " << id
          << " is reused in the file, the \"remove\" command is refused\n";
      return CommandStatus::FAIL;
    }
    if (id_reuse_checker.size() == 0) {
      std::cerr << "ERROR: The id " << id << " does not exist\n";
      return CommandStatus::FAIL;
    }
    if (DDLs[id_reuse_checker[0]].done_) {
      DDL tmp = DDLs[id_reuse_checker[0]];
      DDLs.erase(DDLs.begin() + id_reuse_checker[0]);
      if (!file_manager.saveAllToJSON(DDLs)) {
        std::cerr << "Fail to save the file. The remove is cancelled.\n";
        DDLs.insert(DDLs.begin() + id_reuse_checker[0], tmp);
        return CommandStatus::FAIL;
      }
      std::cout << "The DDL with id " << id << " is removed successfully\n";
      return CommandStatus::SUCCEED;
    } else {
      std::cout << "The DDL with id " << id
                << " is not done yet. Are you sure to remove it? (y/n)\n";
      std::string answer;
      std::cin >> answer;
      if (answer == "y" || answer == "Y") {
        DDL tmp = DDLs[id_reuse_checker[0]];
        DDLs.erase(DDLs.begin() + id_reuse_checker[0]);
        if (!file_manager.saveAllToJSON(DDLs)) {
          std::cerr << "Fail to save the file. The remove is cancelled.\n";
          DDLs.insert(DDLs.begin() + id_reuse_checker[0], tmp);
          return CommandStatus::FAIL;
        }
        std::cout << "The DDL with id " << id << " is removed successfully\n";
        return CommandStatus::SUCCEED;
      }
      std::cout << "The remove is cancelled\n";
      return CommandStatus::SUCCEED;
    }
  }
  std::cerr << "ERROR: Invalid Param\n";
  std::cerr << "Usage: ./ddl remove --id id\n";
  std::cerr << "or: ./ddl remove --done\n";
  return CommandStatus::FAIL;
}