#ifndef STUDY_TASK_SCHEDULER_INPUT_HELPER_H
#define STUDY_TASK_SCHEDULER_INPUT_HELPER_H

#include <string>

#include "Common.h"
#include "Date.h"

// 控制台输入辅助函数。所有输入都按“整行读取 + 自行解析”的方式处理，
// 这样输入非法内容时不会让 cin 进入失败状态而反复输出提示。
namespace InputHelper {

// 打印提示并读取一整行；遇到输入结束（EOF）返回 false。
bool readLine(const std::string& prompt, std::string& out);

// 是否已经遇到输入结束。
bool isInputClosed();

// 读取 minValue ~ maxValue 范围内的整数，输入非法时循环提示。
bool readInt(const std::string& prompt, int minValue, int maxValue, int& out);

// 读取 minValue ~ maxValue 范围内的浮点数，输入非法时循环提示。
bool readDouble(const std::string& prompt, double minValue, double maxValue, double& out);

// 读取 y/n 回答，允许直接回车使用默认值。
bool readYesNo(const std::string& prompt, bool defaultAnswer, bool& out);

// 读取日期，格式 YYYY-MM-DD 或 YYYY/MM/DD。
bool readDate(const std::string& prompt, Date& out);

// 读取任务名称/课程名：去掉首尾空白，不能为空、不能含 |、不能超长。
bool readTaskText(const std::string& prompt, int maxBytes, std::string& out);

} // namespace InputHelper

#endif // STUDY_TASK_SCHEDULER_INPUT_HELPER_H
