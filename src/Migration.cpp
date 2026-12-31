#include "../include/Migration.h"

#include <string>
#include <system_error>
#include <vector>

#include "../include/FileManager.h"
#include "../include/InteractionManager.h"
#include "../include/Types.h"
#include "../include/util.h"

bool handleTsvToJsonMigration(InteractionManager& interaction_manager,
                              FileManager& file_manager) {
  if (!file_manager.checkTsvFilePath()) {
    return true;
  }
  std::string message =
      "A TSV file is detected. Do you want to migrate the data from TSV to "
      "JSON? (y/n)";
  if (!interaction_manager.askUserConfirm(message)) {
    return true;
  }
  std::vector<DDL> transfer;
  FileOperationResult result = file_manager.loadFromFileTSV(transfer);
  if (!result.success) {
    interaction_manager.printError(CommandResult{
        CommandStatus::FILE_ERROR, result.error_message, result.warnings});
    return false;
  }
  if (file_manager.checkJsonFilePath()) {
    MigrationAction action = interaction_manager.askUserMigrationAction();
    if (action == MigrationAction::Cancel) {
      return true;
    } else if (action == MigrationAction::Append) {
      std::vector<DDL> existing;
      FileOperationResult load_result = file_manager.loadFromFileJSON(existing);
      if (!load_result.success) {
        interaction_manager.printError(CommandResult{CommandStatus::FILE_ERROR,
                                                     load_result.error_message,
                                                     load_result.warnings});
        return false;
      }
      transfer.insert(transfer.end(), existing.begin(), existing.end());
    }
    if (!file_manager.saveAllToJSON(transfer)) {
      interaction_manager.printError(CommandResult{
          CommandStatus::FILE_ERROR, "Failed to save the JSON file.", {}});
      return false;
    }
    file_manager.renameTsvToBak();
    return true;
  } else {
    if (!file_manager.saveAllToJSON(transfer)) {
      interaction_manager.printError(CommandResult{
          CommandStatus::FILE_ERROR, "Failed to save the JSON file.", {}});
      return false;
    }
    if (file_manager.renameTsvToBak()) {
      interaction_manager.printError(CommandResult{CommandStatus::FILE_ERROR,
                                                   "Failed to rename the TSV "
                                                   "file to .bak.",
                                                   {}});
      return false;
    }
    interaction_manager.printMessage(
        "Migration from TSV to JSON completed successfully.");
    return true;
  }
}