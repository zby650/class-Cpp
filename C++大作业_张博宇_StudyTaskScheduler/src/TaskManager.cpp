#include "TaskManager.h"

#include "StringUtil.h"

using namespace std;

TaskManager::TaskManager() : nextId(1) {
}

void TaskManager::clear() {
    tasks.clear();
    nextId = 1;
}

int TaskManager::getCount() const {
    return static_cast<int>(tasks.size());
}

bool TaskManager::isEmpty() const {
    return tasks.empty();
}

int TaskManager::getNextId() const {
    return nextId;
}

Task TaskManager::getTaskAt(int index) const {
    if (index < 0 || index >= static_cast<int>(tasks.size())) {
        return Task();
    }
    return tasks[index];
}

bool TaskManager::getTaskById(int id, Task& outTask, int& outIndex) const {
    int index = findIndexById(id);
    if (index < 0) {
        outIndex = -1;
        return false;
    }
    outTask = tasks[index];
    outIndex = index;
    return true;
}

int TaskManager::findIndexById(int id) const {
    for (size_t i = 0; i < tasks.size(); ++i) {
        if (tasks[i].getId() == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool TaskManager::hasDuplicateId(int id) const {
    return findIndexById(id) >= 0;
}

bool TaskManager::validateTask(const Task& task, string& error) const {
    error.clear();

    const string& name = task.getName();
    const string& subject = task.getSubject();

    if (name.empty()) {
        error = "任务名称不能为空。";
        return false;
    }
    if (static_cast<int>(name.size()) > MAX_TASK_NAME_BYTES) {
        error = "任务名称过长，最多 " + StringUtil::formatInt(MAX_TASK_NAME_BYTES) + " 字节。";
        return false;
    }
    if (name.find(TASK_FIELD_SEPARATOR) != string::npos) {
        error = "任务名称不能包含字符 |。";
        return false;
    }
    if (name.find('\n') != string::npos || name.find('\r') != string::npos) {
        error = "任务名称不能包含换行符。";
        return false;
    }

    if (subject.empty()) {
        error = "所属课程不能为空。";
        return false;
    }
    if (static_cast<int>(subject.size()) > MAX_SUBJECT_BYTES) {
        error = "所属课程名称过长，最多 " + StringUtil::formatInt(MAX_SUBJECT_BYTES) + " 字节。";
        return false;
    }
    if (subject.find(TASK_FIELD_SEPARATOR) != string::npos) {
        error = "所属课程不能包含字符 |。";
        return false;
    }
    if (subject.find('\n') != string::npos || subject.find('\r') != string::npos) {
        error = "所属课程不能包含换行符。";
        return false;
    }

    if (!task.getDeadline().isValid()) {
        error = "截止日期无效。";
        return false;
    }

    if (task.getDurationMinutes() < MIN_DURATION_MINUTES ||
        task.getDurationMinutes() > MAX_DURATION_MINUTES) {
        error = "预计用时应为 " + StringUtil::formatInt(MIN_DURATION_MINUTES)
              + "～" + StringUtil::formatInt(MAX_DURATION_MINUTES) + " 分钟。";
        return false;
    }

    if (task.getImportance() < MIN_IMPORTANCE || task.getImportance() > MAX_IMPORTANCE) {
        error = "重要程度应为 " + StringUtil::formatInt(MIN_IMPORTANCE)
              + "～" + StringUtil::formatInt(MAX_IMPORTANCE) + "。";
        return false;
    }

    return true;
}

bool TaskManager::hasDuplicate(const string& name,
                               const string& subject,
                               const Date& deadline,
                               int excludeId) const {
    string targetName = StringUtil::toLowerAscii(StringUtil::trim(name));
    string targetSubject = StringUtil::toLowerAscii(StringUtil::trim(subject));

    for (size_t i = 0; i < tasks.size(); ++i) {
        const Task& current = tasks[i];
        if (current.getId() == excludeId) {
            continue;
        }
        if (current.getDeadline() != deadline) {
            continue;
        }

        string currentName = StringUtil::toLowerAscii(StringUtil::trim(current.getName()));
        string currentSubject = StringUtil::toLowerAscii(StringUtil::trim(current.getSubject()));
        if (currentName == targetName && currentSubject == targetSubject) {
            return true;
        }
    }
    return false;
}

bool TaskManager::addTask(const Task& task, bool preserveId, string& error) {
    error.clear();

    if (preserveId) {
        if (task.getId() <= 0) {
            error = "任务编号必须是正整数。";
            return false;
        }
        if (hasDuplicateId(task.getId())) {
            error = "任务编号重复：" + StringUtil::formatInt(task.getId()) + "。";
            return false;
        }
    }

    Task candidate = task;
    candidate.setName(StringUtil::trim(task.getName()));
    candidate.setSubject(StringUtil::trim(task.getSubject()));

    string validationError;
    if (!validateTask(candidate, validationError)) {
        error = validationError;
        return false;
    }

    int excludeId = preserveId ? candidate.getId() : -1;
    if (hasDuplicate(candidate.getName(), candidate.getSubject(),
                     candidate.getDeadline(), excludeId)) {
        error = "已存在重复任务：任务名称、所属课程和截止日期都相同。";
        return false;
    }

    if (!preserveId) {
        int newId = nextId;
        while (findIndexById(newId) >= 0) {
            ++newId;
        }
        candidate.setId(newId);
        nextId = newId + 1;
    } else {
        if (candidate.getId() >= nextId) {
            nextId = candidate.getId() + 1;
        }
    }

    tasks.push_back(candidate);
    return true;
}

bool TaskManager::modifyTask(int id, const Task& updatedTask, string& error) {
    error.clear();

    int index = findIndexById(id);
    if (index < 0) {
        error = "未找到编号为 " + StringUtil::formatInt(id) + " 的任务。";
        return false;
    }

    Task candidate = updatedTask;
    candidate.setId(id);
    candidate.setName(StringUtil::trim(updatedTask.getName()));
    candidate.setSubject(StringUtil::trim(updatedTask.getSubject()));

    string validationError;
    if (!validateTask(candidate, validationError)) {
        error = validationError;
        return false;
    }

    if (hasDuplicate(candidate.getName(), candidate.getSubject(),
                     candidate.getDeadline(), id)) {
        error = "修改后的任务与已有任务重复：任务名称、所属课程和截止日期都相同。";
        return false;
    }

    tasks[index] = candidate;
    return true;
}

bool TaskManager::deleteTask(int id, string& error) {
    error.clear();

    int index = findIndexById(id);
    if (index < 0) {
        error = "未找到编号为 " + StringUtil::formatInt(id) + " 的任务。";
        return false;
    }

    tasks.erase(tasks.begin() + index);
    return true;
}

bool TaskManager::setCompleted(int id, bool completed, string& error) {
    error.clear();

    int index = findIndexById(id);
    if (index < 0) {
        error = "未找到编号为 " + StringUtil::formatInt(id) + " 的任务。";
        return false;
    }

    tasks[index].setCompleted(completed);
    return true;
}

int TaskManager::countOverduePending(const Date& today) const {
    int overdue = 0;
    for (size_t i = 0; i < tasks.size(); ++i) {
        if (tasks[i].isOverdue(today)) {
            ++overdue;
        }
    }
    return overdue;
}
