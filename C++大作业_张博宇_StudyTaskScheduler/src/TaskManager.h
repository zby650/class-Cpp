#ifndef STUDY_TASK_SCHEDULER_TASK_MANAGER_H
#define STUDY_TASK_SCHEDULER_TASK_MANAGER_H

#include <string>
#include <vector>

#include "Common.h"
#include "Date.h"
#include "Task.h"

// 任务集合管理类：负责增加、删除、修改、按编号查找、重复校验等
// “数据层”的工作；不负责菜单输出，也不负责优先级算法。
class TaskManager {
public:
    TaskManager();

    void clear();
    int getCount() const;
    bool isEmpty() const;
    int getNextId() const;

    // 按数组下标取得任务副本（界面层用它遍历，不需要接触内部数组）。
    Task getTaskAt(int index) const;

    // 按编号查找任务，返回是否找到，同时给出任务副本和数组下标。
    bool getTaskById(int id, Task& outTask, int& outIndex) const;
    int findIndexById(int id) const;

    // 添加任务。preserveId = true 用于从文件读取时保留原编号；
    // 普通录入时传 false，由系统自动分配新编号。
    bool addTask(const Task& task, bool preserveId, std::string& error);

    // 修改任务（编号不允许改变）。updatedTask 表示修改后的内容。
    bool modifyTask(int id, const Task& updatedTask, std::string& error);

    bool deleteTask(int id, std::string& error);
    bool setCompleted(int id, bool completed, std::string& error);

    // 检查是否已有“名称 + 课程 + 截止日期”相同的任务。
    // excludeId 用于修改任务时排除自己，避免误判。
    bool hasDuplicate(const std::string& name,
                      const std::string& subject,
                      const Date& deadline,
                      int excludeId) const;

    int countOverduePending(const Date& today) const;

private:
    std::vector<Task> tasks;
    int nextId;

    bool validateTask(const Task& task, std::string& error) const;
    bool hasDuplicateId(int id) const;
};

#endif // STUDY_TASK_SCHEDULER_TASK_MANAGER_H
