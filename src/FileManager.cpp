#include "../include/FileManager.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "../include/Types.h"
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

// 检查TSV文件中的一行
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

FileOperationResult FileManager::loadFromFileJSON(std::vector<DDL>& out) {
  std::ifstream json_data(path_, std::ios::in);
  FileOperationResult result;
  if (!json_data) {
    result.success = false;
    result.error_message =
        "ERROR: Fail to open the JSON file: " + path_.string() + "\n";
    return result;
  }
  nlohmann::json data;
  json_data >> data;
  std::map<int, std::vector<int>> reuse_checker;
  bool reused = false;
  int object_count = 0;
  for (const auto& item : data) {
    if (!item.is_object()) {
      // warn and skip this item
      result.warnings.push_back("Warning: The JSON item at index " +
                                std::to_string(object_count) +
                                " is not an object. It is skipped.");
    }
    if (!item.contains("id") || !item.contains("title") ||
        !item.contains("deadline") || !item.contains("tagTitle") ||
        !item.contains("done")) {
      result.warnings.push_back("Warning: The JSON object at index " +
                                std::to_string(object_count) +
                                " is missing required fields. It is skipped.");
      object_count++;
      continue;
    }
    int id = 0;
    try {
      id = item.at("id").get<int>();
    } catch (const nlohmann::json::type_error& e) {
      result.warnings.push_back(
          "Warning: The 'id' field is not an integer in object " +
          std::to_string(object_count) + ". It is skipped.");
      object_count++;
      continue;
    }
    std::string title = item.at("title").get<std::string>();
    std::string date = item.at("deadline").get<std::string>();
    if (!checkDate(date)) {
      result.warnings.push_back(
          "Warning: The 'deadline' field is not a valid date in object " +
          std::to_string(object_count) + ". It is skipped.");
      object_count++;
      continue;
    }
    std::string tagTitle = item.at("tagTitle").get<std::string>();
    bool done = false;
    try {
      done = item.at("done").get<bool>();
    } catch (const nlohmann::json::type_error& e) {
      result.warnings.push_back(
          "Warning: The 'done' field is not a boolean in object " +
          std::to_string(object_count) + ". It is skipped.");
      object_count++;
      continue;
    }
    if (reuse_checker.find(id) != reuse_checker.end()) {
      reuse_checker[id].push_back(object_count);
    } else {
      reuse_checker[id] = {object_count};
    }
    for (const auto& c : reuse_checker) {
      if (c.second.size() > 1) {
        // std::cout << "Warning: The id " << c.first << " is reused in object
        // "; for (size_t i = 0; i < c.second.size(); i++) {
        //   if (i != 0) std::cout << ", ";
        //   std::cout << c.second[i];
        // }
        // std::cout << "\n";
        // reused = true;
        std::string warning_message = "Warning: The id " +
                                      std::to_string(c.first) +
                                      " is reused in object ";
        for (size_t i = 0; i < c.second.size(); i++) {
          if (i != 0) warning_message += ", ";
          warning_message += std::to_string(c.second[i]);
        }
        result.warnings.push_back(warning_message);
        reused = true;
      }
    }
    out.push_back(DDL(id, title, getNumberDate(date), tagTitle, done));
    object_count++;
  }
  if (reused == true) {
    result.warnings.push_back(
        "If you want to change the id, please change the file in " +
        path_.string() + " by yourself.");
  }
  result.success = true;
  return result;
}

/**
 * @brief 读取data.tsv并检查id复用问题
 * @return DDL
 */
FileOperationResult FileManager::loadFromFileTSV(std::vector<DDL>& out) {
  std::fstream tsv_data(tsv_path_, std::ios::in);
  FileOperationResult result;
  if (!tsv_data) {
    result.success = false;
    result.error_message =
        "ERROR: Fail to open the TSV file: " + tsv_path_.string() + "\n";
    return result;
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
        result.warnings.push_back("Warning: The id in line " +
                                  std::to_string(line_number) +
                                  " is out of range. It is skipped.");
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
      result.warnings.push_back("Warning: The line " +
                                std::to_string(line_number) +
                                " is invalid. It is skipped.");
    }
    line_number++;
  }
  bool reused = false;
  for (const auto& c : reuse_checker) {
    if (c.second.size() > 1) {
      // std::cout << "Warning: The id " << c.first << " is reused in line ";
      // for (size_t i = 0; i < c.second.size(); i++) {
      //   if (i != 0) std::cout << ", ";
      //   std::cout << c.second[i];
      // }
      // std::cout << "\n";
      std::string warning_message =
          "Warning: The id " + std::to_string(c.first) + " is reused in line ";
      for (size_t i = 0; i < c.second.size(); i++) {
        if (i != 0) warning_message += ", ";
        warning_message += std::to_string(c.second[i]);
      }
      result.warnings.push_back(warning_message);
      reused = true;
    }
  }
  if (reused == true) {
    result.warnings.push_back(
        "If you want to change the id, please change the file in " +
        tsv_path_.string() + " by yourself.");
  }
  result.success = true;
  return result;
}

std::error_code FileManager::renameTsvToBak() {
  std::filesystem::path tsvFilePath(tsv_path_);
  std::filesystem::path bakFilePath = tsvFilePath;
  bakFilePath += ".bak";
  std::error_code ec;
  std::filesystem::rename(tsvFilePath, bakFilePath, ec);
  return ec;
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
      return false;
    }
    nlohmann::json data = nlohmann::json::array();
    for (const auto& ddl : DDLs) {
      nlohmann::json item;
      item["id"] = ddl.id_;
      item["title"] = ddl.title_;
      std::ostringstream oss;
      oss << std::setfill('0') << std::setw(4) << ddl.deadline_.year_ << "-"
          << std::setw(2) << ddl.deadline_.month_ << "-" << std::setw(2)
          << ddl.deadline_.mday_;
      item["deadline"] = oss.str();
      item["tagTitle"] = ddl.tag_;
      item["done"] = ddl.done_;
      data.push_back(item);
    }
    out << data.dump(4);
    out.close();
  }

  std::error_code ec;
  std::filesystem::rename(filePath, path_, ec);
  if (ec) {
    return false;
  }
  return true;
}

FileOperationResult FileManager::loadOrCreate(std::vector<DDL>& out) {
  FileOperationResult result = {false, "", {}};
  if (!checkJsonFilePath()) {
    result.warnings.push_back(
        "Warning: The JSON file does not exist. It will be created.");
    if (!createDirectory()) {
      result.error_message =
          "ERROR: Fail to create the directory for the JSON file.";
      result.success = false;
      return result;
    }
    if (!saveAllToJSON(out)) {
      result.error_message = "ERROR: Fail to create the JSON file.";
      result.success = false;
      return result;
    }
  }
  FileOperationResult load_result = loadFromFileJSON(out);
  if (!load_result.success) {
    result.success = false;
    result.error_message = load_result.error_message;
    result.warnings.insert(result.warnings.end(), load_result.warnings.begin(),
                           load_result.warnings.end());
    return result;
  }
  result.success = true;
  result.warnings.insert(result.warnings.end(), load_result.warnings.begin(),
                         load_result.warnings.end());
  return result;
}

bool FileManager::checkConfigFilePath() {
  std::filesystem::path configFilePath =
      static_cast<std::filesystem::path>(theme_config_path_);
  if (std::filesystem::exists(configFilePath)) {
    return true;
  }
  return false;
}

FileOperationResult FileManager::loadThemeConfig(Theme& theme) {
  FileOperationResult result = {false, "", {}};
  if (!checkConfigFilePath()) {
    theme = {"gray", "magenta", "orange", "green"};
    result.warnings.push_back(
        "Warning: The theme config file does not exist. Default theme will be "
        "used.");
    result.success = true;
    return result;
  }
  nlohmann::json config_data;
  std::ifstream config_file(theme_config_path_, std::ios::in);
  if (!config_file) {
    result.success = false;
    result.error_message = "ERROR: Fail to open the theme config file: " +
                           theme_config_path_.string() + "\n";
    return result;
  }
  config_file >> config_data;
  if (!config_data.contains("done_color") ||
      !config_data.contains("overdue_color") ||
      !config_data.contains("today_color") ||
      !config_data.contains("upcoming_color")) {
    result.warnings.push_back(
        "Warning: The theme config file is missing required fields. Default "
        "theme will be used.");
    theme = {"gray", "magenta", "orange", "green"};
    result.success = true;
    return result;
  }
  theme.done_color = config_data.at("done_color").get<std::string>();
  theme.overdue_color = config_data.at("overdue_color").get<std::string>();
  theme.today_color = config_data.at("today_color").get<std::string>();
  theme.upcoming_color = config_data.at("upcoming_color").get<std::string>();
  result.success = true;
  return result;
}

bool FileManager::saveThemeConfig(const Theme& theme) {
  std::filesystem::path filePath(theme_config_path_);
  filePath += ".tmp";
  {
    std::ofstream out(filePath, std::ios::out | std::ios::trunc);
    if (!out) {
      return false;
    }
    nlohmann::json config_data;
    config_data["done_color"] = theme.done_color;
    config_data["overdue_color"] = theme.overdue_color;
    config_data["today_color"] = theme.today_color;
    config_data["upcoming_color"] = theme.upcoming_color;
    out << config_data.dump(4);
    out.close();
  }
  std::error_code ec;
  std::filesystem::rename(filePath, theme_config_path_, ec);
  if (ec) {
    return false;
  }
  return true;
}

FileOperationResult FileManager::bakJsonFile() {
  if (!checkJsonFilePath()) {
    return {false, "ERROR: The JSON file does not exist.", {}};
  }
  std::filesystem::path jsonFilePath(path_);
  std::filesystem::path bakFilePath = jsonFilePath;
  bakFilePath += ".bak";
  std::error_code ec;
  std::filesystem::copy_file(jsonFilePath, bakFilePath,
                             std::filesystem::copy_options::overwrite_existing,
                             ec);
  if (ec) {
    return {false, "ERROR: Fail to backup the JSON file: " + ec.message(), {}};
  }
  return {true, "", {}};
}