#include "../include/ArgumentParser.h"

#include "../include/Types.h"
#include "../include/util.h"

bool parseAddCommand(const std::vector<std::string>& strs,
                     AddOptions& options) {
  if (!checkAddCommandValidity(strs)) {
    return false;
  }
  options.title = strs[0];
  options.due_date = strs[2];
  if (strs.size() == 5) {
    options.tag_title = strs[4];
  } else {
    options.tag_title = "Undetermined";
  }
  return true;
}

bool parseListCommand(const std::vector<std::string>& strs,
                      ListOptions& options) {
  if (!checkListCommandValidity(strs)) {
    return false;
  }
  if (strs.size() == 0) {
    options.tag_title = "Undetermined";
    return true;
  }
  if (strs.size() == 2) {
    std::string option = strs[0];
    if (option == "--tag") {
      options.tag_title = strs[1];
    } else if (option == "--due") {
      options.due_date = getNumberDate(strs[1]);
    } else if (option == "--sort") {
      std::string sort_value = strs[1];
      if (sort_value == "id") {
        options.sort_by = SortBy::ID;
      } else if (sort_value == "deadline") {
        options.sort_by = SortBy::DEADLINE;
      } else if (sort_value == "status") {
        options.sort_by = SortBy::STATUS;
      }
    }
  }
  if (strs.size() == 4) {
    std::string fliter = strs[0];
    std::string value = strs[1];
    std::string sort_option = strs[2];
    std::string sort_value = strs[3];
    if (fliter == "--tag") {
      options.tag_title = value;
    } else if (fliter == "--due") {
      options.due_date = getNumberDate(value);
    }
    if (sort_value == "id") {
      options.sort_by = SortBy::ID;
    } else if (sort_value == "deadline") {
      options.sort_by = SortBy::DEADLINE;
    } else if (sort_value == "status") {
      options.sort_by = SortBy::STATUS;
    }
  }
  return true;
}

bool parseDoneCommand(const std::vector<std::string>& strs,
                      DoneOptions& options) {
  if (!checkDoneCommandValidity(strs)) {
    return false;
  }
  options.id = std::stoi(strs[1]);
  return true;
}

bool parseRemoveCommand(const std::vector<std::string>& strs,
                        RemoveOptions& options) {
  if (!checkRemoveCommandValidity(strs)) {
    return false;
  }
  if (strs.size() == 1) {
    options.remove_done = true;
  } else {
    options.remove_done = false;
    options.id = std::stoi(strs[1]);
  }
  return true;
}