#pragma once

#include <iomanip>
#include <ostream>
#include <string>
#include <vector>

#include "Types.h"

/**
 * @brief 基本工具函数和数据结构的定义
 */

constexpr Os currentOs() noexcept {
#if defined(_WIN32)
  return Os::Windows;
#else
  return Os::Linux;
#endif
}

inline std::ostream& operator<<(std::ostream& os, const Date& T) {
  os << std::setfill('0') << std::setw(4) << T.year_ << "-" << std::setw(2)
     << T.month_ << "-" << std::setw(2) << T.mday_;
  return os;
}

struct DDL {
  DDL() = delete;
  DDL(int id, std::string title, Date deadline, std::string tag, bool done)
      : id_(id),
        title_(title),
        deadline_(deadline),
        tag_(tag),
        done_(done) {}
  int id_;
  std::string title_;
  Date deadline_;
  std::string tag_;
  bool done_ = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DDL& T) {
  os << T.id_ << "\t" << T.title_ << "\t" << T.deadline_ << "\t" << T.tag_
     << "\t";
  if (T.done_ == 0) {
    os << "Undone";
  } else {
    os << "Done";
  }
  return os;
}

Date getNumberDate(const std::string& date);

bool checkDate(const std::string& date);

bool hasInvalidCharacters(const std::string& str);
Date fetchCurrentDate();

bool checkAddCommandValidity(const std::vector<std::string>& strs);
bool checkListCommandValidity(const std::vector<std::string>& strs);
bool checkDoneCommandValidity(const std::vector<std::string>& strs);
bool checkRemoveCommandValidity(const std::vector<std::string>& strs);
bool checkNumber(const std::string& str);
DDLState getDDLState(const DDL& ddl);
std::string ddlStateToString(DDLState state);