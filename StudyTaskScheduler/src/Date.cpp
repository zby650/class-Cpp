#include "Date.h"

#include <ctime>
#include <iomanip>
#include <sstream>

#include "StringUtil.h"

using namespace std;

Date::Date()
    : year(0), month(0), day(0), valid(false) {
}

Date::Date(int yearValue, int monthValue, int dayValue)
    : year(yearValue), month(monthValue), day(dayValue),
      valid(validate(yearValue, monthValue, dayValue)) {
}

int Date::getYear() const {
    return year;
}

int Date::getMonth() const {
    return month;
}

int Date::getDay() const {
    return day;
}

bool Date::isValid() const {
    return valid;
}

bool Date::isLeapYear(int yearValue) {
    return (yearValue % 4 == 0 && yearValue % 100 != 0) || (yearValue % 400 == 0);
}

int Date::daysInMonth(int yearValue, int monthValue) {
    static const int monthDays[12] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (monthValue < 1 || monthValue > 12) {
        return 0;
    }
    if (monthValue == 2 && isLeapYear(yearValue)) {
        return 29;
    }
    return monthDays[monthValue - 1];
}

bool Date::validate(int yearValue, int monthValue, int dayValue) {
    if (yearValue < 1 || yearValue > 9999) {
        return false;
    }
    if (monthValue < 1 || monthValue > 12) {
        return false;
    }
    int maxDay = daysInMonth(yearValue, monthValue);
    return dayValue >= 1 && dayValue <= maxDay;
}

bool Date::parse(const string& text, Date& out) {
    string content = StringUtil::trim(text);
    if (content.empty()) {
        return false;
    }

    istringstream input(content);
    int yearValue = 0;
    int monthValue = 0;
    int dayValue = 0;
    char separator1 = '\0';
    char separator2 = '\0';
    char extra = '\0';

    if (!(input >> yearValue >> separator1 >> monthValue >> separator2 >> dayValue)) {
        return false;
    }
    if (input >> extra) {
        return false;
    }
    if (separator1 != '-' && separator1 != '/') {
        return false;
    }
    if (separator1 != separator2) {
        return false;
    }
    if (!validate(yearValue, monthValue, dayValue)) {
        return false;
    }

    out = Date(yearValue, monthValue, dayValue);
    return out.isValid();
}

Date Date::today() {
    time_t now = time(0);
    tm localTime;
    bool ok = false;

#if defined(_MSC_VER)
    // MSVC 推荐使用带边界检查的 localtime_s，避免安全警告。
    ok = (localtime_s(&localTime, &now) == 0);
#else
    tm* pointer = localtime(&now);
    if (pointer != 0) {
        localTime = *pointer;
        ok = true;
    }
#endif

    if (!ok) {
        return Date(2000, 1, 1);
    }
    return Date(localTime.tm_year + 1900, localTime.tm_mon + 1, localTime.tm_mday);
}

int Date::serialDay() const {
    if (!valid) {
        return 0;
    }

    // 1 年 1 月 1 日记为第 1 天。
    int previousYear = year - 1;
    int days = previousYear * 365
             + previousYear / 4
             - previousYear / 100
             + previousYear / 400;

    static const int daysBeforeMonth[12] = {
        0, 31, 59, 90, 120, 151,
        181, 212, 243, 273, 304, 334
    };
    days += daysBeforeMonth[month - 1];
    if (month > 2 && isLeapYear(year)) {
        ++days;
    }
    days += day;
    return days;
}

int Date::daysBetween(const Date& from, const Date& to) {
    if (!from.isValid() || !to.isValid()) {
        return 0;
    }
    return to.serialDay() - from.serialDay();
}

int Date::daysFrom(const Date& earlier) const {
    return daysBetween(earlier, *this);
}

string Date::toString() const {
    if (!valid) {
        return "0000-00-00";
    }
    ostringstream output;
    output << setfill('0')
           << setw(4) << year << '-'
           << setw(2) << month << '-'
           << setw(2) << day;
    return output.str();
}

bool Date::operator<(const Date& other) const {
    return serialDay() < other.serialDay();
}

bool Date::operator>(const Date& other) const {
    return serialDay() > other.serialDay();
}

bool Date::operator<=(const Date& other) const {
    return serialDay() <= other.serialDay();
}

bool Date::operator>=(const Date& other) const {
    return serialDay() >= other.serialDay();
}

bool Date::operator==(const Date& other) const {
    return valid == other.valid && year == other.year &&
           month == other.month && day == other.day;
}

bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}
