#ifndef STUDY_TASK_SCHEDULER_COMMON_H
#define STUDY_TASK_SCHEDULER_COMMON_H

// 本工程使用 UTF-8 源文件。Visual Studio 工程中还会设置 /utf-8；
// 这里再加一道保护，尽量保证窄字符串字面量按 UTF-8 写入可执行文件。
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif

// ---------- 任务数据限制 ----------
const int MAX_TASK_NAME_BYTES = 120;    // 任务名称最大字节数（UTF-8 中文字符约 3 字节）
const int MAX_SUBJECT_BYTES = 80;       // 课程名称最大字节数
const int MIN_IMPORTANCE = 1;           // 重要程度最小值
const int MAX_IMPORTANCE = 5;           // 重要程度最大值
const int MIN_DURATION_MINUTES = 1;     // 预计用时最小值（分钟）
const int MAX_DURATION_MINUTES = 600;   // 预计用时最大值（分钟）
const int MIN_AVAILABLE_MINUTES = 0;    // 当天可用时间最小值
const int MAX_AVAILABLE_MINUTES = 1440; // 当天可用时间最大值（一天 24 小时）

// ---------- 默认规则参数 ----------
const double DEFAULT_URGENCY_WEIGHT = 0.60;    // 紧迫度权重
const double DEFAULT_IMPORTANCE_WEIGHT = 0.40; // 重要程度权重

// ---------- 文件格式 ----------
const char TASK_FIELD_SEPARATOR = '|'; // 任务文件字段分隔符

#endif // STUDY_TASK_SCHEDULER_COMMON_H
