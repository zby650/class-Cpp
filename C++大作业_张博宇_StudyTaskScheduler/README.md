# 01 学习任务安排系统

武汉大学人工智能学院《高级语言程序设计》综合实验大作业。

本项目是一个 C++ 控制台应用，用类和 `vector` 管理学习任务，完成规则判断、优先级排序、今日时间安排、查询、统计以及文本文件持久化。

设计报告已按《武汉大学人工智能学院本科生课程设计报告书写印制规范》排版。可直接查看 [报告 PDF](docs/课程设计报告_学习任务安排系统_张博宇.pdf) 或 [报告 Word](docs/课程设计报告_学习任务安排系统_张博宇.docx)；源代码见 [src/](src/)，运行数据见 [data/](data/)。

> **GitHub / 通用构建提示**：本目录可直接作为 GitHub 仓库根目录。没有 Visual Studio 也可以用 g++ 构建，见下文 [3.1 备选构建方式](#generic-build)。老师不需要特定软件：浏览器中即可阅读本 README 和报告 PDF。

- 开发环境：Windows + Visual Studio Community 2026（MSVC 14.52，平台工具集 v145）
- 工程标准：C++17
- 依赖：只使用 C++ 标准库，无第三方库；Windows 控制台代码由 `src/main.cpp` 的 `_WIN32` 条件编译隔离
- 源代码规模：`src` 目录下 11 个 `.h` 和 11 个 `.cpp`，共 3621 行（其中 `.cpp` 2961 行；去除空行和纯注释行后约 2931 行），满足 1500+ 行的要求。

## 1. 已实现功能

| 题目要求 | 实现情况 |
|---|---|
| 录入、修改、删除任务 | 主菜单 1、4、5 |
| 记录课程、截止日期、预计用时、重要程度、完成状态 | `Task` 类的字段，新增时默认未完成，菜单 6 可标记完成/恢复 |
| 查询未完成和已逾期任务 | 主菜单 3 → 5 / 6；另支持按编号、关键字、课程、截止日期范围、已完成查询 |
| 输入当天可用时间，生成任务清单 | 主菜单 7，输入 0～1440 分钟 |
| 保存安排结果 | 自动保存到 `data/schedule_YYYY-MM-DD.txt`，主菜单 10 → 5 可查看 |
| 规则判断与优先级排序 | `RuleEngine` + `Scheduler`，排序为手写插入排序 |
| 时间不够时给出未安排任务及原因 | 安排结果中逐项给出原因 |
| 数据保存到文件，重新运行后读取 | 启动自动读取，修改后自动保存，退出时再次保存 |
| 空数据、输入错误、重复记录、文件不存在 | 均有提示或跳过处理，详见下文 |
| 统计 | 主菜单 8，统计任务、完成率、用时、重要性、优先级、课程分布 |
| 菜单交互与算法分离 | `ConsoleUI`、`TaskManager`、`RuleEngine`、`Scheduler`、`Statistics`、`Storage` 分工明确 |
| 类和 `vector`、排序、日期处理、文件读写 | `vector<Task>`、手写插入排序、`Date` 类、`ifstream/ofstream` |

## 2. 目录结构

```text
StudyTaskScheduler/
├─ StudyTaskScheduler.sln          // Visual Studio 解决方案
├─ StudyTaskScheduler.vcxproj      // 主程序工程
├─ README.md
├─ src/                            // 程序源代码
│  ├─ Common.h
│  ├─ Date.h / Date.cpp            // 日期校验、解析、比较、天数差
│  ├─ Task.h / Task.cpp            // 任务数据与序列化
│  ├─ TaskManager.h / .cpp         // vector<Task>、增删改查、重复校验
│  ├─ RuleEngine.h / .cpp          // 紧迫度、重要性、优先级、等级、规则说明
│  ├─ Scheduler.h / .cpp           // 手写插入排序、今日安排及未安排原因
│  ├─ Statistics.h / .cpp          // 统计汇总
│  ├─ Storage.h / .cpp             // 任务、配置、安排结果的文本读写
│  ├─ StringUtil.h / .cpp          // 字符串裁剪、整数/小数解析、拆分
│  ├─ InputHelper.h / .cpp         // 控制台整行读取和输入校验
│  ├─ ConsoleUI.h / .cpp           // 菜单和交互流程
│  └─ main.cpp                     // 程序入口（设置 UTF-8 控制台代码页）
├─ data/
│  ├─ tasks.txt                    // 示例任务数据（21 条）
│  ├─ config.txt                   // 默认规则和固定演示日期
│  └─ schedule_2026-12-21.txt      // 示例安排结果
├─ tests/                          // 测试案例和配置
│  ├─ tasks_normal.txt
│  ├─ config_normal.txt
│  ├─ tasks_demo.txt
│  ├─ config_system_date.txt
│  ├─ tasks_error.txt
│  ├─ tasks_empty.txt
│  ├─ tasks_greedy_case.txt
│  └─ config_invalid_weights.txt
└─ docs/
   └─ 课程设计报告_学习任务安排系统_张博宇.docx / .pdf
```

## 3. 编译与运行

<a id="generic-build"></a>

### 3.1 备选构建方式（g++，不依赖 Visual Studio）

项目源码只使用标准 C++；Windows 特有的控制台代码页设置只在 `src/main.cpp` 的 `_WIN32` 条件编译块中。

如果使用 Dev-C++、Code::Blocks 等其他 IDE，可以新建控制台工程：应用工程加入 `src` 下全部 `.cpp`，并把 `src` 加入头文件搜索路径。

**直接用 g++（Windows PowerShell 示例）**

在项目根目录执行：

```powershell
$src = Get-ChildItem src\*.cpp | ForEach-Object FullName
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Isrc $src -o StudyTaskScheduler.exe
.\StudyTaskScheduler.exe
```

Linux/macOS 可以用同样的源文件列表；应用示例：

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Isrc src/*.cpp -o StudyTaskScheduler
./StudyTaskScheduler
```

如果本机编译器较旧，把命令中的 `-std=c++17` 改为 `-std=c++11` 也能编译。

程序按相对路径读取 `data/`，因此无论用哪种方式，**运行时工作目录都应为项目根目录**（Visual Studio 的调试工作目录已设好）。应用源代码本身不依赖 Windows。

项目的开发和正式运行环境为 Windows + Visual Studio 2026；Linux/macOS 的 g++ 构建命令仅作为备选方式提供；源码除 `src/main.cpp` 中的 `_WIN32` 分支外只使用标准 C++。

### 3.2 Visual Studio 2026

1. **先把提交包完整解压到一个普通文件夹，不要在压缩包里直接双击解决方案。**
2. 启动 Visual Studio 2026，选择“打开项目或解决方案”，打开 `StudyTaskScheduler.sln`。
3. 选择 `Debug` 或 `Release`，平台选择 `x64`。
4. 在“解决方案资源管理器”中右键 `StudyTaskScheduler`，选择“设为启动项目”。
5. 按 `F5` 或 `Ctrl+F5` 运行。
6. 工程的调试工作目录已设置为项目根目录，因此程序可以按相对路径找到 `data/tasks.txt` 和 `data/config.txt`。如果直接运行生成的 exe，也必须把工作目录设为项目根目录。

主程序输出路径：

```text
build/x64/Debug/StudyTaskScheduler.exe
build/x64/Release/StudyTaskScheduler.exe
```

### 3.3 其他 Visual Studio 版本

工程文件按本机 Visual Studio 2026（平台工具集 v145，Windows SDK 10.0.26100.0）配置。若用其他版本打开，可在项目属性中把平台工具集和 Windows SDK 改为本机已安装版本；除 Windows 控制台 UTF-8 代码页设置外，程序使用 C++11/17 标准库。若不想调整平台工具集，可以直接使用 3.1 节的 g++ 方式。

### 3.4 无法打开解决方案时的排查

1. 确认文件已经解压，不是在 ZIP 压缩包窗口中直接双击。
2. 不要只依赖文件关联：先启动 Visual Studio 2026，再用“文件 → 打开 → 项目/解决方案”选择 `StudyTaskScheduler.sln`。
3. 如果 `.sln` 仍打不开，尝试 `StudyTaskScheduler.vcxproj`。
4. 如果 Visual Studio 提示平台工具集或 SDK 不匹配，在项目属性中改成本机已安装的平台工具集（本机为 v145）和 Windows SDK；或者接受 Visual Studio 的重定向提示。
5. 如果仍然失败，请把 Visual Studio 的具体报错文字或截图发出来，以便进一步定位。

## 4. 主要规则

输入当天可用时间后，程序先收集未完成任务，按优先级从高到低排序，再依次尝试放入当天可用时间。

### 4.1 紧迫度

| 截止情况 | 紧迫度 |
|---|---:|
| 已逾期 | 100 |
| 今天截止 | 90 |
| 剩余 1～2 天 | 80 |
| 剩余 3～5 天 | 65 |
| 剩余 6～10 天 | 50 |
| 剩余 11～20 天 | 30 |
| 剩余 20 天以上 | 15 |

### 4.2 重要性和优先级

- 重要性得分 = 重要程度 × 20（1～5 分对应 20～100 分）
- 优先级 = 紧迫度 × 0.60 + 重要性 × 0.40
- 权重可以在“规则与日期设置”中修改，两项之和必须为 1.0

| 优先级分数 | 等级 |
|---|---:|
| ≥ 85 | 极高 |
| ≥ 65 | 高 |
| ≥ 45 | 中 |
| ≥ 25 | 低 |
| < 25 | 很低 |

### 4.3 排序与安排

排序规则依次为：

1. 优先级降序；
2. 剩余天数升序；
3. 重要程度降序；
4. 预计用时升序；
5. 任务编号升序。

安排时，如果当前任务预计用时不超过剩余可用时间，就把它加入今日清单并扣除时间；否则记录未安排原因，然后继续尝试后面的较小任务。已安排任务的总用时一定不超过输入的当天可用时间。

## 5. 数据文件格式

### 5.1 `data/tasks.txt`

每行一条任务，字段用 `|` 分隔：

```text
id|name|subject|deadline|durationMinutes|importance|completed
```

| 字段 | 含义 | 约束 |
|---|---|---|
| `id` | 任务编号 | 正整数，自动分配 |
| `name` | 任务名称 | 非空，不能含 `|`，最长 120 字节 |
| `subject` | 所属课程 | 非空，不能含 `|`，最长 80 字节 |
| `deadline` | 截止日期 | `YYYY-MM-DD`，必须是真实日期 |
| `durationMinutes` | 预计用时 | 1～600 分钟 |
| `importance` | 重要程度 | 1～5 |
| `completed` | 完成状态 | 0 = 未完成，1 = 已完成 |

说明：

- 以 `#` 开头的行和空行会被跳过；
- 重复记录判定：任务名称、所属课程、截止日期都相同（英文忽略大小写）即视为重复；
- 从文件读取时，坏行、重复编号、重复记录会跳过并提示数量及前几条错误信息；
- 修改任务、删除任务、标记完成/恢复未完成后会自动保存。

### 5.2 `data/config.txt`

```text
urgencyWeight=0.600000
importanceWeight=0.400000
dateMode=fixed
fixedDate=2026-12-21
```

- 两项权重都必须在 0～1，且和为 1.0；
- `dateMode=system` 使用系统当前日期；`dateMode=fixed` 使用 `fixedDate`；
- 示例数据默认固定到 2026-12-21，方便稳定演示和测试；可在菜单 9 → 3 切回系统日期。

### 5.3 安排结果

安排结果保存为 `data/schedule_YYYY-MM-DD.txt`，内容包括安排日期、可用时间、已用/剩余时间、已安排任务、未安排任务及原因和摘要。同一天重复生成会覆盖该日期对应的结果文件。

## 6. 测试数据

测试以实际运行程序和检查不同数据文件的结果为主，不依赖额外测试框架；主要测试结果见课程设计报告第 5 章。

| 文件 | 用途 |
|---|---|
| `data/tasks.txt` | 正常示例数据，21 条，含逾期、同日截止、单项过长、已完成等任务 |
| `tests/tasks_normal.txt` | 测试使用的正常数据，与初始示例数据一致 |
| `tests/config_normal.txt` | 测试使用的默认配置 |
| `tests/tasks_demo.txt` | 验收演示数据，建议输入 60 分钟，覆盖全部关键场景 |
| `tests/tasks_error.txt` | 坏行、重复编号、重复任务、非法字段 |
| `tests/tasks_empty.txt` | 空任务文件 |
| `tests/tasks_greedy_case.txt` | 贪心算法非最优案例 |
| `tests/config_invalid_weights.txt` | 非法权重配置 |
| `tests/config_system_date.txt` | 使用系统日期的合法配置 |

## 7. 运行演示建议

下面的流程可用于运行检查。最简单的演示顺序：

1. 启动程序：当前日期、已加载任务数、文件路径会显示在顶部。
2. 输入 `2` 查看全部任务（按优先级排序）。
3. 输入 `3` → `5` 查询未完成任务；输入 `3` → `6` 查询已逾期任务；再输入 `0` 返回。
4. 输入 `7`，输入 `120`：查看已安排清单、未安排任务及原因、总用时是否超过可用时间。
5. 输入 `10` → `5`，查看刚才保存的今日安排。
6. 输入 `1` 添加任务，退出后重新启动，确认数据自动保存并重新读取。
7. 输入 `9` 查看规则和日期设置；可切换系统日期或修改权重。

如果需要使用演示数据，可先备份 `data/`，再把 `tests/tasks_demo.txt` 复制为 `data/tasks.txt`，按上表说明操作。

## 8. 已知问题与改进方向

- **贪心不是全局最优**：按优先级依次安排时，一个长的高优先级任务可能占掉大部分时间，使两个较短任务都无法安排；测试数据 `tasks_greedy_case.txt` 给出了可用 60 分钟、只安排 50 分钟任务 A（优先级 100）而不安排 B+C（优先级合计 168）的例子。可选拓展可加入按总优先级最大的 0/1 背包算法做对比。
- **任务不可拆分**：只按整条任务安排，没有“完成一部分”的记录；单项任务超过当天可用时间时只能整条不安排。
- **没有实现可选的任务先后依赖**：当前安排不检查前置任务。
- **仅生成当天清单**：不自动生成后续多天计划。
- **数据保存方式简单**：文本文件直接覆盖保存，没有自动备份、并发写入保护或撤销功能。
- **默认固定日期**：为便于演示，示例配置固定到 2026-12-21；需要真实日期时可切换为系统日期。
- **控制台界面**：没有图形界面（符合题目“控制台菜单即可”的要求）。
- **可选拓展未全部实现**：任务依赖、与 0/1 背包算法的自动对比未作为主程序功能加入，只在报告中分析。

## 9. 开发说明与工具使用

代码、测试数据和报告初稿在编写过程中使用了大语言模型助手（DeepSeek）辅助；所有程序均在本机使用 Visual Studio 2026/MSVC 实际编译并运行。报告 2.2.3 节说明了工具使用与数据来源。提交前请本人核对报告封面信息和全部内容。

## 10. 提交材料对应

| 提交材料 | 对应位置 |
|---|---|
| 源代码与完整工程 | `StudyTaskScheduler.sln`、`StudyTaskScheduler.vcxproj`、`src/` |
| 数据文件与测试数据 | `data/`、`tests/` |
| 课程设计报告 | `docs/课程设计报告_学习任务安排系统_张博宇.docx`、`docs/课程设计报告_学习任务安排系统_张博宇.pdf` |
| 编译运行说明 | 本文件 `README.md` |

提交包中不包含 `build/` 编译中间文件、生成的 exe 和 Visual Studio 本地缓存 `.vs/`；在 Visual Studio 中重新生成即可。若提交平台要求单个压缩包，将本项目根目录压缩后上传。
