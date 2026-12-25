#include "../include/WebServer.h"

#include <cstdlib>
#include <iostream>
#include <string>

#include "../include/Types.h"
#include "../include/util.h"
#include "../third_party/httplib/httplib.h"
#include "../third_party/nlohmann/json.hpp"

namespace {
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
  return json;
}
}  // namespace

bool WebServer::run(int requested_port, bool open_browser) {
  httplib::Server svr;
  svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
    std::ifstream file("web/index.html");
    if (!file) {
      res.status = 404;
      res.set_content("404 Not Found", "text/plain");
      return;
    }
    std::string html((std::istreambuf_iterator<char>(file)),
                     std::istreambuf_iterator<char>());
    res.set_content(html, "text/html; charset=UTF-8");
  });
  svr.Post("/api/hello", [](const httplib::Request& req, httplib::Response& res) {
    std::cout << "hello world" << std::endl;
    nlohmann::json response_json;
    response_json["message"] = "Hello, World!";
    response_json["status"] = "success";
    res.set_content(response_json.dump(), "application/json; charset=UTF-8");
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