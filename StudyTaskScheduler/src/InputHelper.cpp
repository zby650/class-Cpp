#include "InputHelper.h"

#include <iostream>

#include "StringUtil.h"

using namespace std;

namespace {

bool g_inputClosed = false;

} // namespace

namespace InputHelper {

bool readLine(const string& prompt, string& out) {
    if (g_inputClosed) {
        return false;
    }

    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        g_inputClosed = true;
        return false;
    }

    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    out = line;
    return true;
}

bool isInputClosed() {
    return g_inputClosed;
}

bool readInt(const string& prompt, int minValue, int maxValue, int& out) {
    while (!g_inputClosed) {
        string line;
        if (!readLine(prompt, line)) {
            return false;
        }

        int value = 0;
        if (!StringUtil::parseInt(line, value)) {
            cout << "输入无效：请输入 " << minValue << "～" << maxValue
                 << " 之间的整数。\n";
            continue;
        }
        if (value < minValue || value > maxValue) {
            cout << "输入超出范围：请输入 " << minValue << "～" << maxValue
                 << " 之间的整数。\n";
            continue;
        }

        out = value;
        return true;
    }
    return false;
}

bool readDouble(const string& prompt, double minValue, double maxValue, double& out) {
    while (!g_inputClosed) {
        string line;
        if (!readLine(prompt, line)) {
            return false;
        }

        double value = 0.0;
        if (!StringUtil::parseDouble(line, value)) {
            cout << "输入无效：请输入 " << minValue << "～" << maxValue
                 << " 之间的小数。\n";
            continue;
        }
        if (value < minValue || value > maxValue) {
            cout << "输入超出范围：请输入 " << minValue << "～" << maxValue
                 << " 之间的小数。\n";
            continue;
        }

        out = value;
        return true;
    }
    return false;
}

bool readYesNo(const string& prompt, bool defaultAnswer, bool& out) {
    while (!g_inputClosed) {
        string line;
        if (!readLine(prompt, line)) {
            return false;
        }

        string answer = StringUtil::toLowerAscii(StringUtil::trim(line));
        if (answer.empty()) {
            out = defaultAnswer;
            return true;
        }
        if (answer == "y" || answer == "yes" || answer == "是") {
            out = true;
            return true;
        }
        if (answer == "n" || answer == "no" || answer == "否") {
            out = false;
            return true;
        }

        cout << "请输入 y 或 n。\n";
    }
    return false;
}

bool readDate(const string& prompt, Date& out) {
    while (!g_inputClosed) {
        string line;
        if (!readLine(prompt, line)) {
            return false;
        }

        Date parsed;
        if (!Date::parse(line, parsed)) {
            cout << "日期无效：请输入真实存在的日期，格式如 2026-12-21。\n";
            continue;
        }

        out = parsed;
        return true;
    }
    return false;
}

bool readTaskText(const string& prompt, int maxBytes, string& out) {
    while (!g_inputClosed) {
        string line;
        if (!readLine(prompt, line)) {
            return false;
        }

        string content = StringUtil::trim(line);
        if (content.empty()) {
            cout << "输入不能为空，请重新输入。\n";
            continue;
        }
        if (static_cast<int>(content.size()) > maxBytes) {
            cout << "内容过长：最多 " << maxBytes
                 << " 字节（一个中文字符通常约 3 字节）。\n";
            continue;
        }
        if (content.find(TASK_FIELD_SEPARATOR) != string::npos) {
            cout << "内容不能包含字符 |，请重新输入。\n";
            continue;
        }

        out = content;
        return true;
    }
    return false;
}

} // namespace InputHelper
