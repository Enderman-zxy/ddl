#include "../include/ddlManager.h"

#include <algorithm>
#include <ctime>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "../include/FileManager.h"
#include "../include/Types.h"
#include "../include/util.h"

namespace {
// 检查Add指令的标题、操作、日期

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

bool cmpID(const DDL& a, const DDL& b) { return a.id_ < b.id_; }
bool cmpDeadline(const DDL& a, const DDL& b) {
  return a.deadline_ < b.deadline_;
}
bool cmpStatus(const DDL& a, const DDL& b) {
  if (a.done_ != b.done_) {
    return a.done_ < b.done_;  // 未完成的排在前面
  }
  return a.deadline_ < b.deadline_;  // 如果状态相同，则按截止日期排序
}
}  // namespace

CommandResult ddlManager::addDDL(AddOptions const& options,
                                 const WarningCallback& warnUser,
                                 const FeedBackCallback& feedback) {
  AddOptions options_copy = options;  // 创建一个副本以便修改
  if (options_copy.title.empty()) {
    return CommandResult{
        CommandStatus::INVALID_PARAM, "ERROR: The title cannot be empty.", {}};
  }
  if (hasInvalidCharacters(options_copy.title)) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: The title contains invalid characters.",
                         {}};
  }
  if (!checkDate(options_copy.due_date)) {
    return CommandResult{
        CommandStatus::INVALID_PARAM, "ERROR: The due date is invalid.", {}};
  }
  if (options_copy.tag_title.empty()) {
    options_copy.tag_title = "Undetermined";
  }
  if (hasInvalidCharacters(options_copy.tag_title)) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: The tag title contains invalid characters.",
                         {}};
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
  DDLs.push_back(DDL(next_id, options_copy.title,
                     getNumberDate(options_copy.due_date),
                     options_copy.tag_title, false));
  if (!file_manager.saveAllToJSON(DDLs)) {
    return CommandResult{CommandStatus::FILE_ERROR, load_result.error_message,
                         load_result.warnings};
  }
  feedback(std::to_string(next_id) + "\t" + options_copy.title + "\t" +
           options_copy.due_date + "\t" + options_copy.tag_title + "\t0");
  return CommandResult{CommandStatus::SUCCEED, load_result.error_message,
                       load_result.warnings};
}

std::optional<std::vector<DDL>> ddlManager::listDDL(
    const ListOptions& options, CommandResult& command_result,
    const WarningCallback& warnUser) {
  if (!options.tag_title.empty() && hasInvalidCharacters(options.tag_title)) {
    return std::nullopt;
  }
  if (!options.due_date.empty() && !checkDate(options.due_date)) {
    return std::nullopt;
  }
  Date due_date;
  if (!options.due_date.empty()) {
    due_date = getNumberDate(options.due_date);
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
  std::vector<DDL> filtered_DDLs;
  if (options.tag_title == "Undetermined" && due_date.year_ == 0 &&
      due_date.month_ == 0 && due_date.mday_ == 0) {  // no fliter
    command_result = {CommandStatus::SUCCEED, load_result.error_message,
                      load_result.warnings};
    filtered_DDLs = DDLs;
  } else if (options.tag_title == "Undetermined" &&
             (due_date.year_ != 0 || due_date.month_ != 0 ||
              due_date.mday_ != 0)) {  // fliter by due date
    command_result = {CommandStatus::SUCCEED, load_result.error_message,
                      load_result.warnings};

    for (const auto& ddl : DDLs) {
      if (ddl.deadline_ == due_date) {
        filtered_DDLs.push_back(ddl);
      }
    }
  } else {  // fliter by tag title
    std::string tag_title = options.tag_title;
    command_result = {CommandStatus::SUCCEED, load_result.error_message,
                      load_result.warnings};
    for (const auto& ddl : DDLs) {
      if (ddl.tag_ == tag_title) {
        filtered_DDLs.push_back(ddl);
      }
    }
  }
  if (options.sort_by == SortBy::ID) {
    std::sort(filtered_DDLs.begin(), filtered_DDLs.end(), cmpID);
  } else if (options.sort_by == SortBy::Deadline) {
    std::sort(filtered_DDLs.begin(), filtered_DDLs.end(), cmpDeadline);
  } else if (options.sort_by == SortBy::Status) {
    std::sort(filtered_DDLs.begin(), filtered_DDLs.end(), cmpStatus);
  }
  return filtered_DDLs;
}

CommandResult ddlManager::doneDDL(const DoneOptions& options) {
  if (options.id <= 0) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: The id must be a positive integer.",
                         {}};
  }
  int id = options.id;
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

CommandResult ddlManager::undoneDDL(const UndoneOptions& options) {
  if (options.id <= 0) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: The id must be a positive integer.",
                         {}};
  }
  int id = options.id;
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
  if (!DDLs[id_reuse_checker[0]].done_) {
    command_result.status = CommandStatus::ALREADY_DONE;
    command_result.error_message =
        "ERROR: The DDL with the specified id is already undone.";
    return command_result;
  }
  DDLs[id_reuse_checker[0]].done_ = false;

  if (!file_manager.saveAllToJSON(DDLs)) {
    command_result.status = CommandStatus::FILE_ERROR;
    command_result.error_message = "ERROR: Failed to save the file.";
    return command_result;
  }
  command_result.status = CommandStatus::SUCCEED;
  return command_result;
}

CommandResult ddlManager::removeDDL(const RemoveOptions& options,
                                    const ConfirmCallback& askUserConfirm) {
  if (options.id <= 0 && !options.remove_done) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: The id must be a positive integer.",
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
  if (options.remove_done) {  // --done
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
    int id = options.id;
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

CommandResult ddlManager::changeDDL(const ChangeOptions& options,
                                    const ConfirmCallback& askUserConfirm,
                                    const FeedBackCallback& feedback) {
  if (options.id <= 0) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: The id must be a positive integer.",
                         {}};
  }
  if (!options.new_title && !options.new_due_date && !options.new_tag_title) {
    return CommandResult{CommandStatus::INVALID_PARAM,
                         "ERROR: At least one of new_title, new_due_date, or "
                         "new_tag_title must be specified.",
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
  std::vector<int> id_reuse_checker;
  for (size_t i = 0; i < DDLs.size(); i++) {
    if (DDLs[i].id_ == options.id) {
      id_reuse_checker.push_back(i);
    }
  }
  if (id_reuse_checker.size() > 1) {
    command_result.status = CommandStatus::ID_REUSED;
    command_result.error_message = "ERROR: The id " +
                                   std::to_string(options.id) +
                                   " is reused in the file.";
    return command_result;
  }
  if (id_reuse_checker.size() == 0) {
    command_result.status = CommandStatus::NOT_FOUND;
    command_result.error_message = "ERROR: The id " +
                                   std::to_string(options.id) +
                                   " is not found in the file.";
    return command_result;
  }
  int index = id_reuse_checker[0];
  if (options.new_title) {
    if (options.new_title->empty()) {
      return CommandResult{CommandStatus::INVALID_PARAM,
                           "ERROR: The new title cannot be empty.",
                           {}};
    }
    if (hasInvalidCharacters(*options.new_title)) {
      return CommandResult{CommandStatus::INVALID_PARAM,
                           "ERROR: The new title contains invalid characters.",
                           {}};
    }
    DDLs[index].title_ = *options.new_title;
  }
  if (options.new_due_date) {
    if (!checkDate(*options.new_due_date)) {
      return CommandResult{CommandStatus::INVALID_PARAM,
                           "ERROR: The new due date is invalid.",
                           {}};
    }
    if (!askUserConfirm("Are you sure to change the due date?")) {
      command_result.status = CommandStatus::CANCELED;
      command_result.error_message = "ERROR: The operation is canceled.";
      return command_result;
    }
    DDLs[index].deadline_ = getNumberDate(*options.new_due_date);
  }
  if (options.new_tag_title) {
    if (options.new_tag_title->empty()) {
      DDLs[index].tag_ = "Undetermined";
    } else {
      if (hasInvalidCharacters(*options.new_tag_title)) {
        return CommandResult{
            CommandStatus::INVALID_PARAM,
            "ERROR: The new tag title contains invalid characters.",
            {}};
      }
      DDLs[index].tag_ = *options.new_tag_title;
    }
  }
  if (!file_manager.saveAllToJSON(DDLs)) {
    command_result.status = CommandStatus::FILE_ERROR;
    command_result.error_message = "ERROR: Fail to save the file.";
    return command_result;
  }
  feedback(std::to_string(DDLs[index].id_) + "\t" + DDLs[index].title_ + "\t" +
           std::to_string(DDLs[index].deadline_.year_) + "-" +
           std::to_string(DDLs[index].deadline_.month_) + "-" +
           std::to_string(DDLs[index].deadline_.mday_) + "\t" +
           DDLs[index].tag_ + "\t" + std::to_string(DDLs[index].done_));
  command_result.status = CommandStatus::SUCCEED;
  return command_result;
}