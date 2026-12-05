#pragma once
#include <optional>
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
  Theme askUserTheme();
  bool setCurrentTheme(const Theme& theme);
  Theme getdefaultTheme() const { return defaultTheme; }
 private:
  Theme currentTheme = {"gray", "magenta", "orange", "green"};
  Theme defaultTheme = {"gray", "magenta", "orange", "green"};
};