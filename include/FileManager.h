#pragma once

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "Types.h"
#include "util.h"

/**
 * @brief 处理文件的类，负责文件的读取、写入和路径管理
 */

class FileManager {
 public:
  // FileManager() = delete;
  FileManager() {
    path_ = getJsonFilePath();
    tsv_path_ = getTsvFilePath();
    theme_config_path_ = getThemeConfigFilePath();
  };

  FileOperationResult loadOrCreate(std::vector<DDL>& out);
  bool checkJsonFilePath();
  bool checkTsvFilePath();
  bool checkConfigFilePath();
  FileOperationResult loadFromFileTSV(std::vector<DDL>& out);
  bool createDirectory();
  bool saveAllToJSON(const std::vector<DDL>& DDLs);
  FileOperationResult loadFromFileJSON(std::vector<DDL>& out);
  bool loadTsvToJson(std::vector<DDL>& transfer);
  std::error_code renameTsvToBak();
  FileOperationResult loadThemeConfig(Theme& theme);
  bool saveThemeConfig(const Theme& theme);
  FileOperationResult bakJsonFile();

 private:
  std::filesystem::path path_;
  std::filesystem::path tsv_path_;
  std::filesystem::path theme_config_path_;
  bool checkLine(const std::vector<std::string>& strs);
  // 得到目标文件路径
  std::filesystem::path getJsonFilePath() {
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

  std::filesystem::path getTsvFilePath() {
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

  std::filesystem::path getThemeConfigFilePath() {
    Os os = currentOs();
    if (os == Os::Linux) {
      const char* home = std::getenv("HOME");
      if (!home) {
        throw std::runtime_error("HOME environment variable is not set.");
      }
      return std::filesystem::path(home) / ".ddl" / "theme_config.json";
    } else {
      const char* home = std::getenv("USERPROFILE");
      if (!home) {
        throw std::runtime_error(
            "USERPROFILE environment variable is not set.");
      }
      return std::filesystem::path(home) / ".ddl" / "theme_config.json";
    }
  }
};