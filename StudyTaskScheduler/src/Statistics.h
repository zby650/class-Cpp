#ifndef STUDY_TASK_SCHEDULER_STATISTICS_H
#define STUDY_TASK_SCHEDULER_STATISTICS_H

#include <string>
#include <vector>

#include "Common.h"
#include "RuleEngine.h"
#include "TaskManager.h"

// 按课程统计的信息。
struct SubjectStat {
    std::string subject;
    int total;
    int pending;
    int completed;
};

// 统计结果。所有字段在 Statistics::calculate 中会先清零。
struct StatisticsResult {
    int totalCount;
    int pendingCount;
    int completedCount;
    int overdueCount;
    int dueTodayCount;
    int dueSoonCount;
    int totalMinutesAll;
    int totalMinutesPending;
    int highPriorityCount;
    int importanceCounts[MAX_IMPORTANCE];
    int priorityLevelCounts[PRIORITY_LEVEL_COUNT];
    double completionRate;
    double averagePendingPriority;
    std::vector<SubjectStat> subjectStats;
    std::string summary;

    StatisticsResult();
};

// 统计模块：只负责汇总计算，不负责打印菜单。
class Statistics {
public:
    static StatisticsResult calculate(const TaskManager& manager,
                                      const RuleEngine& engine);
};

#endif // STUDY_TASK_SCHEDULER_STATISTICS_H
