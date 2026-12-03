#pragma once
#include <string>
#include <vector>
#include "Types.h"

struct DDL;
struct CommandResult;

class InteractionManager {
 public:
  void printHelp();
  void printError(CommandResult command_result);
  void printMessage(std::string& message);
  void printDDLList(const std::vector<DDL>& DDLs, std::string tagTitle);
  bool askUserConfirm(std::string message);
  void printWarning(std::string& message);
  MigrationAction askUserMigrationAction();
};