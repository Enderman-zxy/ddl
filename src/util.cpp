#include "../include/util.h"

#include <cctype>
#include <ctime>
#include <stdexcept>

#include "../include/Types.h"

namespace {
std::tm local_tm(std::time_t t = std::time(nullptr)) {
  std::tm tm{};
#if defined(_WIN32)
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif
  return tm;
}
}  // namespace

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

bool checkNumber(const std::string& str) {
  if (str.empty()) return false;
  for (char c : str) {
    if (!std::isdigit(static_cast<unsigned char>(c))) {
      return false;
    }
  }
  return true;
}

bool hasInvalidCharacters(const std::string& str) {
  for (char c : str) {
    if (c == '\t' || c == '\n' || c == '\r') {
      return true;
    }
  }
  return false;
}

Date fetchCurrentDate() {
  std::tm tm = local_tm();
  int year = tm.tm_year + 1900;
  int month = tm.tm_mon + 1;
  int day = tm.tm_mday;
  return Date(year, month, day);
}

bool checkAddCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() != 3 && strs.size() != 5) {
    return false;
  }
  std::string title = strs[0];
  std::string option1 = strs[1];
  std::string date = strs[2];
  if (hasInvalidCharacters(title)) {
    return false;
  }
  if (option1 != "--due") {
    return false;
  }
  if (!checkDate(date)) {
    return false;
  }
  if (strs.size() == 5) {
    std::string option2 = strs[3];
    std::string tag_title = strs[4];
    if (option2 != "--tag") {
      return false;
    }
    if (tag_title.size() == 0) {
      return false;
    }
    if (hasInvalidCharacters(tag_title)) {
      return false;
    }
  }
  return true;
}

bool checkListCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() != 0 && strs.size() != 2 && strs.size() != 4) {
    return false;
  }
  if (strs.size() == 0) {
    return true;
  }
  if (strs.size() == 2) {
    std::string fliter = strs[0];  // fliter
    std::string value = strs[1];
    if (fliter == "--tag") {
      if (value.size() == 0) {
        return false;
      }
      if (hasInvalidCharacters(value)) {
        return false;
      }
      return true;
    } else if (fliter == "--due") {
      if (!checkDate(value)) {
        return false;
      }
      return true;
    } else if (fliter == "--sort") {
      if (value != "id" && value != "deadline" && value != "status") {
        return false;
      }
      return true;
    } else {
      return false;
    }
  }
  if (strs.size() == 4) {
    std::string fliter = strs[0];  // fliter
    std::string value = strs[1];
    std::string sort_option = strs[2];
    std::string sort_value = strs[3];
    if (fliter == "--tag") {
      if (value.size() == 0 || hasInvalidCharacters(value)) {
        return false;
      }
    }
    if (fliter == "--due") {
      if (!checkDate(value)) {
        return false;
      }
    }
    if (sort_option != "--sort") {
      return false;
    }
    if (sort_value != "id" && sort_value != "deadline" &&
        sort_value != "status") {
      return false;
    }
    return true;
  }
  return false;
}

bool checkDoneCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() != 2) {
    return false;
  }
  std::string option = strs[0];
  std::string id_str = strs[1];
  if (option != "--id") {
    return false;
  }
  if (!checkNumber(id_str)) {
    return false;
  }
  try {
    int id = std::stoi(id_str);
    if (id <= 0) {
      return false;
    }
  } catch (const std::invalid_argument& e) {
    return false;
  } catch (const std::out_of_range& e) {
    return false;
  }
  return true;
}

bool checkRemoveCommandValidity(const std::vector<std::string>& strs) {
  if (strs.size() == 0) {
    return false;
  }
  if (strs.size() == 1) {
    std::string option = strs[0];
    if (option == "--done") {
      return true;
    } else {
      return false;
    }
  }
  if (strs.size() == 2) {
    std::string option = strs[0];
    std::string id_str = strs[1];
    if (option != "--id") {
      return false;
    }
    if (!checkNumber(id_str)) {
      return false;
    }
    try {
      int id = std::stoi(id_str);
      if (id <= 0) {
        return false;
      }
    } catch (const std::invalid_argument& e) {
      return false;
    } catch (const std::out_of_range& e) {
      return false;
    }
    return true;
  }
  return false;
}

DDLState getDDLState(const DDL& ddl) {
  Date now = fetchCurrentDate();
  if (ddl.done_) {
    return DDLState::Done;
  } else if (ddl.deadline_ < now) {
    return DDLState::Overdue;
  } else if (ddl.deadline_ == now) {
    return DDLState::Today;
  } else {
    return DDLState::Upcoming;
  }
}

std::string ddlStateToString(DDLState state) {
  switch (state) {
    case DDLState::Overdue:
      return "Overdue";
    case DDLState::Today:
      return "Today";
    case DDLState::Upcoming:
      return "Upcoming";
    case DDLState::Done:
      return "Done";
    default:
      return "Unknown";
  }
}