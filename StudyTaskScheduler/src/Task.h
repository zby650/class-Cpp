#ifndef STUDY_TASK_SCHEDULER_TASK_H
#define STUDY_TASK_SCHEDULER_TASK_H

#include <string>

#include "Common.h"
#include "Date.h"

// 一条学习任务。只保存数据并提供少量与数据本身有关的方法，
// 优先级判断、计划安排等算法放在 RuleEngine / Scheduler 中。
class Task {
public:
    Task();
    Task(int id,
         const std::string& name,
         const std::string& subject,
         const Date& deadline,
         int durationMinutes,
         int importance,
         bool completed);

    int getId() const;
    const std::string& getName() const;
    const std::string& getSubject() const;
    Date getDeadline() const;
    int getDurationMinutes() const;
    int getImportance() const;
    bool isCompleted() const;

    void setId(int id);
    void setName(const std::string& name);
    void setSubject(const std::string& subject);
    void setDeadline(const Date& deadline);
    void setDurationMinutes(int durationMinutes);
    void setImportance(int importance);
    void setCompleted(bool completed);

    // 今天距离截止日期还有多少天：正整数表示未到期，0 表示今天截止，
    // 负数表示已经逾期。
    int daysLeft(const Date& today) const;

    // 未完成且截止日期早于今天，才称为“已逾期”。
    bool isOverdue(const Date& today) const;

    // 转换为任务文件中的一行：id|name|subject|deadline|duration|importance|completed
    std::string serialize() const;

    // 解析任务文件中的一行。只负责格式解析，范围校验由 TaskManager 完成。
    static bool deserialize(const std::string& line, Task& out, std::string& error);

private:
    int id;
    std::string name;
    std::string subject;
    Date deadline;
    int durationMinutes;
    int importance;
    bool completed;
};

#endif // STUDY_TASK_SCHEDULER_TASK_H
