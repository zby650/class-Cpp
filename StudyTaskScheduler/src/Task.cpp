#include "Task.h"

#include <sstream>

#include "StringUtil.h"

using namespace std;

Task::Task()
    : id(0), name(""), subject(""), deadline(), durationMinutes(0),
      importance(3), completed(false) {
}

Task::Task(int idValue,
           const string& nameValue,
           const string& subjectValue,
           const Date& deadlineValue,
           int durationValue,
           int importanceValue,
           bool completedValue)
    : id(idValue), name(nameValue), subject(subjectValue), deadline(deadlineValue),
      durationMinutes(durationValue), importance(importanceValue),
      completed(completedValue) {
}

int Task::getId() const {
    return id;
}

const string& Task::getName() const {
    return name;
}

const string& Task::getSubject() const {
    return subject;
}

Date Task::getDeadline() const {
    return deadline;
}

int Task::getDurationMinutes() const {
    return durationMinutes;
}

int Task::getImportance() const {
    return importance;
}

bool Task::isCompleted() const {
    return completed;
}

void Task::setId(int idValue) {
    id = idValue;
}

void Task::setName(const string& nameValue) {
    name = nameValue;
}

void Task::setSubject(const string& subjectValue) {
    subject = subjectValue;
}

void Task::setDeadline(const Date& deadlineValue) {
    deadline = deadlineValue;
}

void Task::setDurationMinutes(int durationValue) {
    durationMinutes = durationValue;
}

void Task::setImportance(int importanceValue) {
    importance = importanceValue;
}

void Task::setCompleted(bool completedValue) {
    completed = completedValue;
}

int Task::daysLeft(const Date& today) const {
    if (!deadline.isValid() || !today.isValid()) {
        return 0;
    }
    return deadline.daysFrom(today);
}

bool Task::isOverdue(const Date& today) const {
    if (completed) {
        return false;
    }
    return deadline.isValid() && today.isValid() && deadline < today;
}

string Task::serialize() const {
    ostringstream output;
    output << id << '|'
           << name << '|'
           << subject << '|'
           << deadline.toString() << '|'
           << durationMinutes << '|'
           << importance << '|'
           << (completed ? 1 : 0);
    return output.str();
}

bool Task::deserialize(const string& line, Task& out, string& error) {
    error.clear();

    string fields[8];
    int count = StringUtil::split(line, TASK_FIELD_SEPARATOR, fields, 8);
    if (count != 7) {
        error = "字段数量不正确（应为 7 个，用 | 分隔）";
        return false;
    }

    int idValue = 0;
    int durationValue = 0;
    int importanceValue = 0;
    int completedValue = 0;
    Date deadlineValue;

    if (!StringUtil::parseInt(fields[0], idValue)) {
        error = "任务编号不是有效整数";
        return false;
    }
    if (!Date::parse(fields[3], deadlineValue)) {
        error = "截止日期无效（应为 YYYY-MM-DD）";
        return false;
    }
    if (!StringUtil::parseInt(fields[4], durationValue)) {
        error = "预计用时不是有效整数";
        return false;
    }
    if (!StringUtil::parseInt(fields[5], importanceValue)) {
        error = "重要程度不是有效整数";
        return false;
    }
    if (!StringUtil::parseInt(fields[6], completedValue)) {
        error = "完成状态不是有效整数";
        return false;
    }
    if (completedValue != 0 && completedValue != 1) {
        error = "完成状态只能是 0 或 1";
        return false;
    }

    string nameValue = StringUtil::trim(fields[1]);
    string subjectValue = StringUtil::trim(fields[2]);

    out = Task(idValue, nameValue, subjectValue, deadlineValue,
               durationValue, importanceValue, completedValue == 1);
    return true;
}
