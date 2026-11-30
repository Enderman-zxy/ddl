#include "../include/util.h"

#include <cstdlib>
#include <stdexcept>

/**
 * @brief 把日期由字符串转换为年月日
 * @param 日期字符串
 * @return Date结构体，包含年、月、日三个值
 */
Date getNumberDate(const std::string& date) {
  if (date.size() != 10) {
    throw std::invalid_argument("Invalid date format");
  }
  int yyyy = 0;
  int mm = 0;
  int dd = 0;
  for (size_t i = 0; i < 4; i++) {
    yyyy *= 10;
    yyyy += (date[i] - '0');
  }
  for (size_t i = 5; i < 7; i++) {
    mm *= 10;
    mm += (date[i] - '0');
  }
  for (size_t i = 8; i < 10; i++) {
    dd *= 10;
    dd += (date[i] - '0');
  }
  return Date(yyyy, mm, dd);
}

/**
 * @brief 检查日期是否合法
 * @param 日期字符串
 * @return 是则返回true，否则返回false
 */
bool checkDate(const std::string& date) {
  if (date.size() != 10) return false;
  if (date[4] != '-' || date[7] != '-') return false;
  for (size_t i = 0; i < date.size(); i++) {
    if (i != 4 && i != 7) {
      if (!(date[i] >= '0' && date[i] <= '9')) return false;
    }
  }
  Date numberDate = getNumberDate(date);
  int yyyy = numberDate.year_;
  int mm = numberDate.month_;
  int dd = numberDate.mday_;
  if (yyyy < 1) return false;
  if (mm < 1 || mm > 12 || dd < 1) return false;
  const bool leap_year = (yyyy % 4 == 0 && yyyy % 100 != 0) || yyyy % 400 == 0;
  const int days_in_month[] = {
      31, leap_year ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return dd <= days_in_month[mm - 1];
}

// 得到目标文件路径
std::filesystem::path getFilePath() {
  Os os = currentOs();
  if (os == Os::Linux) {
    const char* home = std::getenv("HOME");
    return std::filesystem::path(home) / ".ddl" / "data.tsv";
  } else {
    const char* home = std::getenv("USERPROFILE");
    return std::filesystem::path(home) / ".ddl" / "data.tsv";
  }
}