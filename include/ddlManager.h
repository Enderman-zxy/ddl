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
  CommandResult addDDL(const AddOptions& options,
                       const WarningCallback& warnUser, const FeedBackCallback& feedback);
  std::optional<std::vector<DDL>> listDDL(const ListOptions& options,
                                          CommandResult& command_result, const WarningCallback& warnUser);
  CommandResult doneDDL(const DoneOptions& options);
  CommandResult undoneDDL(const UndoneOptions& options);
  CommandResult removeDDL(const RemoveOptions& options,
                          const ConfirmCallback& askUserConfirm);
  CommandResult changeDDL(const ChangeOptions& options,
                            const ConfirmCallback& askUserConfirm,
                            const FeedBackCallback& feedback);
                            // if the user change the due date, ask the user to confirm
                            // if the id is reused, refuse the change
                            // after the change, feedback is needed
 private:
};

/*
add "dll_title" --due yyyy-mm-dd [--tag "tag_title"]

list [--tag "tag_title"]/[--due yyyy-mm-dd] [--sort id/deadline/status]
default sort is by id instead of the order in the file

done --id id

remove --id id
should vertify whether the ddl is done, if not, should ask the user to confirm.
remove --done
*/