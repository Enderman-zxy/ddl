#include "../include/FileManager.h"

#include <stddef.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "../include/util.h"
#include "../third_party/nlohmann/json.hpp"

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

// 检查json文件是否存在
bool FileManager::checkJsonFilePath() {
  std::filesystem::path jsonFilePath =
      static_cast<std::filesystem::path>(path_);
  if (std::filesystem::exists(jsonFilePath)) {
    return true;
  }
  return false;
}

bool FileManager::checkTsvFilePath() {
  std::filesystem::path tsvFilePath =
      static_cast<std::filesystem::path>(tsv_path_);
  if (std::filesystem::exists(tsvFilePath)) {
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
 * @brief 读取data.json并检查id复用问题
 * @return DDL
 */
bool FileManager::loadFromFileJSON(std::vector<DDL>& out) {
  std::ifstream json_data(path_, std::ios::in);
  if (!json_data) {
    std::cerr << "ERROR: Fail to open the file: " << path_ << "\n";
    return false;
  }
  nlohmann::json data;
  try {
    json_data >> data;
  } catch (const nlohmann::json::parse_error& e) {
    std::cerr << "ERROR: Fail to parse the JSON file: " << path_ << "\n";
    return false;
  }
  if (!data.is_array()) {
    std::cerr << "ERROR: The JSON file is not an array: " << path_ << "\n";
  }
  std::map<int, std::vector<int>> reuse_checker;
  bool reused = false;
  int object_count = 0;
  for (const auto& item : data) {
    if (!item.is_object()) {
      std::cerr << "ERROR: The JSON file contains a non-object item: " << path_
                << "\n";
      return false;
    }
    if (!item.contains("id") || !item.contains("title") ||
        !item.contains("deadline") || !item.contains("tagTitle") ||
        !item.contains("done")) {
      std::cerr
          << "ERROR: The JSON object is missing required fields in object "
          << object_count << " of " << path_ << "\n";
      return false;
    }
    int id = 0;
    try {
      id = item.at("id").get<int>();
    } catch (const nlohmann::json::type_error& e) {
      std::cerr << "ERROR: The 'id' field is not an integer in object "
                << object_count << " of " << path_ << "\n";
      return false;
    }
    std::string title = item.at("title").get<std::string>();
    std::string date = item.at("deadline").get<std::string>();
    if (!checkDate(date)) {
      std::cerr << "ERROR: The 'deadline' field is not a valid date in object "
                << object_count << " of " << path_ << "\n";
      return false;
    }
    std::string tagTitle = item.at("tagTitle").get<std::string>();
    bool done = false;
    try {
      done = item.at("done").get<bool>();
    } catch (const nlohmann::json::type_error& e) {
      std::cerr << "ERROR: The 'done' field is not a boolean in object "
                << object_count << " of " << path_ << "\n";
      return false;
    }
    if (reuse_checker.find(id) != reuse_checker.end()) {
      reuse_checker[id].push_back(object_count);
    } else {
      reuse_checker[id] = {object_count};
    }
    for (const auto& c : reuse_checker) {
      if (c.second.size() > 1) {
        std::cout << "Warning: The id " << c.first << " is reused in object ";
        for (size_t i = 0; i < c.second.size(); i++) {
          if (i != 0) std::cout << ", ";
          std::cout << c.second[i];
        }
        std::cout << "\n";
        reused = true;
      }
    }
    out.push_back(DDL(id, title, getNumberDate(date), tagTitle, done));
    object_count++;
  }
  if (reused == true) {
    std::cout << "If you want to change the id, please change the file in "
              << getJsonFilePath() << " by yourself.\n";
  }
  return true;
}

/**
 * @brief 读取data.tsv并检查id复用问题
 * @return DDL
 */
bool FileManager::loadFromFileTSV(std::vector<DDL>& out) {
  std::fstream tsv_data(tsv_path_, std::ios::in);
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
              << getJsonFilePath() << " by yourself.\n";
  }
  return true;
}

bool FileManager::loadTsvToJson(std::vector<DDL>& transfer) {
  std::cout << "data.tsv exists. It will be loaded and saved to data.json\n";
  if (!loadFromFileTSV(transfer)) {
    std::cerr << "ERROR: Fail to load the file\n";
    return false;
  }
  if (!saveAllToJSON(transfer)) {
    std::cout << "ERROR: Fail to save to data.json\n";
    return false;
  }
  return true;
}

bool FileManager::renameTsvToBak() {
  std::filesystem::path tsvFilePath(tsv_path_);
  std::filesystem::path bakFilePath = tsvFilePath;
  bakFilePath += ".bak";
  std::error_code ec;
  std::filesystem::rename(tsvFilePath, bakFilePath, ec);
  if (ec) {
    std::cerr << "ERROR: Fail to rename the file: " << ec.message() << "\n";
    return false;
  }
  return true;
}

bool FileManager::createDirectory() {
  std::filesystem::path dirPath(path_);
  if (std::filesystem::exists(dirPath.parent_path())) {
    return true;
  }
  return std::filesystem::create_directories(dirPath.parent_path());
}

bool FileManager::saveAllToJSON(const std::vector<DDL>& DDLs) {
  std::filesystem::path filePath(path_);
  filePath += ".tmp";
  {
    std::ofstream out(filePath, std::ios::out | std::ios::trunc);
    if (!out) {
      throw std::runtime_error("Failed to open file: " + filePath.string());
    }
    nlohmann::json data = nlohmann::json::array();
    for (const auto& ddl : DDLs) {
      nlohmann::json item;
      item["id"] = ddl.id_;
      item["title"] = ddl.title_;
      std::string deadline_str = "";
      if (ddl.deadline_.year_ < 10) {
        deadline_str += "000";
      } else if (ddl.deadline_.year_ < 100) {
        deadline_str += "00";
      } else if (ddl.deadline_.year_ < 1000) {
        deadline_str += "0";
      }
      deadline_str += std::to_string(ddl.deadline_.year_) + "-";
      if (ddl.deadline_.month_ < 10) {
        deadline_str += "0";
      }
      deadline_str += std::to_string(ddl.deadline_.month_) + "-";
      if (ddl.deadline_.mday_ < 10) {
        deadline_str += "0";
      }
      deadline_str += std::to_string(ddl.deadline_.mday_);
      item["deadline"] = deadline_str;
      item["tagTitle"] = ddl.tagTitle_;
      item["done"] = ddl.done_;
      data.push_back(item);
    }
    out << data.dump(4);
    out.close();
  }

  std::error_code ec;
  std::filesystem::rename(filePath, path_, ec);
  if (ec) {
    throw std::runtime_error("Failed to rename file: " + ec.message());
  }
  return true;
}