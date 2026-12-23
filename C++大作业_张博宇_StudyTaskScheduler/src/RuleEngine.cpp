#include "RuleEngine.h"

#include <cmath>
#include <sstream>

#include "StringUtil.h"

using namespace std;

RuleConfig::RuleConfig()
    : urgencyWeight(DEFAULT_URGENCY_WEIGHT),
      importanceWeight(DEFAULT_IMPORTANCE_WEIGHT),
      useSystemDate(true),
      fixedDate(Date::today()) {
}

RuleEngine::RuleEngine() : config() {
}

const RuleConfig& RuleEngine::getConfig() const {
    return config;
}

bool RuleEngine::validateWeights(double urgencyWeight,
                                 double importanceWeight,
                                 string& error) {
    error.clear();

    if (!isfinite(urgencyWeight) || !isfinite(importanceWeight)) {
        error = "权重必须是有限数字。";
        return false;
    }
    if (urgencyWeight < 0.0 || urgencyWeight > 1.0 ||
        importanceWeight < 0.0 || importanceWeight > 1.0) {
        error = "两项权重都必须在 0~1 之间。";
        return false;
    }
    if (fabs((urgencyWeight + importanceWeight) - 1.0) > 0.0001) {
        error = "紧迫度权重与重要程度权重之和必须为 1.0。";
        return false;
    }
    return true;
}

bool RuleEngine::validateConfig(const RuleConfig& newConfig, string& error) {
    if (!validateWeights(newConfig.urgencyWeight, newConfig.importanceWeight, error)) {
        return false;
    }
    if (!newConfig.fixedDate.isValid()) {
        error = "固定模拟日期无效。";
        return false;
    }
    return true;
}

bool RuleEngine::setConfig(const RuleConfig& newConfig, string& error) {
    error.clear();
    if (!validateConfig(newConfig, error)) {
        return false;
    }
    config = newConfig;
    return true;
}

bool RuleEngine::setWeights(double urgencyWeight,
                            double importanceWeight,
                            string& error) {
    error.clear();
    if (!validateWeights(urgencyWeight, importanceWeight, error)) {
        return false;
    }
    config.urgencyWeight = urgencyWeight;
    config.importanceWeight = importanceWeight;
    return true;
}

void RuleEngine::setUseSystemDate(bool useSystemDate) {
    config.useSystemDate = useSystemDate;
}

bool RuleEngine::setFixedDate(const Date& date, string& error) {
    error.clear();
    if (!date.isValid()) {
        error = "固定模拟日期无效。";
        return false;
    }
    config.fixedDate = date;
    return true;
}

void RuleEngine::resetWeights() {
    config.urgencyWeight = DEFAULT_URGENCY_WEIGHT;
    config.importanceWeight = DEFAULT_IMPORTANCE_WEIGHT;
}

Date RuleEngine::getToday() const {
    if (config.useSystemDate) {
        return Date::today();
    }
    return config.fixedDate;
}

bool RuleEngine::isUsingSystemDate() const {
    return config.useSystemDate;
}

int RuleEngine::getDaysLeft(const Task& task) const {
    return task.daysLeft(getToday());
}

bool RuleEngine::isOverdue(const Task& task) const {
    return task.isOverdue(getToday());
}

bool RuleEngine::isDueToday(const Task& task) const {
    if (task.isCompleted() || !task.getDeadline().isValid()) {
        return false;
    }
    return task.daysLeft(getToday()) == 0;
}

bool RuleEngine::isNearDue(const Task& task) const {
    if (task.isCompleted() || !task.getDeadline().isValid()) {
        return false;
    }
    int days = task.daysLeft(getToday());
    return days >= 1 && days <= 3;
}

double RuleEngine::computeUrgencyScore(int daysLeft) const {
    // 先判断逾期/临近截止，再把天数映射成分数。
    if (daysLeft < 0) {
        return 100.0; // 已逾期
    }
    if (daysLeft == 0) {
        return 90.0;  // 今天截止
    }
    if (daysLeft <= 2) {
        return 80.0;  // 1~2 天
    }
    if (daysLeft <= 5) {
        return 65.0;  // 3~5 天
    }
    if (daysLeft <= 10) {
        return 50.0;  // 6~10 天
    }
    if (daysLeft <= 20) {
        return 30.0;  // 11~20 天
    }
    return 15.0;      // 20 天以上
}

double RuleEngine::computeImportanceScore(int importance) const {
    int value = importance;
    if (value < MIN_IMPORTANCE) {
        value = MIN_IMPORTANCE;
    }
    if (value > MAX_IMPORTANCE) {
        value = MAX_IMPORTANCE;
    }
    // 1~5 分映射为 20~100 分。
    return value * 20.0;
}

double RuleEngine::computePriorityScore(const Task& task) const {
    int daysLeft = getDaysLeft(task);
    double urgency = computeUrgencyScore(daysLeft);
    double importance = computeImportanceScore(task.getImportance());
    return urgency * config.urgencyWeight + importance * config.importanceWeight;
}

string RuleEngine::priorityLevelName(int level) const {
    switch (level) {
        case PRIORITY_VERY_HIGH:
            return "极高";
        case PRIORITY_HIGH:
            return "高";
        case PRIORITY_MEDIUM:
            return "中";
        case PRIORITY_LOW:
            return "低";
        case PRIORITY_VERY_LOW:
            return "很低";
        default:
            return "未知";
    }
}

PriorityResult RuleEngine::evaluate(const Task& task) const {
    PriorityResult result;
    Date today = getToday();
    int daysLeftValue = task.daysLeft(today);

    result.daysLeft = daysLeftValue;
    result.urgencyScore = computeUrgencyScore(daysLeftValue);
    result.importanceScore = computeImportanceScore(task.getImportance());
    result.score = result.urgencyScore * config.urgencyWeight
                 + result.importanceScore * config.importanceWeight;

    if (result.score >= PRIORITY_VERY_HIGH_SCORE) {
        result.level = PRIORITY_VERY_HIGH;
    } else if (result.score >= PRIORITY_HIGH_SCORE) {
        result.level = PRIORITY_HIGH;
    } else if (result.score >= PRIORITY_MEDIUM_SCORE) {
        result.level = PRIORITY_MEDIUM;
    } else if (result.score >= PRIORITY_LOW_SCORE) {
        result.level = PRIORITY_LOW;
    } else {
        result.level = PRIORITY_VERY_LOW;
    }
    result.levelName = priorityLevelName(result.level);

    result.overdue = (!task.isCompleted() && daysLeftValue < 0);
    result.dueToday = (!task.isCompleted() && daysLeftValue == 0);
    result.nearDue = (!task.isCompleted() && daysLeftValue >= 1 && daysLeftValue <= 3);

    // 针对任务本身给出简短建议；今日安排时还会结合可用时间给出具体原因。
    if (task.isCompleted()) {
        result.advice = "任务已完成，不需要再安排。";
    } else if (!task.getDeadline().isValid()) {
        result.advice = "截止日期无效，请修改任务。";
    } else if (daysLeftValue < 0) {
        result.advice = "已逾期 " + StringUtil::formatInt(-daysLeftValue) + " 天，请优先处理。";
    } else if (daysLeftValue == 0) {
        result.advice = "今天截止，请优先完成。";
    } else if (daysLeftValue <= 3) {
        result.advice = "3 天内截止，请尽快安排。";
    } else if (task.getImportance() >= 4 && daysLeftValue <= 7) {
        result.advice = "重要且临近截止，建议优先安排。";
    } else if (task.getDurationMinutes() >= 120) {
        result.advice = "预计用时较长，可考虑拆分任务。";
    } else {
        result.advice = "按计划推进即可。";
    }

    return result;
}

string RuleEngine::describePriorityRule() const {
    ostringstream output;
    output << "优先级规则：\n"
           << "  1. 紧迫度得分：逾期 100；今天截止 90；剩余 1~2 天 80；"
           << "3~5 天 65；6~10 天 50；11~20 天 30；20 天以上 15。\n"
           << "  2. 重要程度得分：重要程度 1~5 分对应 20、40、60、80、100 分。\n"
           << "  3. 综合优先级 = 紧迫度 × "
           << StringUtil::formatDouble(config.urgencyWeight, 2)
           << " + 重要性 × "
           << StringUtil::formatDouble(config.importanceWeight, 2)
           << "（两项权重之和为 1）。\n"
           << "  4. 等级：≥" << StringUtil::formatDouble(PRIORITY_VERY_HIGH_SCORE, 0)
           << " 极高；≥" << StringUtil::formatDouble(PRIORITY_HIGH_SCORE, 0)
           << " 高；≥" << StringUtil::formatDouble(PRIORITY_MEDIUM_SCORE, 0)
           << " 中；≥" << StringUtil::formatDouble(PRIORITY_LOW_SCORE, 0)
           << " 低；低于该值为很低。\n"
           << "  5. 排序：优先级降序；同分时按剩余天数少、重要程度高、"
           << "预计用时少、任务编号小排序。\n"
           << "  6. 预计用时用于判断当天能否安排，并作为排序的同分比较项。";
    return output.str();
}

string RuleEngine::describeDateMode() const {
    ostringstream output;
    output << "当前日期：" << getToday().toString() << "（"
           << (config.useSystemDate ? "系统日期" : "固定模拟日期") << "）";
    return output.str();
}
