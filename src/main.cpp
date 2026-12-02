#include <stddef.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "../include/FileManager.h"
#include "../include/ddlManager.h"
#include "../include/util.h"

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

void print_help() {
  std::cout << "Usage in Linux: ./ddl <add|list|done|remove>\n";
  std::cout << "Usage in Windows: ddl.exe <add|list|done|remove>\n";
  std::cout << "Options:\n";
  std::cout << "add \"dll_title\" --due yyyy-mm-dd [--tag \"tag_title\"]\n";
  std::cout << "list [--tag \"tag_title\"]\n";
  std::cout << "done --id id\n";
  std::cout << "remove --id id\n";
  std::cout << "remove --done\n";
}

bool transferFromTsvToJson() {
  FileManager file_manager{};
  if (!file_manager.checkTsvFilePath()) {
    return false;
  }
  std::cout << "data.tsv exists. Do you want to transfer the data from "
               "data.tsv to data.json (after this, the data.tsv will be "
               "renamed to data.tsv.bak)? (y/n): ";
  std::string input;
  std::getline(std::cin, input);
  if (input == "y" || input == "Y") {
    std::vector<DDL> transfer;
    if (file_manager.checkJsonFilePath()) {
      std::cout << "data.json already exists. Do you want to append or "
                   "overwrite? (a/o): ";
      std::string choice;
      std::getline(std::cin, choice);
      if (choice == "a" || choice == "A") {
        std::cout << "Since json file cannot be appended directly, the data in "
                     "data.json will be loaded first, and then the data from "
                     "data.tsv will be appended to it.\n";
        if (!file_manager.loadFromFileJSON(transfer)) {
          std::cerr << "ERROR: Fail to load the json file\n";
          return false;
        }
        if (!file_manager.loadTsvToJson(transfer)) {
          std::cerr << "ERROR: Fail to transfer the data from tsv to json\n";
          return false;
        }
        std::cout
            << "The data from data.tsv is appended to data.json successfully\n";
        if (!file_manager.renameTsvToBak()) {
          std::cout << "But the data.tsv cannot be renamed to data.tsv.bak. "
                       "Please rename it manually.\n";
          return false;
        }
        return true;
      } else if (choice == "o" || choice == "O") {
        std::cout << "The data in data.json will be overwritten by the data "
                     "from data.tsv\n";
        if (!file_manager.loadTsvToJson(transfer)) {
          std::cerr << "ERROR: Fail to transfer the data from tsv to json\n";
          return false;
        }
        std::cout << "The data in data.json is overwritten by the data from "
                     "data.tsv successfully\n";
        if (!file_manager.renameTsvToBak()) {
          std::cout << "But the data.tsv cannot be renamed to data.tsv.bak. "
                       "Please rename it manually.\n";
          return false;
        }
        return true;
      } else {
        std::cerr << "Invalid choice. The transfer is cancelled.\n";
        return false;
      }
    } else {
      std::cout
          << "data.json does not exist. It will be created automatically\n";
      if (!file_manager.loadTsvToJson(transfer)) {
        std::cerr << "ERROR: Fail to transfer the data from tsv to json\n";
        return false;
      }
      if (!file_manager.renameTsvToBak()) {
        std::cout << "But the data.tsv cannot be renamed to data.tsv.bak. "
                     "Please rename it manually.\n";
        return false;
      }
      return true;
    }
  } else {
    std::cout << "The transfer is cancelled\n";
    return false;
  }
}

int main(int argc, char** argv) {
  try {
    transferFromTsvToJson();
    std::vector<std::string> args;
    for (int i = 0; i < argc; i++) {
      args.push_back(argv[i]);
    }
    if (args.size() < 2) {
      print_help();
      return 1;
    }
    if (!vertifyFirstParam(args[1])) {
      print_help();
      return 1;
    }
    ddlManager manageer;
    std::vector<std::string> strs;
    for (size_t i = 2; i < args.size(); i++) {
      strs.push_back(args[i]);
    }
    CommandStatus status = CommandStatus::FAIL;
    if (args[1] == "add") {
      status = manageer.addDDL(strs);
    } else if (args[1] == "list") {
      status = manageer.listDDL(strs);
    } else if (args[1] == "done") {
      status = manageer.doneDDL(strs);
    } else if (args[1] == "remove") {
      status = manageer.removeDDL(strs);
    } else {
      print_help();
    }
    return status == CommandStatus::SUCCEED ? 0 : 1;
  } catch (const std::filesystem::filesystem_error& e) {
    std::cerr << "File system error: " << e.what() << " (" << e.path1()
              << ")\n";
    return 1;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  } catch (...) {
    std::cerr << "Unknown error\n";
    return 1;
  }

  return 0;
}