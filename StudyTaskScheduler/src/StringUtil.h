#ifndef STUDY_TASK_SCHEDULER_STRING_UTIL_H
#define STUDY_TASK_SCHEDULER_STRING_UTIL_H

#include <string>
#include "Common.h"

// 字符串工具：只放与业务无关的通用字符串处理函数，
// 供输入、文件读取和任务校验共同使用。
namespace StringUtil {

// 去掉字符串首尾的空白字符（空格、制表符、回车等）。
std::string trim(const std::string& text);

// 仅把 ASCII 字母转为小写，用于英文关键字、课程名的忽略大小写比较。
std::string toLowerAscii(const std::string& text);

// 解析整数。要求整个字符串都是合法的整数，否则返回 false。
bool parseInt(const std::string& text, int& value);

// 解析浮点数。要求整个字符串都是合法的有限浮点数，否则返回 false。
bool parseDouble(const std::string& text, double& value);

// 按分隔符拆分字符串。fields 存放拆分结果，最多存放 maxFields 个字段。
// 返回字段个数；如果字段数超过 maxFields，返回 maxFields + 1。
int split(const std::string& text, char delimiter, std::string fields[], int maxFields);

// 判断字符串是否为空，或只包含空白字符。
bool isBlank(const std::string& text);

// 忽略 ASCII 大小写的子串查找；keyword 为空时返回 true。
bool containsIgnoreCase(const std::string& text, const std::string& keyword);

// 如果字符串开头有 UTF-8 BOM，则去掉它，避免第一行解析失败。
void removeUtf8Bom(std::string& text);

// 按固定小数位格式化数字，如 formatDouble(83.2, 2) -> "83.20"。
std::string formatDouble(double value, int precision);

// 把整数转换为字符串。
std::string formatInt(int value);

} // namespace StringUtil

#endif // STUDY_TASK_SCHEDULER_STRING_UTIL_H
