#ifndef STUDY_TASK_SCHEDULER_SCHEDULER_H
#define STUDY_TASK_SCHEDULER_SCHEDULER_H

#include <string>
#include <vector>

#include "Common.h"
#include "Date.h"
#include "RuleEngine.h"
#include "Task.h"
#include "TaskManager.h"

// 已安排进今天清单的任务。
struct ScheduledTask {
    int taskId;
    int minutes;
};

// 未能安排进今天清单的任务及原因。
struct UnscheduledTask {
    int taskId;
    std::string reason;
};

// 今日安排结果。已安排、未安排任务分别用 vector 保存。
struct ScheduleResult {
    Date date;
    int availableMinutes;
    int usedMinutes;
    int remainingMinutes;
    int candidateCount;
    std::vector<ScheduledTask> scheduled;
    std::vector<UnscheduledTask> unscheduled;
    std::string summary;

    ScheduleResult();
};

// 计划安排类：负责手写优先级排序和今日时间安排。
// “先排序，再按顺序尝试放入当天可用时间”就是本题的核心算法。
class Scheduler {
public:
    Scheduler();

    // 按优先级排序任务下标（手写插入排序）。
    // 排序规则：优先级降序；同分时剩余天数少、重要程度高、
    // 预计用时少、任务编号小者在前。
    static void sortIndicesByPriority(const TaskManager& manager,
                                      const RuleEngine& engine,
                                      std::vector<int>& indices);

    // 生成今日安排。availableMinutes 是今天可用时间（分钟）。
    // 不会安排已完成任务；任务放不下时记录原因并继续尝试后面的较小任务。
    bool generateTodaySchedule(const TaskManager& manager,
                               const RuleEngine& engine,
                               int availableMinutes,
                               ScheduleResult& result,
                               std::string& error) const;
};

#endif // STUDY_TASK_SCHEDULER_SCHEDULER_H
