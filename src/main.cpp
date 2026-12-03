#include <stddef.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "../include/InterationManager.h"
#include "../include/Types.h"
#include "../include/ddlManager.h"
#include "../third_party/nlohmann/json.hpp"

/**
 * @brief 检查第一个参数是否为add/list/done
 * @param 第一个参数
 * @return 是则返回true，否则返回false
 */
bool vertifyFirstParam(const std::string& s) {
  if (s == "add" || s == "list" || s == "done" || s == "remove") {
    return true;
  } else {
    return false;
  }
}

int main(int argc, char** argv) {
  try {
    InteractionManager interactionManager;
    std::vector<std::string> args;
    for (int i = 0; i < argc; i++) {
      args.push_back(argv[i]);
    }
    if (args.size() < 2) {
      interactionManager.printHelp();
      return 1;
    }
    if (!vertifyFirstParam(args[1])) {
      interactionManager.printHelp();
      return 1;
    }
    ddlManager manager;
    std::vector<std::string> strs;
    for (size_t i = 2; i < args.size(); i++) {
      strs.push_back(args[i]);
    }
    CommandResult command_result = {CommandStatus::SUCCEED, "", {}};
    if (args[1] == "add") {
      interactionManager.printError(manager.addDDL(
          strs,
          [&](const std::string& message) {
            interactionManager.printWarning(const_cast<std::string&>(message));
          },
          [&](const std::string& message) {
            interactionManager.printMessage(const_cast<std::string&>(message));
          }));
    } else if (args[1] == "list") {
      auto result = manager.listDDL(
          strs, command_result, [&](const std::string& message) {
            interactionManager.printWarning(const_cast<std::string&>(message));
          });
      if (result.has_value()) {
        interactionManager.printDDLList(
            result.value(), strs.size() == 0 ? "Undetermined" : strs[1]);
      } else {
        interactionManager.printError(command_result);
      }
    } else if (args[1] == "done") {
      interactionManager.printError(manager.doneDDL(strs));
    } else if (args[1] == "remove") {
      interactionManager.printError(
          manager.removeDDL(strs, [&](const std::string& message) {
            return interactionManager.askUserConfirm(message);
          }));
    } else if (args[1] == "help") {
      interactionManager.printHelp();
    } else {
      interactionManager.printHelp();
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

  return 0;
}