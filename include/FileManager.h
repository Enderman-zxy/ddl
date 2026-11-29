#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "util.h"

enum class FileStatus { EMPTY, NO, LF, CRLF };

class FileManager {
 public:
  FileManager() = delete;
  FileManager(std::string path) : path_(path) {}

  bool checkFilePath();
  std::vector<DDL> loadFromFile();
  bool append(const int id, const std::string& path, const std::string& title,
              const std::string& date, const std::string& tag);

 private:
  std::string path_;
  bool checkLine(const std::vector<std::string>& strs);
  FileStatus checkFileEnd(const std::string& path);
};