#include "ConsoleUI.h"

#include <climits>
#include <iostream>
#include <sstream>

#include "InputHelper.h"
#include "StringUtil.h"

using namespace std;

namespace {

void printDivider() {
    cout << "------------------------------------------------------------\n";
}

} // namespace

ConsoleUI::QueryCriteria::QueryCriteria()
    : byId(false),
      id(0),
      keywordEnabled(false),
      keyword(""),
      subjectEnabled(false),
      subject(""),
      dateRangeEnabled(false),
      startDate(),
      endDate(),
      statusFilter(0) {
}

ConsoleUI::ConsoleUI() {
}

int ConsoleUI::run() {
    printWelcome();

    loadSettingsAtStartup();
    loadTasksAtStartup();

    cout << engine.describeDateMode()
         << "；已加载任务 " << manager.getCount() << " 条。\n";

    bool running = true;
    while (running && !InputHelper::isInputClosed()) {
        printMainMenu();

        int choice = -1;
        if (!InputHelper::readInt("请选择功能编号: ", 0, 11, choice)) {
            break;
        }

        switch (choice) {
            case 1:
                addTaskFlow();
                break;
            case 2:
                listAllTasksFlow();
                break;
            case 3:
                queryFlow();
                break;
            case 4:
                modifyTaskFlow();
                break;
            case 5:
                deleteTaskFlow();
                break;
            case 6:
                changeCompletionFlow();
                break;
            case 7:
                generateScheduleFlow();
                break;
            case 8:
                statisticsFlow();
                break;
            case 9:
                settingsFlow();
                break;
            case 10:
                dataFlow();
                break;
            case 11:
                helpFlow();
                break;
            case 0:
                running = false;
                break;
            default:
                cout << "无效的功能编号。\n";
                break;
        }
    }

    string error;
    if (storage.saveTasks(manager, error)) {
        cout << "\n任务数据已保存。程序结束。\n";
    } else {
        cout << "\n退出时保存任务数据失败：" << error << "\n";
    }
    return 0;
}

void ConsoleUI::loadSettingsAtStartup() {
    RuleConfig config;
    ConfigLoadResult result = storage.loadConfig(config);

    if (!result.fileFound) {
        cout << result.message
             << " 将使用默认设置（紧迫度 0.60、重要程度 0.40、系统日期）。\n";
    } else {
        if (!result.message.empty()) {
            cout << result.message << "\n";
        }
        string error;
        if (!engine.setConfig(config, error)) {
            engine = RuleEngine();
            cout << "配置值无效：" << error << " 已恢复默认设置。\n";
        }
    }
}

void ConsoleUI::loadTasksAtStartup() {
    TaskLoadResult result = storage.loadTasks(manager);
    if (!result.fileFound) {
        cout << result.message << " 将以空任务列表启动。\n";
    } else if (!result.message.empty()) {
        cout << result.message << "\n";
    }
}

void ConsoleUI::printWelcome() const {
    cout << "\n============================================================\n"
         << "  高级语言程序设计 综合实验大作业\n"
         << "  01 学习任务安排系统\n"
         << "============================================================\n"
         << "  任务数据：" << storage.getTasksPath() << "\n"
         << "  配置文件：" << storage.getConfigPath() << "\n"
         << "  安排结果：data/schedule_YYYY-MM-DD.txt（按当前日期保存）\n"
         << "  操作方式：输入菜单编号执行功能，输入 0 退出。\n";
}

void ConsoleUI::printMainMenu() const {
    printDivider();
    cout << engine.describeDateMode()
         << " | 任务数量：" << manager.getCount() << "\n";
    printDivider();
    cout << " 1. 添加任务\n"
         << " 2. 查看全部任务\n"
         << " 3. 查询任务\n"
         << " 4. 修改任务\n"
         << " 5. 删除任务\n"
         << " 6. 标记完成 / 恢复未完成\n"
         << " 7. 生成今日安排\n"
         << " 8. 统计信息\n"
         << " 9. 规则与日期设置\n"
         << "10. 数据与文件\n"
         << "11. 帮助说明\n"
         << " 0. 退出\n";
    printDivider();
}

void ConsoleUI::printQueryMenu() const {
    printDivider();
    cout << "查询任务：\n"
         << " 1. 按任务编号精确查询\n"
         << " 2. 按关键字查询（任务名称或课程）\n"
         << " 3. 按课程查询\n"
         << " 4. 按截止日期范围查询\n"
         << " 5. 查询所有未完成任务（含逾期）\n"
         << " 6. 查询所有已逾期任务\n"
         << " 7. 查询已完成任务\n"
         << " 0. 返回主菜单\n";
    printDivider();
}

void ConsoleUI::printSettingsMenu() const {
    printDivider();
    cout << "规则与日期设置：\n"
         << " 1. 查看当前规则和日期\n"
         << " 2. 修改优先级权重\n"
         << " 3. 设置日期模式（系统日期 / 固定模拟日期）\n"
         << " 4. 设置固定模拟日期\n"
         << " 5. 恢复默认权重\n"
         << " 6. 手动保存配置\n"
         << " 0. 返回主菜单\n";
    printDivider();
}

void ConsoleUI::printDataMenu() const {
    printDivider();
    cout << "数据与文件：\n"
         << " 1. 手动保存任务数据\n"
         << " 2. 重新读取任务数据文件（替换当前内存中的任务）\n"
         << " 3. 重新读取配置文件\n"
         << " 4. 显示数据文件路径\n"
         << " 5. 查看今日已保存的安排\n"
         << " 0. 返回主菜单\n";
    printDivider();
}

void ConsoleUI::addTaskFlow() {
    cout << "\n=== 添加任务 ===\n";

    string name;
    if (!InputHelper::readTaskText("任务名称: ", MAX_TASK_NAME_BYTES, name)) {
        return;
    }

    string subject;
    if (!InputHelper::readTaskText("所属课程: ", MAX_SUBJECT_BYTES, subject)) {
        return;
    }

    Date deadline;
    if (!InputHelper::readDate("截止日期（YYYY-MM-DD，可输入过去日期）: ", deadline)) {
        return;
    }

    int duration = 0;
    if (!InputHelper::readInt("预计用时（分钟，1~600）: ",
                              MIN_DURATION_MINUTES,
                              MAX_DURATION_MINUTES,
                              duration)) {
        return;
    }

    int importance = 0;
    if (!InputHelper::readInt("重要程度（1~5，5 最重要）: ",
                              MIN_IMPORTANCE,
                              MAX_IMPORTANCE,
                              importance)) {
        return;
    }

    Task task(0, name, subject, deadline, duration, importance, false);
    string error;
    if (!manager.addTask(task, false, error)) {
        cout << "添加失败：" << error << "\n";
        return;
    }

    Task added = manager.getTaskAt(manager.getCount() - 1);
    cout << "添加成功，任务编号：" << added.getId() << "。\n";
    printTaskDetail(added);
    autoSaveTasks();
}

void ConsoleUI::listAllTasksFlow() {
    cout << "\n=== 全部任务 ===\n";

    vector<int> indices;
    for (int i = 0; i < manager.getCount(); ++i) {
        indices.push_back(i);
    }
    printSortedTasks(indices, "全部任务（按优先级排序）");
}

void ConsoleUI::queryFlow() {
    while (!InputHelper::isInputClosed()) {
        printQueryMenu();

        int choice = -1;
        if (!InputHelper::readInt("请选择查询方式: ", 0, 7, choice)) {
            return;
        }
        if (choice == 0) {
            return;
        }

        QueryCriteria criteria;

        if (choice == 1) {
            int id = 0;
            if (!InputHelper::readInt("请输入任务编号: ", 1, INT_MAX, id)) {
                return;
            }
            criteria.byId = true;
            criteria.id = id;
        } else if (choice == 2) {
            string line;
            if (!InputHelper::readLine("关键字（任务名称或课程）: ", line)) {
                return;
            }
            string keyword = StringUtil::trim(line);
            if (keyword.empty()) {
                cout << "关键字不能为空。\n";
                continue;
            }
            criteria.keywordEnabled = true;
            criteria.keyword = keyword;
        } else if (choice == 3) {
            string line;
            if (!InputHelper::readLine("课程名称或其中一部分: ", line)) {
                return;
            }
            string subject = StringUtil::trim(line);
            if (subject.empty()) {
                cout << "课程名称不能为空。\n";
                continue;
            }
            criteria.subjectEnabled = true;
            criteria.subject = subject;
        } else if (choice == 4) {
            Date startDate;
            Date endDate;
            if (!InputHelper::readDate("起始日期（YYYY-MM-DD）: ", startDate)) {
                return;
            }
            if (!InputHelper::readDate("结束日期（YYYY-MM-DD）: ", endDate)) {
                return;
            }
            if (startDate > endDate) {
                cout << "起始日期不能晚于结束日期。\n";
                continue;
            }
            criteria.dateRangeEnabled = true;
            criteria.startDate = startDate;
            criteria.endDate = endDate;
        } else if (choice == 5) {
            criteria.statusFilter = 1;
        } else if (choice == 6) {
            criteria.statusFilter = 3;
        } else if (choice == 7) {
            criteria.statusFilter = 2;
        }

        runQuery(criteria);
    }
}

void ConsoleUI::runQuery(const QueryCriteria& criteria) {
    vector<int> indices;
    int count = collectQueryIndices(criteria, indices);
    if (count == 0) {
        if (criteria.byId) {
            cout << "未找到编号为 " << criteria.id << " 的任务。\n";
        } else {
            cout << "没有符合条件的任务。\n";
        }
        return;
    }
    printSortedTasks(indices, "查询结果（按优先级排序）");
}

int ConsoleUI::collectQueryIndices(const QueryCriteria& criteria,
                                   vector<int>& indices) const {
    for (int i = 0; i < manager.getCount(); ++i) {
        Task task = manager.getTaskAt(i);
        if (matchesQuery(task, criteria)) {
            indices.push_back(i);
        }
    }
    return static_cast<int>(indices.size());
}

bool ConsoleUI::matchesQuery(const Task& task, const QueryCriteria& criteria) const {
    if (criteria.byId && task.getId() != criteria.id) {
        return false;
    }

    if (criteria.keywordEnabled) {
        bool nameMatch = StringUtil::containsIgnoreCase(task.getName(), criteria.keyword);
        bool subjectMatch = StringUtil::containsIgnoreCase(task.getSubject(), criteria.keyword);
        if (!nameMatch && !subjectMatch) {
            return false;
        }
    }

    if (criteria.subjectEnabled) {
        if (!StringUtil::containsIgnoreCase(task.getSubject(), criteria.subject)) {
            return false;
        }
    }

    if (criteria.dateRangeEnabled) {
        if (task.getDeadline() < criteria.startDate ||
            task.getDeadline() > criteria.endDate) {
            return false;
        }
    }

    if (criteria.statusFilter == 1) {
        if (task.isCompleted()) {
            return false;
        }
    } else if (criteria.statusFilter == 2) {
        if (!task.isCompleted()) {
            return false;
        }
    } else if (criteria.statusFilter == 3) {
        if (!task.isOverdue(engine.getToday())) {
            return false;
        }
    }

    return true;
}

void ConsoleUI::modifyTaskFlow() {
    cout << "\n=== 修改任务 ===\n";

    int id = 0;
    if (!InputHelper::readInt("请输入要修改的任务编号: ", 1, INT_MAX, id)) {
        return;
    }

    Task task;
    int index = -1;
    if (!manager.getTaskById(id, task, index)) {
        cout << "未找到编号为 " << id << " 的任务。\n";
        return;
    }

    printTaskDetail(task);

    Task updated = task;
    bool changed = false;
    bool answer = false;

    if (!InputHelper::readYesNo("是否修改任务名称？(y/n): ", false, answer)) {
        return;
    }
    if (answer) {
        string name;
        if (!InputHelper::readTaskText("新的任务名称: ", MAX_TASK_NAME_BYTES, name)) {
            return;
        }
        updated.setName(name);
        changed = true;
    }

    if (!InputHelper::readYesNo("是否修改所属课程？(y/n): ", false, answer)) {
        return;
    }
    if (answer) {
        string subject;
        if (!InputHelper::readTaskText("新的所属课程: ", MAX_SUBJECT_BYTES, subject)) {
            return;
        }
        updated.setSubject(subject);
        changed = true;
    }

    if (!InputHelper::readYesNo("是否修改截止日期？(y/n): ", false, answer)) {
        return;
    }
    if (answer) {
        Date deadline;
        if (!InputHelper::readDate("新的截止日期（YYYY-MM-DD）: ", deadline)) {
            return;
        }
        updated.setDeadline(deadline);
        changed = true;
    }

    if (!InputHelper::readYesNo("是否修改预计用时？(y/n): ", false, answer)) {
        return;
    }
    if (answer) {
        int duration = 0;
        if (!InputHelper::readInt("新的预计用时（分钟，1~600）: ",
                                  MIN_DURATION_MINUTES,
                                  MAX_DURATION_MINUTES,
                                  duration)) {
            return;
        }
        updated.setDurationMinutes(duration);
        changed = true;
    }

    if (!InputHelper::readYesNo("是否修改重要程度？(y/n): ", false, answer)) {
        return;
    }
    if (answer) {
        int importance = 0;
        if (!InputHelper::readInt("新的重要程度（1~5）: ",
                                  MIN_IMPORTANCE,
                                  MAX_IMPORTANCE,
                                  importance)) {
            return;
        }
        updated.setImportance(importance);
        changed = true;
    }

    if (!changed) {
        cout << "未做任何修改。\n";
        return;
    }

    string error;
    if (!manager.modifyTask(id, updated, error)) {
        cout << "修改失败：" << error << "\n";
        return;
    }

    Task modified;
    int modifiedIndex = -1;
    manager.getTaskById(id, modified, modifiedIndex);
    cout << "修改成功。\n";
    printTaskDetail(modified);
    autoSaveTasks();
}

void ConsoleUI::deleteTaskFlow() {
    cout << "\n=== 删除任务 ===\n";

    int id = 0;
    if (!InputHelper::readInt("请输入要删除的任务编号: ", 1, INT_MAX, id)) {
        return;
    }

    Task task;
    int index = -1;
    if (!manager.getTaskById(id, task, index)) {
        cout << "未找到编号为 " << id << " 的任务。\n";
        return;
    }

    printTaskDetail(task);

    bool confirm = false;
    if (!InputHelper::readYesNo("确认删除该任务？(y/n): ", false, confirm)) {
        return;
    }
    if (!confirm) {
        cout << "已取消删除。\n";
        return;
    }

    string error;
    if (!manager.deleteTask(id, error)) {
        cout << "删除失败：" << error << "\n";
        return;
    }
    cout << "已删除编号为 " << id << " 的任务。\n";
    autoSaveTasks();
}

void ConsoleUI::changeCompletionFlow() {
    cout << "\n=== 标记完成 / 恢复未完成 ===\n";

    int id = 0;
    if (!InputHelper::readInt("请输入任务编号: ", 1, INT_MAX, id)) {
        return;
    }

    Task task;
    int index = -1;
    if (!manager.getTaskById(id, task, index)) {
        cout << "未找到编号为 " << id << " 的任务。\n";
        return;
    }

    printTaskDetail(task);

    bool newStatus = !task.isCompleted();
    const char* prompt = task.isCompleted()
                       ? "该任务当前已完成，是否恢复为未完成？(y/n): "
                       : "该任务当前未完成，是否标记为已完成？(y/n): ";

    bool confirm = false;
    if (!InputHelper::readYesNo(prompt, false, confirm)) {
        return;
    }
    if (!confirm) {
        cout << "已取消。\n";
        return;
    }

    string error;
    if (!manager.setCompleted(id, newStatus, error)) {
        cout << "修改失败：" << error << "\n";
        return;
    }

    cout << "任务 " << id << " 已" << (newStatus ? "标记为已完成" : "恢复为未完成") << "。\n";
    autoSaveTasks();
}

void ConsoleUI::generateScheduleFlow() {
    cout << "\n=== 生成今日安排 ===\n";
    cout << engine.describeDateMode() << "\n";

    int available = 0;
    if (!InputHelper::readInt("请输入今天可用时间（分钟，0~1440）: ",
                              MIN_AVAILABLE_MINUTES,
                              MAX_AVAILABLE_MINUTES,
                              available)) {
        return;
    }

    Scheduler scheduler;
    ScheduleResult result;
    string error;
    if (!scheduler.generateTodaySchedule(manager, engine, available, result, error)) {
        cout << "生成失败：" << error << "\n";
        return;
    }

    string report = buildScheduleReport(result);
    cout << "\n" << report;

    string saveError;
    if (!storage.saveSchedule(result.date, report, saveError)) {
        cout << "安排结果保存失败：" << saveError << "\n";
    } else {
        cout << "安排结果已保存到：" << storage.getSchedulePath(result.date) << "\n";
    }
}

string ConsoleUI::buildScheduleReport(const ScheduleResult& result) const {
    ostringstream output;

    output << "学习任务安排结果\n"
           << "安排日期：" << result.date.toString() << "\n"
           << "今日可用时间：" << result.availableMinutes << " 分钟\n"
           << "已安排时间：" << result.usedMinutes << " 分钟\n"
           << "剩余时间：" << result.remainingMinutes << " 分钟\n"
           << "候选任务：" << result.candidateCount << " 个；已安排："
           << result.scheduled.size() << " 个；未安排："
           << result.unscheduled.size() << " 个\n";

    output << "\n【已安排任务（按优先级顺序）】\n";
    if (result.scheduled.empty()) {
        output << "（无）\n";
    } else {
        for (size_t i = 0; i < result.scheduled.size(); ++i) {
            Task task;
            int index = -1;
            if (manager.getTaskById(result.scheduled[i].taskId, task, index)) {
                output << (i + 1) << ". " << taskCompactText(task) << "\n";
            } else {
                output << (i + 1) << ". [任务数据缺失，编号 "
                       << result.scheduled[i].taskId << "]\n";
            }
        }
    }

    output << "\n【未安排任务及原因】\n";
    if (result.unscheduled.empty()) {
        output << "（无）\n";
    } else {
        for (size_t i = 0; i < result.unscheduled.size(); ++i) {
            Task task;
            int index = -1;
            if (manager.getTaskById(result.unscheduled[i].taskId, task, index)) {
                output << (i + 1) << ". " << taskCompactText(task) << "\n";
            } else {
                output << (i + 1) << ". [任务数据缺失，编号 "
                       << result.unscheduled[i].taskId << "]\n";
            }
            output << "   原因：" << result.unscheduled[i].reason << "\n";
        }
    }

    output << "\n【说明】\n" << result.summary << "\n";
    return output.str();
}

void ConsoleUI::showSavedSchedule() {
    cout << "\n=== 今日已保存的安排 ===\n";

    Date today = engine.getToday();
    string content;
    string error;
    if (!storage.readSchedule(today, content, error)) {
        cout << error << "\n";
        return;
    }
    if (StringUtil::trim(content).empty()) {
        cout << "今日安排结果文件为空。\n";
        return;
    }

    cout << "文件：" << storage.getSchedulePath(today) << "\n\n";
    cout << content;
}

void ConsoleUI::statisticsFlow() {
    cout << "\n=== 统计信息 ===\n";
    cout << engine.describeDateMode() << "\n";

    StatisticsResult stats = Statistics::calculate(manager, engine);

    cout << "任务总数：" << stats.totalCount << "\n"
         << "已完成：" << stats.completedCount << " 个\n"
         << "未完成：" << stats.pendingCount << " 个\n"
         << "已逾期（未完成且过期）：" << stats.overdueCount << " 个\n"
         << "今天截止：" << stats.dueTodayCount << " 个\n"
         << "3 天内到期（不含今天）：" << stats.dueSoonCount << " 个\n"
         << "完成率：" << StringUtil::formatDouble(stats.completionRate, 2) << "%\n"
         << "任务总预计用时：" << stats.totalMinutesAll << " 分钟\n"
         << "未完成任务总用时：" << stats.totalMinutesPending << " 分钟\n"
         << "高优先级（高/极高）未完成任务：" << stats.highPriorityCount << " 个\n"
         << "未完成任务平均优先级："
         << StringUtil::formatDouble(stats.averagePendingPriority, 2) << "\n";

    cout << "\n各重要程度任务数量：\n";
    for (int i = 0; i < MAX_IMPORTANCE; ++i) {
        cout << "  重要程度 " << (i + 1) << "：" << stats.importanceCounts[i] << " 个\n";
    }

    cout << "\n未完成任务优先级等级分布：\n";
    for (int level = PRIORITY_LEVEL_COUNT - 1; level >= 0; --level) {
        cout << "  " << engine.priorityLevelName(level) << "："
             << stats.priorityLevelCounts[level] << " 个\n";
    }

    cout << "\n各课程任务分布：\n";
    if (stats.subjectStats.empty()) {
        cout << "  （无）\n";
    } else {
        for (size_t i = 0; i < stats.subjectStats.size(); ++i) {
            const SubjectStat& item = stats.subjectStats[i];
            cout << "  " << item.subject << "：共 " << item.total
                 << " 个（未完成 " << item.pending
                 << "，已完成 " << item.completed << "）\n";
        }
    }

    cout << "\n" << stats.summary << "\n";
}

void ConsoleUI::showCurrentSettings() const {
    cout << "\n=== 当前规则与日期 ===\n";
    cout << engine.describeDateMode() << "\n";
    cout << engine.describePriorityRule() << "\n";
    cout << "配置文件：" << storage.getConfigPath() << "\n";
}

void ConsoleUI::changeWeightsFlow() {
    cout << "\n=== 修改优先级权重 ===\n";
    const RuleConfig& config = engine.getConfig();
    cout << "当前紧迫度权重："
         << StringUtil::formatDouble(config.urgencyWeight, 4)
         << "；当前重要程度权重："
         << StringUtil::formatDouble(config.importanceWeight, 4) << "\n";

    double urgencyWeight = 0.0;
    if (!InputHelper::readDouble(
            "输入新的紧迫度权重（0~1，重要程度权重自动为 1-该值）: ",
            0.0, 1.0, urgencyWeight)) {
        return;
    }

    double importanceWeight = 1.0 - urgencyWeight;
    string error;
    if (!engine.setWeights(urgencyWeight, importanceWeight, error)) {
        cout << "修改失败：" << error << "\n";
        return;
    }

    cout << "权重已修改：紧迫度 "
         << StringUtil::formatDouble(engine.getConfig().urgencyWeight, 4)
         << "，重要程度 "
         << StringUtil::formatDouble(engine.getConfig().importanceWeight, 4) << "。\n";
    autoSaveConfig();
}

void ConsoleUI::changeDateModeFlow() {
    cout << "\n=== 设置日期模式 ===\n";
    cout << engine.describeDateMode() << "\n";

    int mode = 0;
    if (!InputHelper::readInt("选择日期模式：1=系统当前日期，2=固定模拟日期: ",
                              1, 2, mode)) {
        return;
    }

    if (mode == 1) {
        engine.setUseSystemDate(true);
        cout << "已切换为系统当前日期：" << engine.getToday().toString() << "。\n";
    } else {
        Date date;
        if (!InputHelper::readDate("请输入固定的模拟日期（YYYY-MM-DD）: ", date)) {
            return;
        }
        string error;
        if (!engine.setFixedDate(date, error)) {
            cout << "设置失败：" << error << "\n";
            return;
        }
        engine.setUseSystemDate(false);
        cout << "已切换为固定模拟日期：" << engine.getToday().toString() << "。\n";
    }
    autoSaveConfig();
}

void ConsoleUI::setFixedDateFlow() {
    cout << "\n=== 设置固定模拟日期 ===\n";
    cout << engine.describeDateMode() << "\n";

    Date date;
    if (!InputHelper::readDate("请输入固定模拟日期（YYYY-MM-DD）: ", date)) {
        return;
    }

    string error;
    if (!engine.setFixedDate(date, error)) {
        cout << "设置失败：" << error << "\n";
        return;
    }

    cout << "固定模拟日期已设置为：" << date.toString() << "。\n";
    if (engine.isUsingSystemDate()) {
        cout << "注意：当前仍处于系统日期模式，切换到固定日期模式后该日期才会生效。\n";
    }
    autoSaveConfig();
}

void ConsoleUI::resetWeightsFlow() {
    engine.resetWeights();
    cout << "\n已恢复默认权重：紧迫度 0.60，重要程度 0.40。\n";
    autoSaveConfig();
}

void ConsoleUI::settingsFlow() {
    while (!InputHelper::isInputClosed()) {
        printSettingsMenu();

        int choice = -1;
        if (!InputHelper::readInt("请选择设置项: ", 0, 6, choice)) {
            return;
        }

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            showCurrentSettings();
        } else if (choice == 2) {
            changeWeightsFlow();
        } else if (choice == 3) {
            changeDateModeFlow();
        } else if (choice == 4) {
            setFixedDateFlow();
        } else if (choice == 5) {
            resetWeightsFlow();
        } else if (choice == 6) {
            autoSaveConfig();
        }
    }
}

void ConsoleUI::dataFlow() {
    while (!InputHelper::isInputClosed()) {
        printDataMenu();

        int choice = -1;
        if (!InputHelper::readInt("请选择数据操作: ", 0, 5, choice)) {
            return;
        }

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            autoSaveTasks();
        } else if (choice == 2) {
            bool confirm = false;
            if (!InputHelper::readYesNo(
                    "重新读取会替换当前内存中的任务数据，是否继续？(y/n): ",
                    false, confirm)) {
                return;
            }
            if (!confirm) {
                cout << "已取消。\n";
                continue;
            }

            TaskManager freshManager;
            TaskLoadResult result = storage.loadTasks(freshManager);
            if (!result.message.empty()) {
                cout << result.message << "\n";
            }

            if (result.fileFound) {
                manager = freshManager;
                cout << "已用文件内容替换当前任务列表。\n";
            } else {
                cout << "保留当前内存中的任务数据。\n";
            }
        } else if (choice == 3) {
            RuleConfig config;
            ConfigLoadResult result = storage.loadConfig(config);
            if (!result.message.empty()) {
                cout << result.message << "\n";
            }

            if (result.fileFound) {
                string error;
                if (engine.setConfig(config, error)) {
                    cout << "配置已重新加载：" << engine.describeDateMode() << "\n";
                } else {
                    cout << "配置值不合法：" << error << "，保留当前设置。\n";
                }
            } else {
                cout << "保留当前设置。\n";
            }
        } else if (choice == 4) {
            cout << "\n数据文件路径：\n"
                 << "  任务数据：" << storage.getTasksPath() << "\n"
                 << "  配置文件：" << storage.getConfigPath() << "\n"
                 << "  今日安排结果：" << storage.getSchedulePath(engine.getToday()) << "\n";
        } else if (choice == 5) {
            showSavedSchedule();
        }
    }
}

void ConsoleUI::helpFlow() {
    cout << "\n=== 帮助说明 ===\n";
    cout << "1. 任务字段\n"
         << "   编号由系统自动分配；任务名称和所属课程不能为空，也不能包含 | 字符。\n"
         << "   截止日期格式为 YYYY-MM-DD（例如 2026-12-21）；\n"
         << "   预计用时为 1~600 分钟；重要程度为 1~5；完成状态在菜单 6 中修改。\n"
         << "   同一任务名称、所属课程、截止日期都存在时，系统会拒绝重复记录。\n\n";

    cout << "2. 规则判断与优先级排序\n";
    cout << engine.describePriorityRule() << "\n\n";

    cout << "3. 今日安排的处理方式\n"
         << "   先取出所有未完成任务，按优先级排序；\n"
         << "   再按排序结果依次尝试放入今天的可用时间：\n"
         << "   能完整放入的任务安排，放不下的任务记录原因后继续尝试后面的较小任务。\n"
         << "   已安排任务的预计总用时不会超过当天可用时间；\n"
         << "   未安排的原因会区分“单项任务超过今日可用时间”“剩余时间不足”“时间已用完”等。\n\n";

    cout << "4. 数据与文件\n"
         << "   任务数据文件：" << storage.getTasksPath() << "\n"
         << "   配置文件：" << storage.getConfigPath() << "\n"
         << "   任务文件每行格式：id|name|subject|deadline|durationMinutes|importance|completed\n"
         << "   配置文件字段：urgencyWeight、importanceWeight、dateMode、fixedDate\n"
         << "   今日安排结果保存在 data/schedule_YYYY-MM-DD.txt，可在“数据与文件”菜单中查看。\n\n";

    cout << "5. 实现说明\n"
         << "   任务集合使用 vector 保存；优先级排序为手写插入排序，没有用 std::sort 代替核心算法。\n"
         << "   日期计算由 Date 类完成，闰年、月份天数和日期差值均为自行计算；\n"
         << "   两条权重之和必须为 1.0，修改后会自动保存到配置文件。\n";
}

void ConsoleUI::printTaskCompact(const Task& task) const {
    cout << taskCompactText(task) << "\n";
}

void ConsoleUI::printTaskDetail(const Task& task) const {
    cout << taskDetailText(task);
}

string ConsoleUI::statusText(const Task& task) const {
    if (task.isCompleted()) {
        return "已完成";
    }
    if (task.isOverdue(engine.getToday())) {
        return "已逾期";
    }
    return "未完成";
}

string ConsoleUI::daysLeftText(const Task& task) const {
    if (!task.getDeadline().isValid()) {
        return "日期无效";
    }

    int days = task.daysLeft(engine.getToday());
    bool completed = task.isCompleted();

    if (days < 0) {
        if (completed) {
            return "已过期 " + StringUtil::formatInt(-days) + " 天";
        }
        return "已逾期 " + StringUtil::formatInt(-days) + " 天";
    }
    if (days == 0) {
        return "今天截止";
    }
    return "还有 " + StringUtil::formatInt(days) + " 天";
}

string ConsoleUI::taskCompactText(const Task& task) const {
    PriorityResult priority = engine.evaluate(task);

    ostringstream output;
    output << "编号:" << task.getId()
           << " | 任务:" << task.getName()
           << " | 课程:" << task.getSubject()
           << " | 截止:" << task.getDeadline().toString()
           << " | " << daysLeftText(task)
           << " | 用时:" << task.getDurationMinutes() << "分钟"
           << " | 重要性:" << task.getImportance()
           << " | 优先级:" << StringUtil::formatDouble(priority.score, 2)
           << "（" << priority.levelName << "）"
           << " | 状态:" << statusText(task);
    return output.str();
}

string ConsoleUI::taskDetailText(const Task& task) const {
    PriorityResult priority = engine.evaluate(task);
    const RuleConfig& config = engine.getConfig();

    double urgencyContribution = priority.urgencyScore * config.urgencyWeight;
    double importanceContribution = priority.importanceScore * config.importanceWeight;

    ostringstream output;
    output << "  编号：" << task.getId() << "\n"
           << "  任务名称：" << task.getName() << "\n"
           << "  所属课程：" << task.getSubject() << "\n"
           << "  截止日期：" << task.getDeadline().toString()
           << "（" << daysLeftText(task) << "）\n"
           << "  预计用时：" << task.getDurationMinutes() << " 分钟\n"
           << "  重要程度：" << task.getImportance() << "\n"
           << "  完成状态：" << (task.isCompleted() ? "已完成" : "未完成") << "\n"
           << "  优先级：" << StringUtil::formatDouble(priority.score, 2)
           << "（" << priority.levelName << "）\n"
           << "  紧迫度：" << StringUtil::formatDouble(priority.urgencyScore, 0)
           << " × " << StringUtil::formatDouble(config.urgencyWeight, 2)
           << " = " << StringUtil::formatDouble(urgencyContribution, 2) << "\n"
           << "  重要性：" << StringUtil::formatDouble(priority.importanceScore, 0)
           << " × " << StringUtil::formatDouble(config.importanceWeight, 2)
           << " = " << StringUtil::formatDouble(importanceContribution, 2) << "\n"
           << "  规则建议：" << priority.advice << "\n";
    return output.str();
}

void ConsoleUI::printSortedTasks(vector<int> indices, const string& title) const {
    cout << "\n【" << title << "】共 " << indices.size() << " 条\n";
    if (indices.empty()) {
        cout << "（无）\n";
        return;
    }

    Scheduler::sortIndicesByPriority(manager, engine, indices);
    for (size_t i = 0; i < indices.size(); ++i) {
        Task task = manager.getTaskAt(indices[i]);
        printTaskCompact(task);
    }
}

void ConsoleUI::autoSaveTasks() {
    string error;
    if (storage.saveTasks(manager, error)) {
        cout << "（任务数据已保存）\n";
    } else {
        cout << "（任务数据自动保存失败：" << error << "）\n";
    }
}

void ConsoleUI::autoSaveConfig() {
    string error;
    if (storage.saveConfig(engine.getConfig(), error)) {
        cout << "（设置已保存）\n";
    } else {
        cout << "设置保存失败：" << error << "\n";
    }
}
