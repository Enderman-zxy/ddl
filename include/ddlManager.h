#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "Types.h"
#include "util.h"

using ConfirmCallback = std::function<bool(const std::string&)>;
using WarningCallback = std::function<void(const std::string&)>;
using FeedBackCallback = std::function<void(const std::string&)>;

class ddlManager {
 public:
  ddlManager() = default;
  CommandResult addDDL(const std::vector<std::string>& strs,
                       const WarningCallback& warnUser, const FeedBackCallback& feedback);
  std::optional<std::vector<DDL>> listDDL(const std::vector<std::string>& strs,
                                          CommandResult& command_result, const WarningCallback& warnUser);
  CommandResult doneDDL(const std::vector<std::string>& strs);
  CommandResult removeDDL(const std::vector<std::string>& strs,
                          const ConfirmCallback& askUserConfirm);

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