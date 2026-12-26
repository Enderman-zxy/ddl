#include "../include/WebServer.h"

#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../include/Types.h"
#include "../include/ddlManager.h"
#include "../include/util.h"
#include "../third_party/httplib/httplib.h"
#include "../third_party/nlohmann/json.hpp"

extern "C" {
#include <html_res.h>
}

namespace {
std::mutex data_mutex;

bool isWSL() {
  static bool result = std::getenv("WSL_DISTRO_NAME") != nullptr ||
                       std::getenv("WSL_INTEROP") != nullptr;
  return result;
}

void openBrowser(const std::string& url) {
#ifdef _WIN32
  std::string cmd = "cmd /c start \"\" \"" + url + "\" >NUL 2>&1";
  std::system(cmd.c_str());
#elif __APPLE__
  std::string cmd = "open \"" + url + "\" >/dev/null 2>&1";
  std::system(cmd.c_str());
#else
  if (isWSL()) {
    std::string cmd = "powershell.exe -NoProfile -Command \"Start-Process '" +
                      url + "'\" >/dev/null 2>&1";
    std::system(cmd.c_str());
  } else {
    std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1";
    std::system(cmd.c_str());
  }
#endif
}

std::string statusToString(CommandResult status) {
  switch (status.status) {
    case CommandStatus::SUCCEED:
      return "SUCCEED";
    case CommandStatus::INVALID_PARAM:
      return "INVALID_PARAM";
    case CommandStatus::CANCELED:
      return "CANCELED";
    case CommandStatus::NOT_FOUND:
      return "NOT_FOUND";
    case CommandStatus::ALREADY_DONE:
      return "ALREADY_DONE";
    case CommandStatus::ID_REUSED:
      return "ID_REUSED";
    case CommandStatus::FILE_ERROR:
      return "FILE_ERROR";
    case CommandStatus::FAIL:
      return "FAIL";
    default:
      return "UNKNOWN_STATUS";
  }
}

nlohmann::json ddlToJson(const DDL& ddl) {
  nlohmann::json json;
  json["id"] = ddl.id_;
  json["title"] = ddl.title_;
  json["deadline"] = std::to_string(ddl.deadline_.year_) + "-" +
                     std::to_string(ddl.deadline_.month_) + "-" +
                     std::to_string(ddl.deadline_.mday_);
  json["tag"] = ddl.tag_;
  json["done"] = ddl.done_;
  json["state"] = ddlStateToString(getDDLState(ddl));
  return json;
}
}  // namespace

bool WebServer::run(int requested_port, bool open_browser) {
  httplib::Server svr;

  std::string html_content(reinterpret_cast<const char*>(index_html),
                           index_html_len);
  svr.Get("/", [html_content](const httplib::Request&, httplib::Response& res) {
    res.set_content(html_content, "text/html; charset=UTF-8");
  });
  svr.Get("/api/ddls", [](const httplib::Request&, httplib::Response& res) {
    try {
      std::lock_guard<std::mutex> lock(
          data_mutex);  // Ensure thread safety when accessing shared data

      ddlManager manager;
      CommandResult command_result{CommandStatus::FAIL, "", {}};
      std::vector<std::string> runtime_warnings;
      auto result = manager.listDDL(ListOptions{}, command_result,
                                    [&](const std::string& warning) {
                                      runtime_warnings.push_back(warning);
                                    });
      nlohmann::json payload = nlohmann::json::object();
      payload["status"] = statusToString(command_result);
      payload["message"] = command_result.error_message;

      nlohmann::json warnings = nlohmann::json::array();
      for (const auto& warning : runtime_warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : command_result.warnings) {
        warnings.push_back(warning);
      }

      payload["warnings"] = std::move(warnings);
      payload["data"] = nlohmann::json::array();
      if (result.has_value()) {
        for (const auto& ddl : result.value()) {
          payload["data"].push_back(ddlToJson(ddl));
        }
      }
      res.set_header("Cache-Control", "no-store");
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    } catch (const std::exception& e) {
      nlohmann::json payload = {
          {"status", "FAIL"},
          {"message", std::string("ERROR: Exception occurred: ") + e.what()},
          {"warnings", nlohmann::json::array()},
          {"data", nlohmann::json::array()}};
      res.status = 500;
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    }
  });
  svr.Post("/api/ddls", [](const httplib::Request& req,
                           httplib::Response& res) {
    try {
      std::lock_guard<std::mutex> lock(
          data_mutex);  // Ensure thread safety when accessing shared data
      nlohmann::json request_json = nlohmann::json::parse(req.body);
      AddOptions options;
      options.title = request_json.value("title", "");
      options.due_date = request_json.value("due", "");
      options.tag_title = request_json.value("tag", "Undetermined");
      ddlManager manager;
      std::vector<std::string> runtime_warnings;
      CommandResult command_result = manager.addDDL(
          options,
          [&](const std::string& warning) {
            runtime_warnings.push_back(warning);
          },
          [&](const std::string&) {
            // in the web, feedback is not needed, so we can ignore it
          });
      CommandResult list_command_result;
      auto result = manager.listDDL(ListOptions{}, list_command_result,
                                    [&](const std::string&) {
                                      // Since reuse is checked during addDDL,
                                      // we can ignore warnings here
                                    });

      nlohmann::json payload = nlohmann::json::object();
      payload["status"] = statusToString(command_result);
      payload["message"] = command_result.error_message;
      nlohmann::json warnings = nlohmann::json::array();
      for (const auto& warning : runtime_warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : command_result.warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : list_command_result.warnings) {
        warnings.push_back(warning);
      }
      payload["warnings"] = std::move(warnings);
      payload["data"] = nlohmann::json::array();
      if (result.has_value()) {
        for (const auto& ddl : result.value()) {
          payload["data"].push_back(ddlToJson(ddl));
        }
      }
      res.set_header("Cache-Control", "no-store");
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    } catch (const std::exception& e) {
      nlohmann::json payload = {
          {"status", "FAIL"},
          {"message", std::string("ERROR: Exception occurred: ") + e.what()},
          {"warnings", nlohmann::json::array()},
          {"data", nlohmann::json::array()}};
      res.status = 500;
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    }
  });

  svr.Post("/api/ddls/:id/done", [](const httplib::Request& req,
                                    httplib::Response& res) {
    try {
      std::lock_guard<std::mutex> lock(
          data_mutex);  // Ensure thread safety when accessing shared data
      std::string id_str = req.path.substr(std::string("/api/ddls/").size());
      id_str = id_str.substr(0, id_str.find("/done"));
      int id = std::stoi(id_str);
      nlohmann::json request_json = nlohmann::json::parse(req.body);
      bool done = request_json.value("done", false);
      CommandResult command_result;
      if (done) {
        DoneOptions options;
        options.id = id;
        ddlManager manager;
        command_result = manager.doneDDL(options);
      } else {
        UndoneOptions options;
        options.id = id;
        ddlManager manager;
        command_result = manager.undoneDDL(options);
      }
      CommandResult list_command_result;
      auto result = ddlManager().listDDL(ListOptions{}, list_command_result,
                                         [&](const std::string&) {
                                           // Since reuse is checked during
                                           // addDDL, we can ignore warnings
                                           // here
                                         });
      nlohmann::json payload = nlohmann::json::object();
      payload["status"] = statusToString(command_result);
      payload["message"] = command_result.error_message;
      nlohmann::json warnings = nlohmann::json::array();
      for (const auto& warning : command_result.warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : list_command_result.warnings) {
        warnings.push_back(warning);
      }
      payload["warnings"] = std::move(warnings);
      payload["data"] = nlohmann::json::array();
      if (result.has_value()) {
        for (const auto& ddl : result.value()) {
          payload["data"].push_back(ddlToJson(ddl));
        }
      }
      res.set_header("Cache-Control", "no-store");
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    } catch (const std::exception& e) {
      nlohmann::json payload = {
          {"status", "FAIL"},
          {"message", std::string("ERROR: Exception occurred: ") + e.what()},
          {"warnings", nlohmann::json::array()},
          {"data", nlohmann::json::array()}};
      res.status = 500;
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    }
  });

  svr.Post("/api/ddls/:id/change", [](const httplib::Request& req,
                                      httplib::Response& res) {
    try {
      std::lock_guard<std::mutex> lock(
          data_mutex);  // Ensure thread safety when accessing shared data
      std::string id_str = req.path.substr(std::string("/api/ddls/").size());
      id_str = id_str.substr(0, id_str.find("/change"));
      int id = std::stoi(id_str);
      nlohmann::json request_json = nlohmann::json::parse(req.body);
      ChangeOptions options;
      options.id = id;
      options.new_title = request_json.value("title", "");
      options.new_due_date = request_json.value("due", "");
      options.new_tag_title = request_json.value("tag", "");
      ddlManager manager;
      CommandResult command_result =
          manager.changeDDL(options, [&](const std::string&) {
            // in the web, feedback is not needed, so we can ignore it
          });
      CommandResult list_command_result;
      auto result = manager.listDDL(ListOptions{}, list_command_result,
                                    [&](const std::string&) {
                                      // Since reuse is checked during addDDL,
                                      // we can ignore warnings here
                                    });
      nlohmann::json payload = nlohmann::json::object();
      payload["status"] = statusToString(command_result);
      payload["message"] = command_result.error_message;
      nlohmann::json warnings = nlohmann::json::array();
      for (const auto& warning : command_result.warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : list_command_result.warnings) {
        warnings.push_back(warning);
      }
      payload["warnings"] = std::move(warnings);
      payload["data"] = nlohmann::json::array();
      if (result.has_value()) {
        for (const auto& ddl : result.value()) {
          payload["data"].push_back(ddlToJson(ddl));
        }
      }
      res.set_header("Cache-Control", "no-store");
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    } catch (const std::exception& e) {
      nlohmann::json payload = {
          {"status", "FAIL"},
          {"message", std::string("ERROR: Exception occurred: ") + e.what()},
          {"warnings", nlohmann::json::array()},
          {"data", nlohmann::json::array()}};
      res.status = 500;
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    }
  });

  svr.Post("/api/ddls/clear-done", [](const httplib::Request&,
                                      httplib::Response& res) {
    try {
      std::lock_guard<std::mutex> lock(
          data_mutex);  // Ensure thread safety when accessing shared data
      ddlManager manager;
      RemoveOptions options;
      options.remove_done = true;
      CommandResult command_result =
          manager.removeDDL(options, [](const std::string&) {
            return true;
            // the confirm is done by front-end, so we can ignore it here
          });
      CommandResult list_command_result;
      auto result = manager.listDDL(ListOptions{}, list_command_result,
                                    [&](const std::string&) {
                                      // Since reuse is checked during addDDL,
                                      // we can ignore warnings here
                                    });
      nlohmann::json payload = nlohmann::json::object();
      payload["status"] = statusToString(command_result);
      payload["message"] = command_result.error_message;
      nlohmann::json warnings = nlohmann::json::array();
      for (const auto& warning : command_result.warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : list_command_result.warnings) {
        warnings.push_back(warning);
      }
      payload["warnings"] = std::move(warnings);
      payload["data"] = nlohmann::json::array();
      if (result.has_value()) {
        for (const auto& ddl : result.value()) {
          payload["data"].push_back(ddlToJson(ddl));
        }
      }
      res.set_header("Cache-Control", "no-store");
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    } catch (const std::exception& e) {
      nlohmann::json payload = {
          {"status", "FAIL"},
          {"message", std::string("ERROR: Exception occurred: ") + e.what()},
          {"warnings", nlohmann::json::array()},
          {"data", nlohmann::json::array()}};
      res.status = 500;
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    }
  });

  svr.Delete("/api/ddls/:id", [](const httplib::Request& req,
                                 httplib::Response& res) {
    try {
      std::lock_guard<std::mutex> lock(
          data_mutex);  // Ensure thread safety when accessing shared data
      std::string id_str = req.path.substr(std::string("/api/ddls/").size());
      int id = std::stoi(id_str);
      bool confirmed = req.get_param_value("confirmed") == "true";
      RemoveOptions options;
      options.id = id;
      ddlManager manager;
      options.remove_done = false;
      options.id = id;
      CommandResult command_result;
      // bool need_confirmation = false;
      if (confirmed) {
        command_result = manager.removeDDL(options, [](const std::string&) {
          return true;  // Confirmed, so we can ignore the confirmation here
        });
      } else {
        command_result = manager.removeDDL(options, [](const std::string&) {
          return false;  // Not confirmed, so we can ignore the confirmation
                         // here
        });
      }
      CommandResult list_command_result;
      auto result = manager.listDDL(ListOptions{}, list_command_result,
                                    [&](const std::string&) {
                                      // Since reuse is checked during addDDL,
                                      // we can ignore warnings here
                                    });
      nlohmann::json payload = nlohmann::json::object();
      if (confirmed) {
        payload["status"] = statusToString(command_result);
        payload["message"] = command_result.error_message;
      } else {
        if (command_result.status == CommandStatus::CANCELED) {
          payload["status"] = "NEED_CONFIRM";
          payload["message"] = "";
        } else {
          payload["status"] = statusToString(command_result);
          payload["message"] = command_result.error_message;
        }
      }
      nlohmann::json warnings = nlohmann::json::array();
      for (const auto& warning : command_result.warnings) {
        warnings.push_back(warning);
      }
      for (const auto& warning : list_command_result.warnings) {
        warnings.push_back(warning);
      }
      payload["warnings"] = std::move(warnings);
      payload["data"] = nlohmann::json::array();
      if (result.has_value()) {
        for (const auto& ddl : result.value()) {
          payload["data"].push_back(ddlToJson(ddl));
        }
      }
      res.set_header("Cache-Control", "no-store");
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    } catch (const std::exception& e) {
      nlohmann::json payload = {
          {"status", "FAIL"},
          {"message", std::string("ERROR: Exception occurred: ") + e.what()},
          {"warnings", nlohmann::json::array()},
          {"data", nlohmann::json::array()}};
      res.status = 500;
      res.set_content(payload.dump(), "application/json; charset=UTF-8");
    }
  });

  int actual_port = -1;
  if (requested_port == 0) {
    actual_port = svr.bind_to_any_port("127.0.0.1");
  } else if (svr.bind_to_port("127.0.0.1", requested_port)) {
    actual_port = requested_port;
  }
  if (actual_port < 0) {
    std::cerr << "Failed to bind to port " << requested_port << std::endl;
    return false;
  }

  const std::string url = "http://127.0.0.1:" + std::to_string(actual_port);
  std::cout << "Server is running at " << url << std::endl;
  std::cout << "Press Ctrl+C to stop the server." << std::endl;

  if (open_browser) {
    openBrowser(url);
  }

  svr.listen_after_bind();
  return true;
}
