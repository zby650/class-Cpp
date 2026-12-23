#ifndef STUDY_TASK_SCHEDULER_CONSOLE_UI_H
#define STUDY_TASK_SCHEDULER_CONSOLE_UI_H

#include <string>
#include <vector>

#include "Common.h"
#include "Date.h"
#include "RuleEngine.h"
#include "Scheduler.h"
#include "Statistics.h"
#include "Storage.h"
#include "Task.h"
#include "TaskManager.h"

// 控制台界面类：负责所有菜单、提示、输入流程和结果显示。
// 它本身不实现优先级算法，而是调用 RuleEngine / Scheduler / Statistics。
class ConsoleUI {
public:
    ConsoleUI();
    int run();

private:
    struct QueryCriteria {
        bool byId;
        int id;
        bool keywordEnabled;
        std::string keyword;
        bool subjectEnabled;
        std::string subject;
        bool dateRangeEnabled;
        Date startDate;
        Date endDate;
        int statusFilter; // 0=全部，1=未完成，2=已完成，3=已逾期

        QueryCriteria();
    };

    TaskManager manager;
    RuleEngine engine;
    Storage storage;

    // 启动与加载
    void loadSettingsAtStartup();
    void loadTasksAtStartup();
    void printWelcome() const;

    // 菜单
    void printMainMenu() const;
    void printQueryMenu() const;
    void printSettingsMenu() const;
    void printDataMenu() const;

    // 主要功能
    void addTaskFlow();
    void listAllTasksFlow();
    void queryFlow();
    void modifyTaskFlow();
    void deleteTaskFlow();
    void changeCompletionFlow();
    void generateScheduleFlow();
    void statisticsFlow();
    void settingsFlow();
    void dataFlow();
    void helpFlow();

    // 查询
    void runQuery(const QueryCriteria& criteria);
    int collectQueryIndices(const QueryCriteria& criteria,
                            std::vector<int>& indices) const;
    bool matchesQuery(const Task& task, const QueryCriteria& criteria) const;

    // 显示
    std::string statusText(const Task& task) const;
    std::string daysLeftText(const Task& task) const;
    std::string taskCompactText(const Task& task) const;
    std::string taskDetailText(const Task& task) const;
    void printTaskCompact(const Task& task) const;
    void printTaskDetail(const Task& task) const;
    void printSortedTasks(std::vector<int> indices,
                          const std::string& title) const;

    // 今日安排
    std::string buildScheduleReport(const ScheduleResult& result) const;
    void showSavedSchedule();

    // 自动保存
    void autoSaveTasks();
    void autoSaveConfig();

    // 设置
    void showCurrentSettings() const;
    void changeWeightsFlow();
    void changeDateModeFlow();
    void setFixedDateFlow();
    void resetWeightsFlow();
};

#endif // STUDY_TASK_SCHEDULER_CONSOLE_UI_H
