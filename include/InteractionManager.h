#pragma once
#include <string>
#include <vector>

#include "Types.h"

/**
 * @brief 处理用户交互的类，负责打印信息、获取用户输入等
 */

struct DDL;

class InteractionManager {
 public:
  void printHelp();
  void printError(const CommandResult& command_result);
  void printMessage(const std::string& message);
  void printDDLList(const std::vector<DDL>& DDLs);
  bool askUserConfirm(const std::string& message);
  void printWarning(const std::string& message);
  MigrationAction askUserMigrationAction();
  Theme askUserTheme();
  bool setCurrentTheme(const Theme& theme);
  Theme getdefaultTheme() const { return defaultTheme; }
  void setSilent(bool value) { silent = value; }
  bool isSilent() const { return silent; }
 private:
  Theme currentTheme = {"gray", "magenta", "orange", "green"};
  Theme defaultTheme = {"gray", "magenta", "orange", "green"};
  bool silent = false;
};