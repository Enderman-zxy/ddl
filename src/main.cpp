#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <stddef.h>

#include "../include/ddlManager.h"

/**
 * @brief 检查第一个参数是否为add/list/done
 * @param 第一个参数
 * @return 是则返回true，否则返回false
 */
bool vertifyFirstParam(const std::string& s) {
  if (s == "add" || s == "list" || s == "done") {
    return true;
  } else {
    return false;
  }
}

int main(int argc, char** argv) {
  try {
    std::vector<std::string> args;
    for (int i = 0; i < argc; i++) {
      args.push_back(argv[i]);
    }
    if (args.size() < 2) {
      std::cout << "Usage: ddl <add|list|done>\n";
      return 1;
    }
    if (!vertifyFirstParam(args[1])) {
      std::cout << "Usage: ddl <add|list|done>\n";
      return 1;
    }
    ddlManager manageer;
    if (args[1] == "add") {
      std::vector<std::string> strs;
      for (size_t i = 2; i < args.size(); i++) {
        strs.push_back(args[i]);
      }
      CommandStatus status = manageer.addDDL(strs);
      return status == CommandStatus::SUCCEED ? 0 : 1;
    }
    if (args[1] == "list") {
      std::vector<std::string> strs;
      for (size_t i = 2; i < args.size(); i++) {
        strs.push_back(args[i]);
      }
      CommandStatus status =  manageer.listDDL(strs);
      return status == CommandStatus::SUCCEED ? 0 : 1;
    }
    if (args[1] == "done") {
      std::vector<std::string> strs;
      for (size_t i = 2; i < args.size(); i++) {
        strs.push_back(args[i]);
      }
      CommandStatus status = manageer.doneDDL(strs);
      return status == CommandStatus::SUCCEED ? 0 : 1;
    }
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