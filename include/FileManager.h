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
  bool loadFromFile(std::vector<DDL>& out);
  bool append(const int id, const std::string& title, const std::string& date,
              const std::string& tag);
  bool createDirectory();
  bool saveAllToFile(const std::vector<DDL>& DDLs);

 private:
  std::filesystem::path path_;
  bool checkLine(const std::vector<std::string>& strs);
  FileStatus checkFileEnd();
  // 得到目标文件路径
  std::filesystem::path getFilePath() {
    Os os = currentOs();
    if (os == Os::Linux) {
      const char* home = std::getenv("HOME");
      if (!home) {
        throw std::runtime_error("HOME environment variable is not set.");
      }
      return std::filesystem::path(home) / ".ddl" / "data.tsv";
    } else {
      const char* home = std::getenv("USERPROFILE");
      if (!home) {
        throw std::runtime_error(
            "USERPROFILE environment variable is not set.");
      }
      return std::filesystem::path(home) / ".ddl" / "data.tsv";
    }
  }
};