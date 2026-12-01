#include <stddef.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "../include/ddlManager.h"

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

int main(int argc, char** argv) {
  try {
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