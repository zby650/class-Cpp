#include "ConsoleUI.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 让 Windows 控制台按 UTF-8 显示中文，并允许输入中文任务名、课程名。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    ConsoleUI ui;
    return ui.run();
}
