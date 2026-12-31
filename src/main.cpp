#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../include/FileManager.h"
#include "../include/InteractionManager.h"
#include "../include/Migration.h"
#include "../include/Types.h"
#include "../include/WebServer.h"
#include "../include/ddlManager.h"
#include "../third_party/CLI11/CLI11.hpp"

int main(int argc, char** argv) {
  bool silent = false;
  CommandStatus final_status = CommandStatus::SUCCEED;
  InteractionManager interaction_manager;
  FileManager file_manager;
  Theme theme;
  if (file_manager.loadThemeConfig(theme).success) {
    if (!interaction_manager.setCurrentTheme(theme)) {
      interaction_manager.setCurrentTheme(
          interaction_manager.getdefaultTheme());
    }
  } else {
    if (file_manager.checkConfigFilePath()) {
      interaction_manager.printError({CommandStatus::FILE_ERROR,
                                      "ERROR: Failed to load the theme config "
                                      "file. Default theme will be used.",
                                      {}});
    }
    // 如果文件存在才打印错误信息，否则说明是第一次运行，直接使用默认主题
    interaction_manager.setCurrentTheme(interaction_manager.getdefaultTheme());
  }
  if (!handleTsvToJsonMigration(interaction_manager, file_manager)) {
    return 1;
  }

  CLI::App app{"DDL Manager"};
  argv = app.ensure_utf8(argv);
  AddOptions add_options;
  ListOptions list_options;
  DoneOptions done_options;
  UndoneOptions undone_options;
  RemoveOptions remove_options;
  ChangeOptions change_options;

  auto* add_cmd = app.add_subcommand("add", "Add a new DDL");
  add_cmd->add_option("title", add_options.title, "Title of the DDL")
      ->required();
  add_cmd->add_option("--due", add_options.due_date, "Due date of the DDL")
      ->required();
  add_cmd->add_option("--tag", add_options.tag_title, "Tag of the DDL");
  add_cmd->add_flag("-q,--silent", silent, "Silent mode (no output)");
  add_cmd->callback([&]() {
    interaction_manager.setSilent(silent);
    ddlManager manager;
    auto command_result = manager.addDDL(
        add_options,
        [&](const std::string& message) {
          interaction_manager.printWarning(message);
        },
        [&](const std::string& message) {
          interaction_manager.printMessage(message);
        });
    interaction_manager.printError(command_result);
    final_status = command_result.status;
  });

  std::string tmp_str = "id";
  auto* list_cmd = app.add_subcommand("list", "List DDLs");
  list_cmd->add_option("--due", list_options.due_date, "Filter by due date");
  list_cmd->add_option("--tag", list_options.tag_title, "Filter by tag");
  list_cmd->add_option("--sort", tmp_str, "Sort by (id, deadline, status)")
      ->check(CLI::IsMember({"id", "deadline", "status"}));
  list_cmd->callback([&]() {
    ddlManager manager;
    if (tmp_str == "id") {
      list_options.sort_by = SortBy::ID;
    } else if (tmp_str == "deadline") {
      list_options.sort_by = SortBy::Deadline;
    } else if (tmp_str == "status") {
      list_options.sort_by = SortBy::Status;
    }
    CommandResult command_result = {CommandStatus::FAIL, "", {}};
    auto result = manager.listDDL(
        list_options, command_result, [&](const std::string& message) {
          interaction_manager.printWarning(const_cast<std::string&>(message));
        });
    if (result.has_value()) {
      interaction_manager.printDDLList(result.value());
      final_status = CommandStatus::SUCCEED;
    } else {
      interaction_manager.printError(command_result);
      final_status = command_result.status;
    }
  });

  auto* done_cmd = app.add_subcommand("done", "Mark a DDL as done");
  done_cmd->add_option("--id", done_options.id, "ID of the DDL to mark as done")
      ->required();
  done_cmd->add_flag("-q,--silent", silent, "Silent mode (no output)");
  done_cmd->callback([&]() {
    interaction_manager.setSilent(silent);
    ddlManager manager;
    auto command_result = manager.doneDDL(done_options);
    interaction_manager.printError(command_result);
    final_status = command_result.status;
  });

  auto* undone_cmd = app.add_subcommand("undone", "Mark a DDL as undone");
  undone_cmd
      ->add_option("--id", undone_options.id, "ID of the DDL to mark as undone")
      ->required();
  undone_cmd->add_flag("-q,--silent", silent, "Silent mode (no output)");
  undone_cmd->callback([&]() {
    interaction_manager.setSilent(silent);
    ddlManager manager;
    auto command_result = manager.undoneDDL(undone_options);
    interaction_manager.printError(command_result);
    final_status = command_result.status;
  });

  auto* remove_cmd = app.add_subcommand("remove", "Remove a DDL");
  auto* id_opt = remove_cmd->add_option("--id", remove_options.id,
                                        "ID of the DDL to remove");
  auto* done_opt = remove_cmd->add_flag("--done", remove_options.remove_done,
                                        "Remove all done DDLs");
  remove_cmd->add_flag("-q,--silent", silent, "Silent mode (no output)");
  id_opt->excludes(done_opt);
  done_opt->excludes(id_opt);
  remove_cmd->callback([&]() {
    if (id_opt->count() == 0 && !remove_options.remove_done) {
      interaction_manager.printError(
          {CommandStatus::INVALID_PARAM,
           "ERROR: Either --id or --done must be specified.",
           {}});
      final_status = CommandStatus::INVALID_PARAM;
      return;
      // INVALID_PARAM / LACK_PARAM
    }
    interaction_manager.setSilent(silent);
    ddlManager manager;
    auto command_result =
        manager.removeDDL(remove_options, [&](const std::string& message) {
          return interaction_manager.askUserConfirm(message);
        });
    interaction_manager.printError(command_result);
    final_status = command_result.status;
  });

  auto* theme_cmd =
      app.add_subcommand("theme", "Set the theme for the application");
  theme_cmd->callback([&]() {
    theme = interaction_manager.askUserTheme();
    if (!file_manager.saveThemeConfig(theme)) {
      interaction_manager.printError({CommandStatus::FILE_ERROR,
                                      "ERROR: Failed to save the theme config "
                                      "file.",
                                      {}});
      final_status = CommandStatus::FILE_ERROR;
    }
  });

  // change ddl cmd
  // use: ddl change --id <id> --title <new_title> --due <new_due_date> --tag
  // <new_tag> it can change any combination of title, due date, and tag, but at
  // least one must be specified
  auto* change_cmd = app.add_subcommand("change", "Change a DDL");
  change_cmd->add_option("--id", change_options.id, "ID of the DDL to change")
      ->required();
  change_cmd->add_option("--title", change_options.new_title,
                         "New title of the DDL");
  change_cmd->add_option("--due", change_options.new_due_date,
                         "New due date of the DDL");
  change_cmd->add_option("--tag", change_options.new_tag_title,
                         "New tag of the DDL");
  change_cmd->add_flag("-q,--silent", silent, "Silent mode (no output)");
  change_cmd->callback([&]() {
    interaction_manager.setSilent(silent);
    ddlManager manager;
    auto command_result =
        manager.changeDDL(change_options, [&](const std::string& message) {
          interaction_manager.printMessage(message);
        });
    interaction_manager.printError(command_result);
    final_status = command_result.status;
  });

  auto* web_cmd = app.add_subcommand("web", "Run the web server");
  bool no_open = false;
  int port = 0;
  web_cmd->add_flag("--no-open", no_open,
                    "Do not open the browser automatically");
  web_cmd->add_option("--port", port,
                      "Port to run the web server on (0 = auto-select)");
  web_cmd->callback([&]() {
    WebServer web_server;
    if (!web_server.run(port, !no_open)) {
      interaction_manager.printError(
          {CommandStatus::FAIL, "ERROR: Failed to start the web server.", {}});
      final_status = CommandStatus::FAIL;
    }
  });

  auto* bak_cmd = app.add_subcommand("bak", "Backup the data file");
  bak_cmd->add_flag("-q,--silent", silent, "Silent mode (no output)");
  bak_cmd->callback([&]() {
    FileManager file_manager;
    InteractionManager interaction_manager;
    interaction_manager.setSilent(silent);
    auto result = file_manager.bakJsonFile();
    if (!result.success) {
      interaction_manager.printError(
          {CommandStatus::FILE_ERROR, result.error_message, result.warnings});
      final_status = CommandStatus::FILE_ERROR;
    } else {
      interaction_manager.printError({CommandStatus::SUCCEED, "", result.warnings});
      final_status = CommandStatus::SUCCEED;
    }
  });

  try {
    app.require_subcommand(1);  // Require at least one subcommand
    CLI11_PARSE(app, argc, argv);
  } catch (const std::exception& e) {
    interaction_manager.printError(
        {CommandStatus::FAIL, std::string("ERROR: ") + e.what(), {}});
    return 1;
  } catch (...) {
    interaction_manager.printError(
        {CommandStatus::FAIL, "ERROR: Unknown exception.", {}});
    return 1;
  }
  return final_status == CommandStatus::SUCCEED
             ? 0
             : static_cast<int>(final_status);
}