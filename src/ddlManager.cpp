#include "../include/ddlManager.h"

#include <ctime>
#include <map>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../include/FileManager.h"
#include "../include/Types.h"
#include "../include/util.h"

namespace {
// 检查Add指令的标题、操作、日期
bool checkAddCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() < 3) {
    return false;
  }
  if (strs.size() == 4 && strs[3] == "--tag") {
    return false;
  }
  if (strs.size() == 4 && strs[3] != "--tag") {
    return false;
  }
  if (strs.size() > 5) {
    return false;
  }
  std::string title = strs[0];
  std::string option1 = strs[1];
  std::string date = strs[2];
  if (hasInvalidCharacters(title)) {
    return false;
  }
  if (option1 != "--due") {
    return false;
  }
  if (!checkDate(date)) {
    return false;
  }
  return true;
}

bool checkTagOptionValidity(const std::string& option,
                            const std::string& tag_title) {
  if (option != "--tag") {
    return false;
  }
  if (tag_title.size() == 0) {
    return false;
  }
  if (hasInvalidCharacters(tag_title)) {
    return false;
  }
  return true;
}

bool checkListCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() == 0) {
    return true;
  }
  if (strs.size() == 1) {
    return false;
  }
  if (strs.size() == 2) {
    std::string option = strs[0];
    std::string tag_title = strs[1];
    return checkTagOptionValidity(option, tag_title);
  }
  return false;
}

bool checkDoneCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() != 2) {
    return false;
  }
  std::string option = strs[0];
  std::string id_str = strs[1];
  if (option != "--id") {
    return false;
  }
  try {
    int id = std::stoi(id_str);
    if (id <= 0) {
      return false;
    }
  } catch (const std::invalid_argument& e) {
    return false;
  } catch (const std::out_of_range& e) {
    return false;
  }
  return true;
}

bool checkRemoveCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() == 0) {
    return false;
  }
  if (strs.size() == 1) {
    std::string option = strs[0];
    if (option == "--done") {
      return true;
    } else {
      return false;
    }
  }
  if (strs.size() == 2) {
    std::string option = strs[0];
    std::string id_str = strs[1];
    if (option != "--id") {
      return false;
    }
    try {
      int id = std::stoi(id_str);
      if (id <= 0) {
        return false;
      }
    } catch (const std::invalid_argument& e) {
      return false;
    } catch (const std::out_of_range& e) {
      return false;
    }
    return true;
  }
  return false;
}

std::optional<std::string> warnReuse(std::vector<DDL>& DDLs) {
  std::map<int, std::vector<int>> id_reuse_checker;
  for (size_t i = 0; i < DDLs.size(); i++) {
    if (id_reuse_checker.find(DDLs[i].id_) != id_reuse_checker.end()) {
      id_reuse_checker[DDLs[i].id_].push_back(static_cast<int>(i));
    } else {
      id_reuse_checker[DDLs[i].id_] = {static_cast<int>(i)};
    }
  }
  std::string message;
  for (const auto& c : id_reuse_checker) {
    if (c.second.size() > 1) {
      message += "Warning: The id " + std::to_string(c.first) +
                 " is reused in the following objects: ";
      for (size_t i = 0; i < c.second.size(); i++) {
        if (i != 0) message += ", ";
        message += std::to_string(c.second[i] + 1);
      }
      message += ".\n";
    }
  }
  if (message.empty()) {
    return std::nullopt;
  } else {
    return message;
  }
}
}  // namespace

CommandResult ddlManager::addDDL(const std::vector<std::string>& strs,
                                 const WarningCallback& warnUser,
                                 const FeedBackCallback& feedback) {
  if (!checkAddCommandValidity(strs)) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: Invalid parameters for the add command.",
                         {}};
  }
  std::string title = strs[0];
  std::string date = strs[2];
  std::string tag_title = "Undetermined";
  if (strs.size() == 5) {
    std::string option2 = strs[3];
    tag_title = strs[4];
    if (!checkTagOptionValidity(option2, tag_title)) {
      return CommandResult{CommandStatus::INVALID_PARAM,
                           "ERROR: Invalid parameters for the done command.",
                           {}};
    }
  }

  FileManager file_manager{};
  std::vector<DDL> DDLs;
  FileLoadResult load_result = file_manager.loadOrCreate(DDLs);
  if (!load_result.success) {
    return CommandResult{CommandStatus::FILE_ERROR, load_result.error_message,
                         load_result.warnings};
  }
  warnUser(warnReuse(DDLs).value_or(""));
  int next_id = 1;
  if (!DDLs.empty()) {
    next_id = DDLs[0].id_;
    for (size_t i = 1; i < DDLs.size(); i++) {
      if (DDLs[i].id_ > next_id) {
        next_id = DDLs[i].id_;
      }
    }
    next_id++;
  }
  DDLs.push_back(DDL(next_id, title, getNumberDate(date), tag_title, false));
  if (!file_manager.saveAllToJSON(DDLs)) {
    return CommandResult{CommandStatus::FILE_ERROR, load_result.error_message,
                         load_result.warnings};
  }
  feedback(std::to_string(next_id) + "\t" + title + "\t" + date + "\t" +
           tag_title + "\t0");
  return CommandResult{CommandStatus::SUCCEED, load_result.error_message,
                       load_result.warnings};
}

std::optional<std::vector<DDL>> ddlManager::listDDL(
    const std::vector<std::string>& strs, CommandResult& command_result,
    const WarningCallback& warnUser) {
  if (checkListCommandValidity(strs) == false) {
    // status = CommandStatus::INVALID_PARAM;

    command_result =
        CommandResult{CommandStatus::INVALID_PARAM,
                      "ERROR: Invalid parameters for the done command.",
                      {}};
    return std::nullopt;
  }
  FileManager file_manager{};
  std::vector<DDL> DDLs;
  FileLoadResult load_result = file_manager.loadOrCreate(DDLs);
  if (!load_result.success) {
    command_result = {CommandStatus::FILE_ERROR, load_result.error_message,
                      load_result.warnings};
    return std::nullopt;
  }
  warnUser(warnReuse(DDLs).value_or(""));
  if (strs.size() == 0) {
    command_result = {CommandStatus::SUCCEED, load_result.error_message,
                      load_result.warnings};
    return DDLs;
  } else {
    std::string tag_title = strs[1];
    command_result = {CommandStatus::SUCCEED, load_result.error_message,
                      load_result.warnings};
    std::vector<DDL> filtered_DDLs;
    for (const auto& ddl : DDLs) {
      if (ddl.tagTitle_ == tag_title) {
        filtered_DDLs.push_back(ddl);
      }
    }
    return filtered_DDLs;
  }
}

CommandResult ddlManager::doneDDL(const std::vector<std::string>& strs) {
  if (!checkDoneCommandValidity(strs)) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: Invalid parameters for the done command.",
                         {}};
  }
  std::string id_str = strs[1];
  int id = std::stoi(id_str);
  FileManager file_manager{};
  std::vector<DDL> DDLs;
  CommandResult command_result;
  FileLoadResult load_result = file_manager.loadOrCreate(DDLs);
  if (!load_result.success) {
    command_result = {CommandStatus::FILE_ERROR, load_result.error_message,
                      load_result.warnings};
    return command_result;
  }
  command_result.warnings = load_result.warnings;
  std::vector<int> id_reuse_checker;
  for (size_t i = 0; i < DDLs.size(); i++) {
    if (DDLs[i].id_ == id) {
      id_reuse_checker.push_back(i);
    }
  }
  if (id_reuse_checker.size() > 1) {
    command_result.status = CommandStatus::ID_REUSED;
    command_result.error_message =
        "ERROR: The id " + std::to_string(id) + " is reused in the file.";
    return command_result;
  }
  if (id_reuse_checker.size() == 0) {
    command_result.status = CommandStatus::NOT_FOUND;
    command_result.error_message =
        "ERROR: The id " + std::to_string(id) + " is not found in the file.";
    return command_result;
  }
  if (DDLs[id_reuse_checker[0]].done_) {
    command_result.status = CommandStatus::ALREADY_DONE;
    command_result.error_message =
        "ERROR: The DDL with the specified id is already done.";
    return command_result;
  }
  DDLs[id_reuse_checker[0]].done_ = true;

  if (!file_manager.saveAllToJSON(DDLs)) {
    command_result.status = CommandStatus::FILE_ERROR;
    command_result.error_message = "ERROR: Failed to save the file.";
    return command_result;
  }
  command_result.status = CommandStatus::SUCCEED;
  return command_result;
}

CommandResult ddlManager::removeDDL(const std::vector<std::string>& strs,
                                    const ConfirmCallback& askUserConfirm) {
  if (!checkRemoveCommandValidity(strs)) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: Invalid parameters for the remove command.",
                         {}};
  }
  FileManager file_manager{};
  std::vector<DDL> DDLs;
  FileLoadResult load_result = file_manager.loadOrCreate(DDLs);
  CommandResult command_result;
  if (!load_result.success) {
    command_result = {CommandStatus::FILE_ERROR, load_result.error_message,
                      load_result.warnings};
    return command_result;
  }
  command_result.warnings = load_result.warnings;
  if (strs.size() == 1) {  // --done
    for (size_t i = 0; i < DDLs.size(); i++) {
      if (DDLs[i].done_) {
        DDLs.erase(DDLs.begin() + i);
        i--;
      }
    }
    if (!file_manager.saveAllToJSON(DDLs)) {
      command_result.status = CommandStatus::FILE_ERROR;
      command_result.error_message = "ERROR: Fail to save the file.";
      return command_result;
    }
    command_result = {CommandStatus::SUCCEED, "", load_result.warnings};
    return command_result;
  } else {  // --id id
    int id = std::stoi(strs[1]);
    std::vector<int> id_reuse_checker;
    for (size_t i = 0; i < DDLs.size(); i++) {
      if (DDLs[i].id_ == id) {
        id_reuse_checker.push_back(i);
      }
    }
    if (id_reuse_checker.size() > 1) {
      command_result.status = CommandStatus::ID_REUSED;
      command_result.error_message =
          "ERROR: The id " + std::to_string(id) + " is reused in the file.";
      return command_result;
    }
    if (id_reuse_checker.size() == 0) {
      command_result.status = CommandStatus::NOT_FOUND;
      command_result.error_message =
          "ERROR: The id " + std::to_string(id) + " is not found in the file.";
      return command_result;
    }
    if (DDLs[id_reuse_checker[0]].done_) {
      DDLs.erase(DDLs.begin() + id_reuse_checker[0]);
      if (!file_manager.saveAllToJSON(DDLs)) {
        command_result.status = CommandStatus::FILE_ERROR;
        command_result.error_message = "ERROR: Fail to save the file.";
        return command_result;
      }
      command_result.status = CommandStatus::SUCCEED;
      return command_result;
    } else {
      if (!askUserConfirm("The DDL with the specified id is not done. Are you "
                          "sure to remove it?")) {
        command_result.status = CommandStatus::CANCELED;
        command_result.error_message = "ERROR: The operation is canceled.";
        return command_result;
      }
      DDLs.erase(DDLs.begin() + id_reuse_checker[0]);
      if (!file_manager.saveAllToJSON(DDLs)) {
        command_result.status = CommandStatus::FILE_ERROR;
        command_result.error_message = "ERROR: Fail to save the file.";
        return command_result;
      }
      command_result.status = CommandStatus::SUCCEED;
      return command_result;
    }
  }
}