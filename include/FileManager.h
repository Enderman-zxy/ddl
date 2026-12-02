#pragma once

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "util.h"

enum class FileStatus { EMPTY, NO, LF, CRLF };

class FileManager {
 public:
  // FileManager() = delete;
  FileManager() { path_ = getFilePath(); };
  FileManager(std::string path) : path_(path) {}

  bool checkFilePath();
  bool loadFromFileTSV(std::vector<DDL>& out);
  bool createDirectory();
  bool saveAllToJSON(const std::vector<DDL>& DDLs);
  bool loadFromFileJSON(std::vector<DDL>& out);

 private:
  std::filesystem::path path_;
  bool checkLine(const std::vector<std::string>& strs);
  // 得到目标文件路径
  std::filesystem::path getFilePath() {
    Os os = currentOs();
    if (os == Os::Linux) {
      const char* home = std::getenv("HOME");
      if (!home) {
        throw std::runtime_error("HOME environment variable is not set.");
      }
      return std::filesystem::path(home) / ".ddl" / "data.json";
    } else {
      const char* home = std::getenv("USERPROFILE");
      if (!home) {
        throw std::runtime_error(
            "USERPROFILE environment variable is not set.");
      }
      return std::filesystem::path(home) / ".ddl" / "data.json";
    }
  }
};