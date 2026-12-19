#include <stddef.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "../include/ArgumentParser.h"
#include "../include/FileManager.h"
#include "../include/InteractionManager.h"
#include "../include/Migration.h"
#include "../include/Types.h"
#include "../include/ddlManager.h"
#include "../third_party/CLI11/CLI11.hpp"
#include "../third_party/nlohmann/json.hpp"

/**
 * @brief 检查第一个参数是否为add/list/done
 * @param 第一个参数
 * @return 是则返回true，否则返回false
 */
bool vertifyFirstParam(const std::string& s) {
  if (s == "add" || s == "list" || s == "done" || s == "remove" ||
      s == "help" || s == "theme") {
    return true;
  } else {
    return false;
  }
}

int main(int argc, char** argv) {
  try {
    InteractionManager interaction_manager;
    std::vector<std::string> args;
    FileManager file_manager;
    Theme theme;
    if (file_manager.loadThemeConfig(theme).success) {
      if (!interaction_manager.setCurrentTheme(theme)) {
        interaction_manager.setCurrentTheme(
            interaction_manager.getdefaultTheme());
      }
    } else {
      interaction_manager.printError({CommandStatus::FILE_ERROR,
                                      "ERROR: Failed to load the theme config "
                                      "file. Default theme will be used.",
                                      {}});
      interaction_manager.setCurrentTheme(
          interaction_manager.getdefaultTheme());
    }
    if (!handleTsvToJsonMigration(interaction_manager, file_manager)) {
      return 1;
    }
    for (int i = 0; i < argc; i++) {
      args.push_back(argv[i]);
    }
    if (args.size() < 2) {
      interaction_manager.printHelp();
      return 1;
    }
    if (!vertifyFirstParam(args[1])) {
      interaction_manager.printHelp();
      return 1;
    }
    ddlManager manager;
    std::vector<std::string> strs;
    for (size_t i = 2; i < args.size(); i++) {
      strs.push_back(args[i]);
    }
    if (strs[strs.size() - 1] == "--silent") {
      interaction_manager.setSilent(true);
      strs.pop_back();
    }
    CommandResult command_result = {CommandStatus::SUCCEED, "", {}};
    if (args[1] == "add") {
      AddOptions options;
      if (!parseAddCommand(strs, options)) {
        interaction_manager.printError(
            {CommandStatus::INVALID_PARAM,
             "ERROR: Invalid parameters for the add command.",
             {}});
        return 1;
      }
      interaction_manager.printError(manager.addDDL(
          options,
          [&](const std::string& message) {
            interaction_manager.printWarning(const_cast<std::string&>(message));
          },
          [&](const std::string& message) {
            interaction_manager.printMessage(const_cast<std::string&>(message));
          }));
    } else if (args[1] == "list") {
      if (interaction_manager.isSilent()) {
        interaction_manager.printError({CommandStatus::INVALID_PARAM,
                                        "ERROR: The --silent option is not "
                                        "supported for the list command.",
                                        {}});
        return 1;
      }

      ListOptions options;
      if (!parseListCommand(strs, options)) {
        interaction_manager.printError(
            {CommandStatus::INVALID_PARAM,
             "ERROR: Invalid parameters for the list command.",
             {}});
        return 1;
      }
      auto result = manager.listDDL(
          options, command_result, [&](const std::string& message) {
            interaction_manager.printWarning(const_cast<std::string&>(message));
          });
      if (result.has_value()) {
        interaction_manager.printDDLList(result.value());
      } else {
        interaction_manager.printError(command_result);
      }
    } else if (args[1] == "done") {
      DoneOptions options;
      if (!parseDoneCommand(strs, options)) {
        interaction_manager.printError(
            {CommandStatus::INVALID_PARAM,
             "ERROR: Invalid parameters for the done command.",
             {}});
        return 1;
      }
      interaction_manager.printError(manager.doneDDL(options));
    } else if (args[1] == "remove") {
      RemoveOptions options;
      if (!parseRemoveCommand(strs, options)) {
        interaction_manager.printError(
            {CommandStatus::INVALID_PARAM,
             "ERROR: Invalid parameters for the remove command.",
             {}});
        return 1;
      }
      interaction_manager.printError(
          manager.removeDDL(options, [&](const std::string& message) {
            return interaction_manager.askUserConfirm(message);
          }));
    } else if (args[1] == "help") {
      interaction_manager.printHelp();
    } else if (args[1] == "theme") {
      Theme theme = interaction_manager.askUserTheme();
      if (!file_manager.saveThemeConfig(theme)) {
        std::cerr << "ERROR: Failed to save the theme config file.\n";
        return 1;
      }
    } else {
      interaction_manager.printHelp();
      return 1;
    }
    return command_result.status == CommandStatus::SUCCEED ? 0 : 1;
  } catch (const nlohmann::json::parse_error& e) {
    std::cerr << "JSON parse error: " << e.what() << "\n";
    return 1;
  } catch (const std::filesystem::filesystem_error& e) {
    std::cerr << "File system error: " << e.what() << " (" << e.path1()
              << ")\n";
    return 1;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  } catch (...) {
    std::cerr << "An unknown error occurred.\n";
    return 1;
  }
}