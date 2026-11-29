#pragma once
#include <string>
#include <ostream>
#include <filesystem>

enum class Os { Windows, Linux };

constexpr Os currentOs() noexcept {
#if defined(_WIN32)
  return Os::Windows;
#elif defined(__linux__)
  return Os::Linux;
#else
  return Os::Unknown;
#endif
}

struct Date {
  Date() = delete;
  Date(int year, int month, int day) : year_(year), month_(month), mday_(day) {}
  int year_;
  int month_;
  int mday_;

  auto tied() const { return std::tie(year_, month_, mday_); }

  bool operator==(const Date& o) const { return tied() == o.tied(); }
  bool operator!=(const Date& o) const { return tied() != o.tied(); }
  bool operator<(const Date& o) const { return tied() < o.tied(); }
  bool operator>(const Date& o) const { return tied() > o.tied(); }
  bool operator<=(const Date& o) const { return tied() <= o.tied(); }
  bool operator>=(const Date& o) const { return tied() >= o.tied(); }
};

inline std::ostream& operator<<(std::ostream& os, const Date& T) {
  if (T.year_ < 10)
    os << "000" << T.year_ << "-";
  else if (T.year_ < 100)
    os << "00" << T.year_ << "-";
  else if (T.year_ < 1000)
    os << "0" << T.year_ << "-";
  else
    os << T.year_ << "-";

  if (T.month_ < 10)
    os << "0" << T.month_ << "-";
  else
    os << T.month_ << "-";

  if (T.mday_ < 10)
    os << "0" << T.mday_;
  else
    os << T.mday_;
  return os;
}

struct DDL {
  DDL() = delete;
  DDL(int id, std::string title, Date deadline, bool tag, std::string tagTitle)
      : title_(title),
        deadline_(deadline),
        tag_(tag),
        tagTitle_(tagTitle),
        done_(0) {}
  DDL(int id, std::string title, Date deadline)
      : id_(id),
        title_(title),
        deadline_(deadline),
        tag_(0),
        tagTitle_("Undetermined"),
        done_(0) {}
  int id_;
  std::string title_;
  Date deadline_;
  bool tag_;
  std::string tagTitle_;
  bool done_ = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DDL& T) {
  os << T.id_ << "\t" << T.title_ << "\t" << T.deadline_ << "\t" << T.tagTitle_
     << "\t";
  if (T.done_ == 0) {
    os << "Undone";
  } else {
    os << "Done";
  }
  return os;
}

/**
 * @brief 把日期由字符串转换为年月日
 * @param 日期字符串
 * @return Date结构体，包含年、月、日三个值
 */
Date getNumberDate(const std::string& date);

/**
 * @brief 检查日期是否合法
 * @param 日期字符串
 * @return 是则返回true，否则返回false
 */
bool checkDate(const std::string& date);

// 得到目标文件路径
std::filesystem::path getFilePath();