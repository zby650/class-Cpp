#ifndef STUDY_TASK_SCHEDULER_DATE_H
#define STUDY_TASK_SCHEDULER_DATE_H

#include <string>

// 日期类：只负责日期本身的校验、解析、比较和天数计算。
// 任务截止日期、逾期判断、安排文件名都通过它统一处理。
class Date {
public:
    Date(); // 默认构造一个无效日期，需要用带参数的构造函数或 parse() 赋值
    Date(int year, int month, int day);

    int getYear() const;
    int getMonth() const;
    int getDay() const;
    bool isValid() const;

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    static bool validate(int year, int month, int day);

    // 支持 YYYY-MM-DD 和 YYYY/MM/DD 两种写法。
    static bool parse(const std::string& text, Date& out);

    // 取得本机当前日期。
    static Date today();

    // 返回 to - from 的天数。两个日期都必须有效。
    static int daysBetween(const Date& from, const Date& to);

    // 返回当前日期 - earlier 的天数。
    int daysFrom(const Date& earlier) const;

    // 把日期转换成从公元 1 年 1 月 1 日开始计算的天数，便于比较和求差。
    int serialDay() const;

    // 固定输出 YYYY-MM-DD。
    std::string toString() const;

    bool operator<(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>=(const Date& other) const;
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;

private:
    int year;
    int month;
    int day;
    bool valid;
};

#endif // STUDY_TASK_SCHEDULER_DATE_H
