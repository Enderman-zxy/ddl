#pragma once
#include <string>
#include <vector>
#include "Types.h"

struct DDL;

class InteractionManager {
 public:
  void printHelp();
  void printError(const CommandResult& command_result);
  void printMessage(const std::string& message);
  void printDDLList(const std::vector<DDL>& DDLs, std::string tagTitle);
  bool askUserConfirm(const std::string& message);
  void printWarning(const std::string& message);
  MigrationAction askUserMigrationAction();
};