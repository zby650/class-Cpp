#include "StringUtil.h"

#include <cctype>
#include <climits>
#include <cmath>
#include <iomanip>
#include <sstream>

using namespace std;

namespace StringUtil {

string trim(const string& text) {
    size_t begin = 0;
    size_t end = text.size();

    while (begin < end && isspace(static_cast<unsigned char>(text[begin])) != 0) {
        ++begin;
    }
    while (end > begin && isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(begin, end - begin);
}

string toLowerAscii(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); ++i) {
        char ch = result[i];
        if (ch >= 'A' && ch <= 'Z') {
            result[i] = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return result;
}

bool parseInt(const string& text, int& value) {
    string content = trim(text);
    if (content.empty()) {
        return false;
    }

    istringstream input(content);
    long long parsed = 0;
    char extra = '\0';

    // 先按 long long 解析，避免 int 溢出时产生未定义行为。
    if (!(input >> parsed)) {
        return false;
    }
    if (input >> extra) {
        return false;
    }
    if (parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }

    value = static_cast<int>(parsed);
    return true;
}

bool parseDouble(const string& text, double& value) {
    string content = trim(text);
    if (content.empty()) {
        return false;
    }

    istringstream input(content);
    double parsed = 0.0;
    char extra = '\0';

    if (!(input >> parsed)) {
        return false;
    }
    if (input >> extra) {
        return false;
    }
    if (!isfinite(parsed)) {
        return false;
    }

    value = parsed;
    return true;
}

int split(const string& text, char delimiter, string fields[], int maxFields) {
    if (maxFields <= 0) {
        return 0;
    }

    int count = 0;
    string current;

    for (size_t i = 0; i < text.size(); ++i) {
        char ch = text[i];
        if (ch == delimiter) {
            if (count >= maxFields) {
                return maxFields + 1;
            }
            fields[count] = current;
            ++count;
            current.clear();
        } else {
            current += ch;
        }
    }

    if (count >= maxFields) {
        return maxFields + 1;
    }
    fields[count] = current;
    ++count;
    return count;
}

bool isBlank(const string& text) {
    return trim(text).empty();
}

bool containsIgnoreCase(const string& text, const string& keyword) {
    string lowerKeyword = toLowerAscii(keyword);
    if (lowerKeyword.empty()) {
        return true;
    }
    string lowerText = toLowerAscii(text);
    return lowerText.find(lowerKeyword) != string::npos;
}

void removeUtf8Bom(string& text) {
    if (text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }
}

string formatDouble(double value, int precision) {
    if (precision < 0) {
        precision = 0;
    }
    ostringstream output;
    output << fixed << setprecision(precision) << value;
    return output.str();
}

string formatInt(int value) {
    ostringstream output;
    output << value;
    return output.str();
}

} // namespace StringUtil
