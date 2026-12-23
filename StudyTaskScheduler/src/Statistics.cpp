#include "Statistics.h"

#include <sstream>

#include "StringUtil.h"

using namespace std;

StatisticsResult::StatisticsResult()
    : totalCount(0),
      pendingCount(0),
      completedCount(0),
      overdueCount(0),
      dueTodayCount(0),
      dueSoonCount(0),
      totalMinutesAll(0),
      totalMinutesPending(0),
      highPriorityCount(0),
      completionRate(0.0),
      averagePendingPriority(0.0),
      summary("") {
    for (int i = 0; i < MAX_IMPORTANCE; ++i) {
        importanceCounts[i] = 0;
    }
    for (int i = 0; i < PRIORITY_LEVEL_COUNT; ++i) {
        priorityLevelCounts[i] = 0;
    }
}

namespace {

// 在已有课程统计中查找课程，忽略 ASCII 大小写。
int findSubjectIndex(const vector<SubjectStat>& stats, const string& subject) {
    string target = StringUtil::toLowerAscii(StringUtil::trim(subject));
    for (size_t i = 0; i < stats.size(); ++i) {
        string current = StringUtil::toLowerAscii(StringUtil::trim(stats[i].subject));
        if (current == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

} // namespace

StatisticsResult Statistics::calculate(const TaskManager& manager,
                                       const RuleEngine& engine) {
    StatisticsResult result;
    Date today = engine.getToday();
    double pendingPrioritySum = 0.0;

    for (int i = 0; i < manager.getCount(); ++i) {
        Task task = manager.getTaskAt(i);
        bool completed = task.isCompleted();

        ++result.totalCount;
        result.totalMinutesAll += task.getDurationMinutes();

        int importance = task.getImportance();
        if (importance >= MIN_IMPORTANCE && importance <= MAX_IMPORTANCE) {
            ++result.importanceCounts[importance - 1];
        }

        if (completed) {
            ++result.completedCount;
        } else {
            ++result.pendingCount;
            result.totalMinutesPending += task.getDurationMinutes();

            int days = task.daysLeft(today);
            if (days < 0) {
                ++result.overdueCount;
            } else if (days == 0) {
                ++result.dueTodayCount;
            } else if (days <= 3) {
                ++result.dueSoonCount;
            }

            PriorityResult priority = engine.evaluate(task);
            pendingPrioritySum += priority.score;
            if (priority.level >= 0 && priority.level < PRIORITY_LEVEL_COUNT) {
                ++result.priorityLevelCounts[priority.level];
            }
            if (priority.level >= PRIORITY_HIGH) {
                ++result.highPriorityCount;
            }
        }

        // 按课程汇总；课程数量不设固定上限。
        int subjectIndex = findSubjectIndex(result.subjectStats, task.getSubject());
        if (subjectIndex < 0) {
            SubjectStat stat;
            stat.subject = task.getSubject();
            stat.total = 0;
            stat.pending = 0;
            stat.completed = 0;
            result.subjectStats.push_back(stat);
            subjectIndex = static_cast<int>(result.subjectStats.size()) - 1;
        }

        ++result.subjectStats[subjectIndex].total;
        if (completed) {
            ++result.subjectStats[subjectIndex].completed;
        } else {
            ++result.subjectStats[subjectIndex].pending;
        }
    }

    if (result.totalCount > 0) {
        result.completionRate =
            static_cast<double>(result.completedCount) * 100.0 / result.totalCount;
    }
    if (result.pendingCount > 0) {
        result.averagePendingPriority = pendingPrioritySum / result.pendingCount;
    }

    if (result.totalCount == 0) {
        result.summary = "当前没有任务数据。";
    } else {
        ostringstream output;
        output << "共 " << result.totalCount << " 个任务：已完成 " << result.completedCount
               << " 个，未完成 " << result.pendingCount << " 个"
               << "（其中逾期 " << result.overdueCount
               << " 个、今天截止 " << result.dueTodayCount
               << " 个、3 天内到期 " << result.dueSoonCount << " 个）。"
               << "未完成任务预计用时 " << result.totalMinutesPending
               << " 分钟，平均优先级 "
               << StringUtil::formatDouble(result.averagePendingPriority, 2)
               << "，完成率 "
               << StringUtil::formatDouble(result.completionRate, 2) << "%。";
        result.summary = output.str();
    }

    return result;
}
