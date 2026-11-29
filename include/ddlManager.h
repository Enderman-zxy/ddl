#pragma once

#include <filesystem>
#include <ostream>
#include <string>
#include <tuple>
#include <vector>

#include "util.h"
#include "FileManager.h"

enum class CommandStatus { SUCCEED, FAIL };
enum class CommandType { ADD, LIST, DONE };

class ddlManager {
 public:
  ddlManager() = default;
  CommandStatus addDDL(const std::vector<std::string>& strs);
  CommandStatus listDDL(const std::vector<std::string>& strs);

 private:
  
  
};

/*
add "dll_title" --due yyyy-mm-dd [--tag "tag_title"]
list [--tag "tag_title"]
*/