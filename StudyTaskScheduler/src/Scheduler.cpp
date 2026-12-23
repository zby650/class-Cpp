#include "Scheduler.h"

#include "StringUtil.h"

using namespace std;

ScheduleResult::ScheduleResult()
    : date(),
      availableMinutes(0),
      usedMinutes(0),
      remainingMinutes(0),
      candidateCount(0),
      summary("") {
}

namespace {

// 排序时使用的临时记录。把分数、剩余天数等一起存下来，
// 避免在比较时重复计算。
struct RankedTask {
    int index;
    double score;
    int daysLeft;
    int importance;
    int durationMinutes;
    int id;
};

// 返回 a 是否应排在 b 前面。
bool comesBefore(const RankedTask& a, const RankedTask& b) {
    const double EPSILON = 1e-9;

    if (a.score > b.score + EPSILON) {
        return true;
    }
    if (a.score < b.score - EPSILON) {
        return false;
    }
    if (a.daysLeft != b.daysLeft) {
        return a.daysLeft < b.daysLeft;
    }
    if (a.importance != b.importance) {
        return a.importance > b.importance;
    }
    if (a.durationMinutes != b.durationMinutes) {
        return a.durationMinutes < b.durationMinutes;
    }
    return a.id < b.id;
}

} // namespace

Scheduler::Scheduler() {
}

void Scheduler::sortIndicesByPriority(const TaskManager& manager,
                                      const RuleEngine& engine,
                                      vector<int>& indices) {
    int count = static_cast<int>(indices.size());
    if (count <= 1) {
        return;
    }

    vector<RankedTask> ranked;
    ranked.reserve(indices.size());

    for (int i = 0; i < count; ++i) {
        int index = indices[i];
        Task task = manager.getTaskAt(index);

        RankedTask item;
        item.index = index;
        item.score = engine.computePriorityScore(task);
        item.daysLeft = engine.getDaysLeft(task);
        item.importance = task.getImportance();
        item.durationMinutes = task.getDurationMinutes();
        item.id = task.getId();
        ranked.push_back(item);
    }

    // 手写插入排序（不使用 std::sort 代替核心优先级排序）。
    // 对已经基本有序的数据也很快；算法过程便于在报告中逐步说明。
    for (int i = 1; i < count; ++i) {
        RankedTask key = ranked[i];
        int j = i - 1;
        while (j >= 0 && comesBefore(key, ranked[j])) {
            ranked[j + 1] = ranked[j];
            --j;
        }
        ranked[j + 1] = key;
    }

    for (int i = 0; i < count; ++i) {
        indices[i] = ranked[i].index;
    }
}

bool Scheduler::generateTodaySchedule(const TaskManager& manager,
                                      const RuleEngine& engine,
                                      int availableMinutes,
                                      ScheduleResult& result,
                                      string& error) const {
    error.clear();

    if (availableMinutes < MIN_AVAILABLE_MINUTES ||
        availableMinutes > MAX_AVAILABLE_MINUTES) {
        error = "今日可用时间必须在 " + StringUtil::formatInt(MIN_AVAILABLE_MINUTES)
              + "～" + StringUtil::formatInt(MAX_AVAILABLE_MINUTES) + " 分钟之间。";
        return false;
    }

    result = ScheduleResult();
    result.date = engine.getToday();
    result.availableMinutes = availableMinutes;
    result.remainingMinutes = availableMinutes;
    result.usedMinutes = 0;

    // 1. 收集所有未完成任务。
    vector<int> indices;
    for (int i = 0; i < manager.getCount(); ++i) {
        Task task = manager.getTaskAt(i);
        if (!task.isCompleted()) {
            indices.push_back(i);
        }
    }
    result.candidateCount = static_cast<int>(indices.size());

    // 2. 按优先级排序（先判断逾期/临近截止，再结合重要程度）。
    sortIndicesByPriority(manager, engine, indices);

    // 3. 按排序后的顺序尝试安排到今天的可用时间内。
    int remaining = availableMinutes;
    int used = 0;

    for (size_t i = 0; i < indices.size(); ++i) {
        Task task = manager.getTaskAt(indices[i]);
        int duration = task.getDurationMinutes();

        if (duration <= remaining) {
            // 能完整放入今天的时间，才安排。
            ScheduledTask item;
            item.taskId = task.getId();
            item.minutes = duration;
            result.scheduled.push_back(item);

            remaining -= duration;
            used += duration;
        } else {
            // 放不下：记录原因，然后继续看后面的较小任务。
            UnscheduledTask item;
            item.taskId = task.getId();

            if (availableMinutes == 0) {
                item.reason = "今日可用时间为 0，无法安排任务。";
            } else if (duration > availableMinutes) {
                item.reason = "预计用时 " + StringUtil::formatInt(duration)
                            + " 分钟，超过今日可用时间 "
                            + StringUtil::formatInt(availableMinutes) + " 分钟。";
            } else if (remaining == 0) {
                item.reason = "今日可用时间已用完（任务需 "
                            + StringUtil::formatInt(duration) + " 分钟）。";
            } else {
                item.reason = "今日剩余可用时间不足（剩余 "
                            + StringUtil::formatInt(remaining) + " 分钟，任务需 "
                            + StringUtil::formatInt(duration) + " 分钟）。";
            }
            result.unscheduled.push_back(item);
        }
    }

    // 再做一次检查，确保安排结果没有超过当天可用时间。
    if (used > availableMinutes) {
        error = "内部错误：已安排时间超过今日可用时间。";
        return false;
    }

    result.usedMinutes = used;
    result.remainingMinutes = remaining;

    // 4. 生成摘要文字。
    int pendingCount = result.candidateCount;
    int scheduledCount = static_cast<int>(result.scheduled.size());
    int unscheduledCount = static_cast<int>(result.unscheduled.size());

    if (pendingCount == 0) {
        result.summary = "没有未完成任务，今日任务清单为空。";
    } else if (availableMinutes == 0) {
        result.summary = "今日可用时间为 0 分钟，所有候选任务均未安排。";
    } else if (scheduledCount == 0) {
        result.summary = "共有 " + StringUtil::formatInt(pendingCount)
                       + " 个候选任务，但都没有安排在今天的可用时间内；请查看未安排原因。";
    } else if (unscheduledCount == 0) {
        result.summary = "共有 " + StringUtil::formatInt(pendingCount)
                       + " 个候选任务，全部安排在今天的可用时间内，还剩 "
                       + StringUtil::formatInt(remaining) + " 分钟。";
    } else {
        result.summary = "共有 " + StringUtil::formatInt(pendingCount)
                       + " 个候选任务，已安排 " + StringUtil::formatInt(scheduledCount)
                       + " 个，未安排 " + StringUtil::formatInt(unscheduledCount)
                       + " 个；今日已用 " + StringUtil::formatInt(used)
                       + " 分钟，剩余 " + StringUtil::formatInt(remaining) + " 分钟。";
    }

    return true;
}
