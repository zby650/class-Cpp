#ifndef STUDY_TASK_SCHEDULER_RULE_ENGINE_H
#define STUDY_TASK_SCHEDULER_RULE_ENGINE_H

#include <string>

#include "Common.h"
#include "Date.h"
#include "Task.h"

// 优先级等级：从低到高。
enum PriorityLevel {
    PRIORITY_VERY_LOW = 0,
    PRIORITY_LOW = 1,
    PRIORITY_MEDIUM = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_VERY_HIGH = 4
};

// 优先级等级划分分数（与 evaluate 中的判断保持一致）。
const double PRIORITY_VERY_HIGH_SCORE = 85.0;
const double PRIORITY_HIGH_SCORE = 65.0;
const double PRIORITY_MEDIUM_SCORE = 45.0;
const double PRIORITY_LOW_SCORE = 25.0;

// 优先级等级的总数（很低、低、中、高、极高）。
const int PRIORITY_LEVEL_COUNT = 5;

// 规则配置：两项权重以及“今天”的取值方式。
// useSystemDate = true 时使用系统当前日期；
// useSystemDate = false 时使用 fixedDate，方便稳定演示和测试。
struct RuleConfig {
    double urgencyWeight;
    double importanceWeight;
    bool useSystemDate;
    Date fixedDate;

    RuleConfig();
};

// 对一条任务进行规则判断后的结果，界面和统计会用到这些字段。
struct PriorityResult {
    double score;
    double urgencyScore;
    double importanceScore;
    int level;
    std::string levelName;
    int daysLeft;
    bool overdue;
    bool dueToday;
    bool nearDue;
    std::string advice;
};

// 规则引擎：实现紧迫度判断、优先级评分和等级划分。
// 这里不负责排序和安排，排序在 Scheduler 中完成。
class RuleEngine {
public:
    RuleEngine();

    const RuleConfig& getConfig() const;

    // 整体设置（用于从配置文件加载或界面修改日期模式）。
    bool setConfig(const RuleConfig& newConfig, std::string& error);

    // 只修改两项权重，要求两者均在 0~1 之间且之和为 1。
    bool setWeights(double urgencyWeight, double importanceWeight, std::string& error);

    // 只修改日期模式；fixedDate 仍需通过 setFixedDate 设置。
    void setUseSystemDate(bool useSystemDate);

    bool setFixedDate(const Date& date, std::string& error);

    // 恢复默认权重（紧迫度 0.60，重要程度 0.40），不改变日期设置。
    void resetWeights();

    // 当前用于判断逾期和临近截止的“今天”。
    Date getToday() const;
    bool isUsingSystemDate() const;

    int getDaysLeft(const Task& task) const;
    bool isOverdue(const Task& task) const;
    bool isDueToday(const Task& task) const;
    bool isNearDue(const Task& task) const;

    double computeUrgencyScore(int daysLeft) const;
    double computeImportanceScore(int importance) const;
    double computePriorityScore(const Task& task) const;

    PriorityResult evaluate(const Task& task) const;

    std::string priorityLevelName(int level) const;

    static bool validateWeights(double urgencyWeight,
                                double importanceWeight,
                                std::string& error);
    static bool validateConfig(const RuleConfig& config, std::string& error);

    // 生成给界面/报告使用的规则说明文字。
    std::string describePriorityRule() const;
    std::string describeDateMode() const;

private:
    RuleConfig config;
};

#endif // STUDY_TASK_SCHEDULER_RULE_ENGINE_H
