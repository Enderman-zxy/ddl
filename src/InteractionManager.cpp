#include "../include/InteractionManager.h"

#include <stddef.h>

#include <iostream>
#include <map>
#include <optional>

#include "../include/Types.h"
#include "../include/util.h"

namespace {

enum class Color {
  RED,
  ORANGE,
  YELLOW,
  BLUE,
  GREEN,
  CYAN,
  MAGENTA,
  GRAY,
  PURPLE,
  RESET
};

std::map<std::string, Color> colorMap = {
    {"red", Color::RED},         {"RED", Color::RED},
    {"orange", Color::ORANGE},   {"ORANGE", Color::ORANGE},
    {"yellow", Color::YELLOW},   {"YELLOW", Color::YELLOW},
    {"blue", Color::BLUE},       {"BLUE", Color::BLUE},
    {"green", Color::GREEN},     {"GREEN", Color::GREEN},
    {"magenta", Color::MAGENTA}, {"MAGENTA", Color::MAGENTA},
    {"gray", Color::GRAY},       {"GRAY", Color::GRAY},
    {"purple", Color::PURPLE},   {"PURPLE", Color::PURPLE},
    {"cyan", Color::CYAN},       {"Cyan", Color::CYAN}};

inline std::ostream& operator<<(std::ostream& os, Color color) {
  switch (color) {
    case Color::RED:
      return os << "\033[31m";
    case Color::ORANGE:
      return os << "\033[38;5;208m";
    case Color::YELLOW:
      return os << "\033[33m";
    case Color::BLUE:
      return os << "\033[34m";
    case Color::GREEN:
      return os << "\033[32m";
    case Color::CYAN:
      return os << "\033[36m";
    case Color::MAGENTA:
      return os << "\033[35m";
    case Color::GRAY:
      return os << "\033[90m";
    case Color::PURPLE:
      return os << "\033[38;5;93m";
    case Color::RESET:
      return os << "\033[0m";
    default:
      return os;
  }
}

bool vertifyTheme(const Theme& theme) {
  for (const auto& color : {theme.done_color, theme.overdue_color,
                            theme.today_color, theme.upcoming_color}) {
    if (colorMap.find(color) == colorMap.end()) {
      return false;
    }
  }
  return true;
}

// std::string getAnsiColorCode(const std::string& colorName) {}
}  // namespace

void InteractionManager::printHelp() {
  std::cout << "Usage in Linux: ./ddl <add|list|done|remove|theme>\n";
  std::cout << "Usage in Windows: ddl.exe <add|list|done|remove|theme>\n";
  std::cout << "Options:\n";
  std::cout << "add \"dll_title\" --due yyyy-mm-dd [--tag \"tag_title\"]\n";
  std::cout << "list [--tag \"tag_title\"]\n";
  std::cout << "done --id id\n";
  std::cout << "remove --id id\n";
  std::cout << "remove --done\n";
  std::cout << "theme\n";
}

void InteractionManager::printError(const CommandResult& command_result) {
  if (command_result.error_message != "") {
    std::cerr << Color::RED << command_result.error_message << Color::RESET
              << "\n";
  }
  for (size_t i = 0; i < command_result.warnings.size(); i++) {
    if (i != 0) std::cerr << "\n";
    std::cerr << Color::YELLOW << command_result.warnings[i] << Color::RESET
              << "\n";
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
    std::cerr << Color::RED << "ERROR: Unknown error occurred" << Color::RESET
              << "\n";
  }
}

void InteractionManager::printMessage(const std::string& message) {
  if (message != "") {
    std::cout << message << "\n";
  }
}

void InteractionManager::printWarning(const std::string& message) {
  if (message != "") {
    std::cout << Color::YELLOW << message << Color::RESET << "\n";
  }
}

void InteractionManager::printDDLList(const std::vector<DDL>& DDLs,
                                      std::string tagTitle) {
  Date now = fetchCurrentDate();
  for (size_t i = 0; i < DDLs.size(); i++) {
    if (tagTitle == "Undetermined" || DDLs[i].tagTitle_ == tagTitle) {
      if (DDLs[i].done_) {
        std::cout << colorMap[currentTheme.done_color] << DDLs[i]
                  << Color::RESET << "\n";
      } else {
        if (DDLs[i].deadline_ < now) {
          std::cout << colorMap[currentTheme.overdue_color] << DDLs[i]
                    << "\t*Overdue" << Color::RESET << "\n";
        } else if (DDLs[i].deadline_ == now) {
          std::cout << colorMap[currentTheme.today_color] << DDLs[i]
                    << "\t*Today" << Color::RESET << "\n";
        } else {
          std::cout << colorMap[currentTheme.upcoming_color] << DDLs[i]
                    << Color::RESET << "\n";
        }
      }
    }
  }
  if (DDLs.size() == 0) {
    std::cout << "The DDL list is empty\n";
  }
}

bool InteractionManager::askUserConfirm(const std::string& message) {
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

bool InteractionManager::setCurrentTheme(const Theme& theme) {
  if (!vertifyTheme(theme)) {
    printWarning("Invalid theme. Default theme will be used.");
    return false;
  }
  currentTheme = theme;
  return true;
}

Theme InteractionManager::askUserTheme() {
  std::cout << "Please enter the colors for the following categories "
               "(available colors: red, orange, yellow, blue, green, magenta, "
               "gray, purple, cyan):\n";
  std::string done_color, overdue_color, today_color, upcoming_color;
  std::cout << "Done: ";
  do {
    std::getline(std::cin, done_color);
    if (colorMap.find(done_color) == colorMap.end()) {
      std::cout << "Invalid color. Please enter a valid color for Done: ";
    }
  } while (colorMap.find(done_color) == colorMap.end());
  std::cout << colorMap[done_color] << "This is how the Done color looks like"
            << Color::RESET << "\n";
  std::cout << "Overdue: ";
  do {
    std::getline(std::cin, overdue_color);
    if (colorMap.find(overdue_color) == colorMap.end()) {
      std::cout << "Invalid color. Please enter a valid color for Overdue: ";
    }
  } while (colorMap.find(overdue_color) == colorMap.end());
  std::cout << colorMap[overdue_color]
            << "This is how the Overdue color looks like" << Color::RESET
            << "\n";
  std::cout << "Today: ";
  do {
    std::getline(std::cin, today_color);
    if (colorMap.find(today_color) == colorMap.end()) {
      std::cout << "Invalid color. Please enter a valid color for Today: ";
    }
  } while (colorMap.find(today_color) == colorMap.end());
  std::cout << colorMap[today_color] << "This is how the Today color looks like"
            << Color::RESET << "\n";
  std::cout << "Upcoming: ";
  do {
    std::getline(std::cin, upcoming_color);
    if (colorMap.find(upcoming_color) == colorMap.end()) {
      std::cout << "Invalid color. Please enter a valid color for Upcoming: ";
    }
  } while (colorMap.find(upcoming_color) == colorMap.end());
  std::cout << colorMap[upcoming_color]
            << "This is how the Upcoming color looks like" << Color::RESET
            << "\n";
  currentTheme = {done_color, overdue_color, today_color, upcoming_color};
  return currentTheme;
}
