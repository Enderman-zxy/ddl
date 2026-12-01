#pragma once

#include <string>
#include <vector>


enum class CommandStatus { SUCCEED, FAIL };
enum class CommandType { ADD, LIST, DONE };

class ddlManager {
 public:
  ddlManager() = default;
  CommandStatus addDDL(const std::vector<std::string>& strs);
  CommandStatus listDDL(const std::vector<std::string>& strs);
  CommandStatus doneDDL(const std::vector<std::string>& strs);
  CommandStatus removeDDL(const std::vector<std::string>& strs);
 private:
  
  
};

/*
add "dll_title" --due yyyy-mm-dd [--tag "tag_title"]

list [--tag "tag_title"]

done --id id

remove --id id 
should vertify whether the ddl is done, if not, should ask the user to confirm.
remove --done
*/