#include "../include/FileManager.h"

#include <stddef.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <utility>

#include "../include/util.h"

namespace {
// 把数据分开
std::vector<std::string> splitTsv(const std::string& line) {
  std::vector<std::string> fields;
  size_t start = 0;
  while (true) {
    size_t pos = line.find('\t', start);
    if (pos == std::string::npos) {
      fields.emplace_back(line.substr(start));
      break;
    }
    fields.emplace_back(line.substr(start, pos - start));
    start = pos + 1;
  }
  return fields;
}
}  // namespace

// 检查文件是否存在
bool FileManager::checkFilePath() {
  std::filesystem::path filePath = static_cast<std::filesystem::path>(path_);
  if (std::filesystem::exists(filePath)) {
    return true;
  }
  return false;
}

// 检查文件中的一行
bool FileManager::checkLine(const std::vector<std::string>& strs) {
  if (strs.size() != 5) {
    return false;
  }
  std::string s_id = strs[0];
  if (s_id.size() == 0) return false;
  for (size_t i = 0; i < s_id.size(); i++) {
    if (!(s_id[i] >= '0' && s_id[i] <= '9')) {
      return false;
    }
  }
  std::string date = strs[2];
  if (!checkDate(date)) {
    return false;
  }
  std::string done = strs[4];
  if (done.size() != 1) {
    return false;
  }
  if (!(done[0] >= '0' && done[0] <= '1')) {
    return false;
  }
  return true;
}

/**
 * @brief 读取data.tsv并检查id复用问题
 * @return DDL
 */
bool FileManager::loadFromFile(std::vector<DDL>& out) {
  std::fstream tsv_data(path_, std::ios::in);
  if (!tsv_data) {
    return false;
  }
  // std::vector<DDL> DDLs;
  std::string line;
  int line_number = 1;
  std::map<int, std::vector<int>> reuse_checker;
  while (std::getline(tsv_data, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty()) continue;
    auto fields = splitTsv(line);
    if (checkLine(fields)) {
      int id = 0;
      try {
        id = std::stoi(fields[0]);
      } catch (const std::out_of_range& e) {
        std::cout << "The line " << line_number
                  << " is error. The id is out of range. It is skipped.\n";
        line_number++;
        continue;
      }
      if (reuse_checker.find(id) != reuse_checker.end()) {
        reuse_checker[id].push_back(line_number);
      } else {
        reuse_checker[id] = {line_number};
      }
      out.push_back(DDL(id, fields[1], getNumberDate(fields[2]), fields[3],
                        fields[4] == "1"));
    } else {
      std::cout << "The line " << line_number << " is error. It is skipped.\n";
    }
    line_number++;
  }
  bool reused = false;
  for (const auto& c : reuse_checker) {
    if (c.second.size() > 1) {
      std::cout << "Warning: The id " << c.first << " is reused in line ";
      for (size_t i = 0; i < c.second.size(); i++) {
        if (i != 0) std::cout << ", ";
        std::cout << c.second[i];
      }
      std::cout << "\n";
      reused = true;
    }
  }
  if (reused == true) {
    std::cout << "If you want to change the id, please change the file in "
              << getFilePath() << " by yourself.\n";
  }
  return true;
}

FileStatus FileManager::checkFileEnd(const std::string& path) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) {
    throw std::runtime_error("Failed to open file: " + path);
  }
  std::streamoff size = in.tellg();
  if (size <= 0) return FileStatus::EMPTY;

  in.seekg(size - 1);
  char last = 0;

  if (!in.get(last)) return FileStatus::NO;

  if (last != '\n') return FileStatus::NO;

  if (size >= 2) {
    in.seekg(size - 2);
    char prev = 0;
    if (in.get(prev) && prev == '\r') return FileStatus::CRLF;
  }
  return FileStatus::LF;
}

bool FileManager::append(const int id, const std::string& title,
                         const std::string& date, const std::string& tag) {
  FileStatus res = FileStatus::EMPTY;
  if (checkFilePath() == true) {
    FileStatus res = checkFileEnd(path_);
  } else {
    FileStatus res = FileStatus::EMPTY;
  }
  std::ofstream out(path_, std::ios::app);
  Os os = currentOs();
  if (!out) {
    // std::cout << "Fail to open the file: " << path_ << "\n";
    return false;
  }
  if (res == FileStatus::NO) {
    if (os == Os::Linux) {
      out << "\n";
    } else {
      out << "\r\n";
    }
  }
  out << id << "\t" << title << "\t" << date << "\t" << tag << "\t" << 0;
  if (res == FileStatus::LF) out << "\n";
  if (res == FileStatus::CRLF) out << "\r\n";
  if (res == FileStatus::EMPTY || res == FileStatus::NO) {
    if (os == Os::Linux) {
      out << "\n";
    } else {
      out << "\r\n";
    }
  }
  out.close();
  return true;
}

bool FileManager::createDirectory() {
  std::filesystem::path dirPath(path_);
  if (std::filesystem::exists(dirPath.parent_path())) {
    return true;
  }
  return std::filesystem::create_directories(dirPath.parent_path());
}

bool FileManager::saveAllToFile(const std::vector<DDL>& DDLs) {
  std::filesystem::path filePath(path_);
  filePath += ".tmp";
  {
    Os os = currentOs();
    std::ofstream out(filePath, std::ios::out | std::ios::trunc);
    if (!out) {
      throw std::runtime_error("Failed to open file: " + filePath.string());
    }
    for (const auto& ddl : DDLs) {
      out << ddl.id_ << "\t" << ddl.title_ << "\t" << ddl.deadline_ << "\t"
          << ddl.tagTitle_ << "\t" << ddl.done_;
      if (os == Os::Linux) {
        out << "\n";
      } else {
        out << "\r\n";
      }
    }
    out.flush();
    if (!out) {
      throw std::runtime_error("Failed to write to file: " + filePath.string());
    }
    out.close();
  }

  std::error_code ec;
  std::filesystem::rename(filePath, path_, ec);
  if (ec) {
    throw std::runtime_error("Failed to rename file: " + ec.message());
  }
  return true;
}