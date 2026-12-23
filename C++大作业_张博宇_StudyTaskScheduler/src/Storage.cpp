#include "Storage.h"

#include <fstream>
#include <sstream>

#include "StringUtil.h"

using namespace std;

TaskLoadResult::TaskLoadResult()
    : fileFound(false), fileEmpty(false), loadedCount(0), skippedCount(0), message("") {
}

ConfigLoadResult::ConfigLoadResult()
    : fileFound(false), fileEmpty(false), message("") {
}

Storage::Storage()
    : tasksPath("data/tasks.txt"),
      configPath("data/config.txt"),
      dataDirectory("data/") {
}

Storage::Storage(const string& tasksFilePath, const string& configFilePath)
    : tasksPath(tasksFilePath),
      configPath(configFilePath),
      dataDirectory("") {
    size_t slashPosition = tasksFilePath.find_last_of("/\\");
    if (slashPosition != string::npos) {
        dataDirectory = tasksFilePath.substr(0, slashPosition + 1);
    }
}

string Storage::getTasksPath() const {
    return tasksPath;
}

string Storage::getConfigPath() const {
    return configPath;
}

string Storage::buildSchedulePath(const Date& date) const {
    return dataDirectory + "schedule_" + date.toString() + ".txt";
}

string Storage::getSchedulePath(const Date& date) const {
    return buildSchedulePath(date);
}

namespace {

// 控制错误提示数量，避免坏文件产生一行一条的刷屏信息。
void appendWarning(ostringstream& output,
                   int& warningCount,
                   int lineNumber,
                   const string& message) {
    if (warningCount < 5) {
        output << "  第 " << lineNumber << " 行：" << message << "\n";
        ++warningCount;
    }
}

} // namespace

bool Storage::saveTasks(const TaskManager& manager, string& error) const {
    error.clear();

    ofstream output(tasksPath.c_str());
    if (!output) {
        error = "无法写入任务数据文件：" + tasksPath
              + "（请确认 data 目录存在且有写权限）。";
        return false;
    }

    output << "# 学习任务安排系统 - 任务数据\n"
           << "# 字段：id|name|subject|deadline|durationMinutes|importance|completed\n"
           << "# deadline 格式为 YYYY-MM-DD；importance 为 1~5；completed 为 0/1\n";

    for (int i = 0; i < manager.getCount(); ++i) {
        output << manager.getTaskAt(i).serialize() << "\n";
    }

    if (!output) {
        error = "写入任务数据文件失败：" + tasksPath;
        return false;
    }
    output.close();
    if (output.fail()) {
        error = "关闭任务数据文件时发生错误：" + tasksPath;
        return false;
    }
    return true;
}

TaskLoadResult Storage::loadTasks(TaskManager& manager) const {
    TaskLoadResult result;
    manager.clear();

    ifstream input(tasksPath.c_str());
    if (!input) {
        result.message = "任务数据文件不存在：" + tasksPath + "。";
        return result;
    }

    result.fileFound = true;

    int lineNumber = 0;
    int dataLineCount = 0;
    int skippedCount = 0;
    int warningCount = 0;
    ostringstream warnings;

    string line;
    while (getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            StringUtil::removeUtf8Bom(line);
        }

        string content = StringUtil::trim(line);
        if (content.empty() || content[0] == '#') {
            continue;
        }

        ++dataLineCount;

        Task task;
        string parseError;
        if (!Task::deserialize(content, task, parseError)) {
            ++skippedCount;
            appendWarning(warnings, warningCount, lineNumber, parseError);
            continue;
        }

        string addError;
        if (!manager.addTask(task, true, addError)) {
            ++skippedCount;
            appendWarning(warnings, warningCount, lineNumber, addError);
            continue;
        }
    }

    result.fileEmpty = (dataLineCount == 0);
    result.loadedCount = manager.getCount();
    result.skippedCount = skippedCount;

    ostringstream message;
    if (result.fileEmpty) {
        message << "任务数据文件为空：" << tasksPath << "。当前任务列表为空。";
    } else {
        message << "任务数据文件：" << tasksPath
                << "；成功读取 " << result.loadedCount
                << " 条，跳过 " << skippedCount << " 条。";
        if (skippedCount > 0) {
            message << "\n";
            if (warningCount > 0) {
                message << warnings.str();
            }
            if (skippedCount > warningCount) {
                message << "  其余错误信息省略。\n";
            }
        }
    }

    result.message = message.str();
    return result;
}

ConfigLoadResult Storage::loadConfig(RuleConfig& config) const {
    ConfigLoadResult result;
    config = RuleConfig();

    ifstream input(configPath.c_str());
    if (!input) {
        result.message = "配置文件不存在：" + configPath + "。";
        return result;
    }

    result.fileFound = true;

    int lineNumber = 0;
    int contentLineCount = 0;
    int warningCount = 0;
    ostringstream warnings;

    string line;
    while (getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            StringUtil::removeUtf8Bom(line);
        }

        string content = StringUtil::trim(line);
        if (content.empty() || content[0] == '#') {
            continue;
        }

        ++contentLineCount;

        size_t equalPosition = content.find('=');
        if (equalPosition == string::npos) {
            appendWarning(warnings, warningCount, lineNumber,
                          "无法识别的配置行（缺少 =）");
            continue;
        }

        string rawKey = StringUtil::trim(content.substr(0, equalPosition));
        string value = StringUtil::trim(content.substr(equalPosition + 1));
        string key = StringUtil::toLowerAscii(rawKey);

        if (key.empty() || value.empty()) {
            appendWarning(warnings, warningCount, lineNumber,
                          "配置项名称或值为空");
            continue;
        }

        if (key == "urgencyweight") {
            double parsed = 0.0;
            if (StringUtil::parseDouble(value, parsed)) {
                config.urgencyWeight = parsed;
            } else {
                appendWarning(warnings, warningCount, lineNumber,
                              "urgencyWeight 不是有效数字");
            }
        } else if (key == "importanceweight") {
            double parsed = 0.0;
            if (StringUtil::parseDouble(value, parsed)) {
                config.importanceWeight = parsed;
            } else {
                appendWarning(warnings, warningCount, lineNumber,
                              "importanceWeight 不是有效数字");
            }
        } else if (key == "datemode") {
            string mode = StringUtil::toLowerAscii(value);
            if (mode == "system") {
                config.useSystemDate = true;
            } else if (mode == "fixed") {
                config.useSystemDate = false;
            } else {
                appendWarning(warnings, warningCount, lineNumber,
                              "dateMode 只能是 system 或 fixed");
            }
        } else if (key == "fixeddate") {
            Date parsedDate;
            if (Date::parse(value, parsedDate)) {
                config.fixedDate = parsedDate;
            } else {
                appendWarning(warnings, warningCount, lineNumber,
                              "fixedDate 不是有效日期（应为 YYYY-MM-DD）");
            }
        } else {
            appendWarning(warnings, warningCount, lineNumber,
                          "未知配置项：" + rawKey);
        }
    }

    result.fileEmpty = (contentLineCount == 0);

    ostringstream message;
    if (result.fileEmpty) {
        message << "配置文件为空：" << configPath << "。将使用默认设置。";
    } else {
        message << "配置文件：" << configPath << " 已读取。";
        if (warningCount > 0) {
            message << "\n" << warnings.str();
        }
    }

    result.message = message.str();
    return result;
}

bool Storage::saveConfig(const RuleConfig& config, string& error) const {
    error.clear();

    string validationError;
    if (!RuleEngine::validateConfig(config, validationError)) {
        error = "配置不合法，无法保存：" + validationError;
        return false;
    }

    ofstream output(configPath.c_str());
    if (!output) {
        error = "无法写入配置文件：" + configPath
              + "（请确认 data 目录存在且有写权限）。";
        return false;
    }

    output << "# 学习任务安排系统 - 配置文件\n"
           << "# urgencyWeight + importanceWeight 必须等于 1.0\n"
           << "# dateMode: system 表示系统当前日期；fixed 表示固定模拟日期\n"
           << "urgencyWeight=" << StringUtil::formatDouble(config.urgencyWeight, 6) << "\n"
           << "importanceWeight=" << StringUtil::formatDouble(config.importanceWeight, 6) << "\n"
           << "dateMode=" << (config.useSystemDate ? "system" : "fixed") << "\n"
           << "fixedDate=" << config.fixedDate.toString() << "\n";

    if (!output) {
        error = "写入配置文件失败：" + configPath;
        return false;
    }
    output.close();
    if (output.fail()) {
        error = "关闭配置文件时发生错误：" + configPath;
        return false;
    }
    return true;
}

bool Storage::saveSchedule(const Date& date,
                           const string& content,
                           string& error) const {
    error.clear();

    string path = buildSchedulePath(date);
    ofstream output(path.c_str());
    if (!output) {
        error = "无法写入安排结果文件：" + path
              + "（请确认 data 目录存在且有写权限）。";
        return false;
    }

    output << content;
    if (content.empty() || content[content.size() - 1] != '\n') {
        output << "\n";
    }

    if (!output) {
        error = "写入安排结果文件失败：" + path;
        return false;
    }
    output.close();
    if (output.fail()) {
        error = "关闭安排结果文件时发生错误：" + path;
        return false;
    }
    return true;
}

bool Storage::readSchedule(const Date& date,
                           string& content,
                           string& error) const {
    error.clear();
    content.clear();

    string path = buildSchedulePath(date);
    ifstream input(path.c_str());
    if (!input) {
        error = "今日安排结果文件不存在：" + path + "。";
        return false;
    }

    ostringstream buffer;
    buffer << input.rdbuf();
    content = buffer.str();
    if (input.bad()) {
        error = "读取安排结果文件时发生错误：" + path;
        return false;
    }
    return true;
}
