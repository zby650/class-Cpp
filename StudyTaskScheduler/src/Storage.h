#ifndef STUDY_TASK_SCHEDULER_STORAGE_H
#define STUDY_TASK_SCHEDULER_STORAGE_H

#include <string>

#include "Date.h"
#include "RuleEngine.h"
#include "TaskManager.h"

// 读取任务文件后的结果信息。
struct TaskLoadResult {
    bool fileFound;
    bool fileEmpty;
    int loadedCount;
    int skippedCount;
    std::string message;

    TaskLoadResult();
};

// 读取配置文件后的结果信息。
struct ConfigLoadResult {
    bool fileFound;
    bool fileEmpty;
    std::string message;

    ConfigLoadResult();
};

// 文件存储类：把任务、配置和安排结果与文本文件之间进行转换。
// 它只负责文件 I/O，不负责菜单交互和优先级计算。
class Storage {
public:
    Storage();
    Storage(const std::string& tasksFilePath, const std::string& configFilePath);

    std::string getTasksPath() const;
    std::string getConfigPath() const;
    std::string getSchedulePath(const Date& date) const;

    bool saveTasks(const TaskManager& manager, std::string& error) const;

    // 读取任务文件。会先清空 manager；文件中格式错误或重复的记录会被跳过，
    // 并在返回结果中说明读取了多少条、跳过了多少条。
    TaskLoadResult loadTasks(TaskManager& manager) const;

    // 读取配置文件。会先把 config 重置为默认值，再读取文件中的配置项。
    // 文件中缺失或无法解析的项目会保留默认值并在 message 中说明。
    ConfigLoadResult loadConfig(RuleConfig& config) const;

    bool saveConfig(const RuleConfig& config, std::string& error) const;

    bool saveSchedule(const Date& date,
                      const std::string& content,
                      std::string& error) const;

    bool readSchedule(const Date& date,
                      std::string& content,
                      std::string& error) const;

private:
    std::string tasksPath;
    std::string configPath;
    std::string dataDirectory;

    std::string buildSchedulePath(const Date& date) const;
};

#endif // STUDY_TASK_SCHEDULER_STORAGE_H
