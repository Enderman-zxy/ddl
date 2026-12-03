#include "../include/InteractionManager.h"

#include <stddef.h>

#include <iostream>

#include "../include/Types.h"
#include "../include/util.h"

void InteractionManager::printHelp() {
  std::cout << "Usage in Linux: ./ddl <add|list|done|remove>\n";
  std::cout << "Usage in Windows: ddl.exe <add|list|done|remove>\n";
  std::cout << "Options:\n";
  std::cout << "add \"dll_title\" --due yyyy-mm-dd [--tag \"tag_title\"]\n";
  std::cout << "list [--tag \"tag_title\"]\n";
  std::cout << "done --id id\n";
  std::cout << "remove --id id\n";
  std::cout << "remove --done\n";
}

void InteractionManager::printError(CommandResult command_result) {
  if (command_result.error_message != "") {
    std::cerr << command_result.error_message << "\n";
  }
  for (size_t i = 0; i < command_result.warnings.size(); i++) {
    if (i != 0) std::cerr << "\n";
    std::cerr << command_result.warnings[i];
  }
  CommandStatus status = command_result.status;
  if (status == CommandStatus::INVALID_PARAM) {
    // std::cerr << "ERROR: Invalid Param\n";
    std::cerr << "Please run the command \'help\' to see the usage\n";
  } else if (status == CommandStatus::CANCELED) {
    // std::cerr << "The operation is canceled\n";
  } else if (status == CommandStatus::NOT_FOUND) {
    // std::cerr << "ERROR: The DDL with the specified id is not found\n";
  } else if (status == CommandStatus::ALREADY_DONE) {
    // std::cerr << "The DDL with the specified id is already done\n";
  } else if (status == CommandStatus::ID_REUSED) {
    // std::cerr << "ERROR: The specified id is reused\n";
  } else if (status == CommandStatus::FILE_ERROR) {
    // std::cerr << "ERROR: File operation failed\n";
  } else if (status == CommandStatus::SUCCEED) {
    std::cout << "Succeed\n";
  } else {
    std::cerr << "ERROR: Unknown error occurred\n";
  }
}

void InteractionManager::printMessage(const std::string& message) {
  if (message != "") std::cout << message << "\n";
}

void InteractionManager::printWarning(const std::string& message) {
  if (message != "") std::cerr << message << "\n";
}

void InteractionManager::printDDLList(const std::vector<DDL>& DDLs,
                                      std::string tagTitle) {
  Date now = fetchCurrentDate();
  for (size_t i = 0; i < DDLs.size(); i++) {
    if (tagTitle == "Undetermined" || DDLs[i].tagTitle_ == tagTitle) {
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
  }
  if (DDLs.size() == 0) {
    std::cout << "The DDL list is empty\n";
  }
}

bool InteractionManager::askUserConfirm(const std::string message) {
  std::cout << message << " (y/n): ";
  std::string input;
  std::getline(std::cin, input);
  return (input == "y" || input == "Y");
}

MigrationAction InteractionManager::askUserMigrationAction() {
  while (true) {
    std::cout << "data.json already exists. Do you want to overwrite or append "
                 "(o for overwrite, a for append, c for cancel)?\n";
    std::string input;
    std::getline(std::cin, input);
    if (input == "o" || input == "O") {
      return MigrationAction::OVERWRITE;
    } else if (input == "a" || input == "A") {
      return MigrationAction::APPEND;
    } else if (input == "c" || input == "C") {
      return MigrationAction::CANCEL;
    } else {
      std::cout << "Invalid input. Please enter 'o', 'a', or 'c'.\n";
    }
  }
}