#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const string TASK_FILE = "data/tasks.txt";
const string INPUT_FILE = "data/input.txt";
const string OUTPUT_FILE = "data/output.txt";

struct Task {
    int id;
    string course;
    string title;
    string deadline;
    int minutes;
    int importance;
    int completed;
};

string todayDate = "";
int todayNumber = 0;
bool hasToday = false;

// 去掉字符串两端的空格、制表符和回车换行。
string trim(const string& text) {
    int begin = 0;
    while (begin < (int)text.size() &&
           (text[begin] == ' ' || text[begin] == '\t' ||
            text[begin] == '\r' || text[begin] == '\n')) {
        begin++;
    }
    int end = (int)text.size() - 1;
    while (end >= begin &&
           (text[end] == ' ' || text[end] == '\t' ||
            text[end] == '\r' || text[end] == '\n')) {
        end--;
    }
    if (begin > end) {
        return "";
    }
    return text.substr(begin, end - begin + 1);
}

// 把一行按分隔符拆成多个字段，并去掉每个字段两端的空白。
vector<string> split(const string& line, char separator) {
    vector<string> parts;
    string current = "";
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == separator) {
            parts.push_back(trim(current));
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.push_back(trim(current));
    return parts;
}

// 把字符串转换成整数；要求整个字符串都是整数，例如 "60" 可以，"60a" 不行。
bool toInt(const string& text, int& value) {
    istringstream in(text);
    int result;
    char extra;
    if (!(in >> result)) {
        return false;
    }
    if (in >> extra) {
        return false;
    }
    value = result;
    return true;
}

// 去掉文件开头的 UTF-8 BOM（有些编辑器保存 UTF-8 文件时会自动加上）。
void removeBom(string& line) {
    if (line.size() >= 3 &&
        (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB &&
        (unsigned char)line[2] == 0xBF) {
        line.erase(0, 3);
    }
}

bool isLeapYear(int year) {
    if (year % 400 == 0) {
        return true;
    }
    if (year % 100 == 0) {
        return false;
    }
    return year % 4 == 0;
}

int daysInMonth(int year, int month) {
    int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    return days[month - 1];
}

// 解析 YYYY-MM-DD，年份限制在 2000 到 2100 之间。
bool parseDate(const string& text, int& year, int& month, int& day) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return false;
    }
    if (!toInt(text.substr(0, 4), year)) {
        return false;
    }
    if (!toInt(text.substr(5, 2), month)) {
        return false;
    }
    if (!toInt(text.substr(8, 2), day)) {
        return false;
    }
    if (year < 2000 || year > 2100 || month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    return true;
}

// 把日期转换成整数天，便于计算两个日期相差几天。
int dateToNumber(const string& date) {
    int year = 2000;
    int month = 1;
    int day = 1;
    if (!parseDate(date, year, month, day)) {
        return 0;
    }
    int total = 0;
    for (int y = 2000; y < year; y++) {
        total += isLeapYear(y) ? 366 : 365;
    }
    for (int m = 1; m < month; m++) {
        total += daysInMonth(year, m);
    }
    return total + day;
}

// 检查除编号以外的任务字段，返回空字符串表示检查通过。
string checkTaskData(const string& course, const string& title,
                     const string& deadline, int minutes,
                     int importance, int completed) {
    int year, month, day;
    if (course.empty()) {
        return "课程不能为空";
    }
    if (title.empty()) {
        return "任务名称不能为空";
    }
    if (!parseDate(deadline, year, month, day)) {
        return "截止日期无效，应为 2000-2100 年的 YYYY-MM-DD";
    }
    if (minutes < 1 || minutes > 1440) {
        return "预计用时应为 1 到 1440 分钟";
    }
    if (importance < 1 || importance > 5) {
        return "重要程度应为 1 到 5";
    }
    if (completed != 0 && completed != 1) {
        return "完成状态应为 0（未完成）或 1（已完成）";
    }
    return "";
}

class TaskManager {
public:
    vector<Task> tasks;
    int nextId;

    TaskManager() {
        nextId = 1;
    }

    int findIndex(int id) const {
        for (int i = 0; i < (int)tasks.size(); i++) {
            if (tasks[i].id == id) {
                return i;
            }
        }
        return -1;
    }

    // 判断是否已经有相同课程、任务名称和截止日期的任务。
    bool isDuplicate(const string& course, const string& title,
                     const string& deadline, int ignoreId) const {
        for (int i = 0; i < (int)tasks.size(); i++) {
            if (tasks[i].id == ignoreId) {
                continue;
            }
            if (tasks[i].course == course &&
                tasks[i].title == title &&
                tasks[i].deadline == deadline) {
                return true;
            }
        }
        return false;
    }

    void load(const string& fileName, ostream& out) {
        tasks.clear();
        nextId = 1;

        ifstream in(fileName.c_str());
        if (!in) {
            out << "未找到数据文件 " << fileName << "，当前任务列表为空。\n";
            return;
        }

        string line;
        int lineNumber = 0;
        int skipped = 0;

        while (getline(in, line)) {
            lineNumber++;
            if (lineNumber == 1) {
                removeBom(line);
            }
            string text = trim(line);
            if (text.empty() || text[0] == '#') {
                continue;
            }

            vector<string> parts = split(text, '|');
            if (parts.size() != 7) {
                out << "数据文件第 " << lineNumber << " 行格式错误，已跳过。\n";
                skipped++;
                continue;
            }

            int id, minutes, importance, completed;
            if (!toInt(parts[0], id) || !toInt(parts[4], minutes) ||
                !toInt(parts[5], importance) || !toInt(parts[6], completed)) {
                out << "数据文件第 " << lineNumber << " 行有非整数字段，已跳过。\n";
                skipped++;
                continue;
            }

            string error = checkTaskData(parts[1], parts[2], parts[3],
                                         minutes, importance, completed);
            if (!error.empty()) {
                out << "数据文件第 " << lineNumber << " 行无效（" << error << "），已跳过。\n";
                skipped++;
                continue;
            }
            if (id <= 0) {
                out << "数据文件第 " << lineNumber << " 行的编号必须为正整数，已跳过。\n";
                skipped++;
                continue;
            }
            if (findIndex(id) != -1) {
                out << "数据文件第 " << lineNumber << " 行编号重复，已跳过。\n";
                skipped++;
                continue;
            }
            if (isDuplicate(parts[1], parts[2], parts[3], -1)) {
                out << "数据文件第 " << lineNumber << " 行与前面的任务重复，已跳过。\n";
                skipped++;
                continue;
            }

            Task task;
            task.id = id;
            task.course = parts[1];
            task.title = parts[2];
            task.deadline = parts[3];
            task.minutes = minutes;
            task.importance = importance;
            task.completed = completed;
            tasks.push_back(task);
            if (id >= nextId) {
                nextId = id + 1;
            }
        }

        out << "数据文件读取完成：有效任务 " << tasks.size() << " 条";
        if (skipped > 0) {
            out << "，跳过 " << skipped << " 行";
        }
        out << "。\n";
        if (skipped > 0) {
            out << "提示：被跳过的数据行不会写回数据文件。\n";
        }
    }

    bool save(const string& fileName, ostream& out) {
        ofstream file(fileName.c_str());
        if (!file) {
            out << "错误：无法保存任务数据到 " << fileName << "。\n";
            return false;
        }
        file << "# id|course|title|deadline|minutes|importance|completed\n";
        for (int i = 0; i < (int)tasks.size(); i++) {
            file << tasks[i].id << "|" << tasks[i].course << "|"
                 << tasks[i].title << "|" << tasks[i].deadline << "|"
                 << tasks[i].minutes << "|" << tasks[i].importance << "|"
                 << tasks[i].completed << "\n";
        }
        file.close();
        if (!file) {
            out << "错误：保存任务数据时写入失败。\n";
            return false;
        }
        out << "任务数据已保存到 " << fileName << "，共 "
            << tasks.size() << " 条任务。\n";
        return true;
    }

    void addTask(const string& course, const string& title,
                 const string& deadline, int minutes,
                 int importance, ostream& out) {
        string error = checkTaskData(course, title, deadline, minutes, importance, 0);
        if (!error.empty()) {
            out << "添加失败：" << error << "。\n";
            return;
        }
        if (isDuplicate(course, title, deadline, -1)) {
            out << "添加失败：已经存在相同课程、任务名称和截止日期的任务。\n";
            return;
        }
        Task task;
        task.id = nextId;
        task.course = course;
        task.title = title;
        task.deadline = deadline;
        task.minutes = minutes;
        task.importance = importance;
        task.completed = 0;
        tasks.push_back(task);
        out << "添加成功：新任务编号为 " << nextId << "。\n";
        nextId++;
    }

    void modifyTask(int id, const string& course, const string& title,
                    const string& deadline, int minutes,
                    int importance, int completed, ostream& out) {
        int index = findIndex(id);
        if (index == -1) {
            out << "修改失败：未找到编号为 " << id << " 的任务。\n";
            return;
        }
        string error = checkTaskData(course, title, deadline, minutes,
                                     importance, completed);
        if (!error.empty()) {
            out << "修改失败：" << error << "。\n";
            return;
        }
        if (isDuplicate(course, title, deadline, id)) {
            out << "修改失败：修改后会和已有任务重复。\n";
            return;
        }
        tasks[index].course = course;
        tasks[index].title = title;
        tasks[index].deadline = deadline;
        tasks[index].minutes = minutes;
        tasks[index].importance = importance;
        tasks[index].completed = completed;
        out << "修改成功：任务编号 " << id << " 已更新。\n";
    }

    void deleteTask(int id, ostream& out) {
        int index = findIndex(id);
        if (index == -1) {
            out << "删除失败：未找到编号为 " << id << " 的任务。\n";
            return;
        }
        out << "删除成功：已删除任务编号 " << id << "（"
            << tasks[index].title << "）。\n";
        tasks.erase(tasks.begin() + index);
    }

    void setCompleted(int id, int completed, ostream& out) {
        if (completed != 0 && completed != 1) {
            out << "设置失败：完成状态只能是 0 或 1。\n";
            return;
        }
        int index = findIndex(id);
        if (index == -1) {
            out << "设置失败：未找到编号为 " << id << " 的任务。\n";
            return;
        }
        tasks[index].completed = completed;
        out << "设置成功：任务编号 " << id << " 已标记为"
            << (completed == 1 ? "已完成" : "未完成") << "。\n";
    }
};

int daysLeft(const Task& task) {
    return dateToNumber(task.deadline) - todayNumber;
}

// 逾期 = 3 级，3 天内到期（含今天）= 2 级，其他 = 1 级。
int priorityScore(const Task& task) {
    int left = daysLeft(task);
    int level = 1;
    if (left < 0) {
        level = 3;
    } else if (left <= 3) {
        level = 2;
    }
    return level * 100 + task.importance * 10;
}

string urgencyText(int left) {
    if (left < 0) {
        return "已逾期";
    }
    if (left <= 3) {
        return "临近截止";
    }
    return "正常";
}

// sort 使用的比较函数：优先级分高的在前；同分时依次比较截止日期、用时、编号。
bool higherPriority(const Task& a, const Task& b) {
    int scoreA = priorityScore(a);
    int scoreB = priorityScore(b);
    if (scoreA != scoreB) {
        return scoreA > scoreB;
    }
    if (a.deadline != b.deadline) {
        return a.deadline < b.deadline;
    }
    if (a.minutes != b.minutes) {
        return a.minutes < b.minutes;
    }
    return a.id < b.id;
}

void printTaskLine(ostream& out, const Task& task, bool showUrgency) {
    out << "编号 " << task.id << " | 课程 " << task.course
        << " | 任务 " << task.title << " | 截止 " << task.deadline
        << " | 预计 " << task.minutes << " 分钟 | 重要程度 " << task.importance
        << " | " << (task.completed == 1 ? "已完成" : "未完成");
    if (showUrgency && task.completed == 0 && hasToday) {
        out << " | " << urgencyText(daysLeft(task));
    }
    out << "\n";
}

void showUnfinished(ostream& out, const TaskManager& manager) {
    out << "\n===== 未完成任务 =====\n";
    int count = 0;
    int totalMinutes = 0;
    for (int i = 0; i < (int)manager.tasks.size(); i++) {
        if (manager.tasks[i].completed == 0) {
            printTaskLine(out, manager.tasks[i], true);
            count++;
            totalMinutes += manager.tasks[i].minutes;
        }
    }
    if (count == 0) {
        out << "（无）\n";
    }
    out << "共 " << count << " 项，预计用时 " << totalMinutes << " 分钟。\n";
}

void showOverdue(ostream& out, const TaskManager& manager) {
    out << "\n===== 已逾期任务 =====\n";
    int count = 0;
    int totalMinutes = 0;
    for (int i = 0; i < (int)manager.tasks.size(); i++) {
        if (manager.tasks[i].completed == 0 && daysLeft(manager.tasks[i]) < 0) {
            printTaskLine(out, manager.tasks[i], true);
            count++;
            totalMinutes += manager.tasks[i].minutes;
        }
    }
    if (count == 0) {
        out << "（无）\n";
    }
    out << "共 " << count << " 项，预计用时 " << totalMinutes << " 分钟。\n";
}

void showAll(ostream& out, const TaskManager& manager) {
    out << "\n===== 全部任务 =====\n";
    if (manager.tasks.empty()) {
        out << "（无）\n";
    }
    for (int i = 0; i < (int)manager.tasks.size(); i++) {
        printTaskLine(out, manager.tasks[i], true);
    }
    out << "共 " << manager.tasks.size() << " 项。\n";
}

void showStatistics(ostream& out, const TaskManager& manager) {
    int total = (int)manager.tasks.size();
    int completed = 0;
    int overdue = 0;
    int near = 0;
    int unfinishedMinutes = 0;

    for (int i = 0; i < (int)manager.tasks.size(); i++) {
        const Task& task = manager.tasks[i];
        if (task.completed == 1) {
            completed++;
        } else {
            int left = daysLeft(task);
            unfinishedMinutes += task.minutes;
            if (left < 0) {
                overdue++;
            } else if (left <= 3) {
                near++;
            }
        }
    }

    int unfinished = total - completed;
    int normal = unfinished - overdue - near;
    int rate = 0;
    if (total > 0) {
        rate = completed * 100 / total;
    }

    out << "\n===== 统计分析 =====\n";
    out << "统计日期：" << todayDate << "\n";
    out << "任务总数：" << total << "\n";
    out << "已完成：" << completed << "\n";
    out << "未完成：" << unfinished << "\n";
    out << "已逾期（未完成）：" << overdue << "\n";
    out << "临近截止（未完成，3 天内）：" << near << "\n";
    out << "正常（未完成）：" << normal << "\n";
    out << "未完成预计总用时：" << unfinishedMinutes << " 分钟\n";
    out << "完成率：" << rate << "%\n";
}

// 生成今日安排。任务不拆分：放得下就安排，放不下就记录原因并继续尝试后面的任务。
void makePlan(ostream& out, const TaskManager& manager, int freeMinutes) {
    out << "\n===== 今日学习安排 =====\n";
    out << "当前日期：" << todayDate << "\n";
    out << "可用时间：" << freeMinutes << " 分钟\n";
    out << "优先级规则：已逾期 3 级，3 天内到期（含今天）2 级，其他 1 级；"
        << "优先级分 = 级别 * 100 + 重要程度 * 10。\n";
    out << "同分时依次按截止日期早、用时短、编号小优先。\n";
    out << "安排方式：按优先级依次尝试，放不下就跳过并记录原因，继续尝试后面的任务。\n";

    vector<Task> unfinished;
    for (int i = 0; i < (int)manager.tasks.size(); i++) {
        if (manager.tasks[i].completed == 0) {
            unfinished.push_back(manager.tasks[i]);
        }
    }
    if (unfinished.empty()) {
        out << "当前没有未完成任务，无法生成安排。\n";
        return;
    }

    sort(unfinished.begin(), unfinished.end(), higherPriority);

    vector<Task> arranged;
    vector<Task> notArranged;
    vector<int> remainingWhenSkipped;
    int remaining = freeMinutes;

    for (int i = 0; i < (int)unfinished.size(); i++) {
        if (unfinished[i].minutes <= remaining) {
            arranged.push_back(unfinished[i]);
            remaining -= unfinished[i].minutes;
        } else {
            notArranged.push_back(unfinished[i]);
            remainingWhenSkipped.push_back(remaining);
        }
    }

    int used = freeMinutes - remaining;

    out << "\n已安排：\n";
    if (arranged.empty()) {
        out << "（无）\n";
    }
    for (int i = 0; i < (int)arranged.size(); i++) {
        const Task& task = arranged[i];
        out << (i + 1) << ". 编号 " << task.id << " | " << task.course
            << " | " << task.title << " | 截止 " << task.deadline
            << " | 用时 " << task.minutes << " 分钟 | 优先级 "
            << priorityScore(task) << "（" << urgencyText(daysLeft(task)) << "）\n";
    }

    out << "\n未安排：\n";
    if (notArranged.empty()) {
        out << "（无）\n";
    }
    for (int i = 0; i < (int)notArranged.size(); i++) {
        const Task& task = notArranged[i];
        out << (i + 1) << ". 编号 " << task.id << " | " << task.course
            << " | " << task.title << " | 截止 " << task.deadline
            << " | 用时 " << task.minutes << " 分钟 | 优先级 "
            << priorityScore(task) << "（" << urgencyText(daysLeft(task)) << "）\n";
        out << "   原因：当时剩余 " << remainingWhenSkipped[i]
            << " 分钟，不足所需 " << task.minutes << " 分钟。\n";
    }

    out << "\n已安排 " << arranged.size() << " 项，共用 " << used
        << " 分钟；未安排 " << notArranged.size() << " 项；剩余 "
        << remaining << " 分钟。\n";
}

bool needToday(ostream& out) {
    if (!hasToday) {
        out << "错误：请先用 TODAY|YYYY-MM-DD 设置当前日期。\n";
        return false;
    }
    return true;
}

void processInput(istream& in, ostream& out, TaskManager& manager) {
    string line;
    int lineNumber = 0;

    while (getline(in, line)) {
        lineNumber++;
        if (lineNumber == 1) {
            removeBom(line);
        }
        string text = trim(line);
        if (text.empty() || text[0] == '#') {
            continue;
        }

        vector<string> parts = split(text, '|');
        string command = parts[0];

        if (command == "TODAY") {
            int year, month, day;
            if (parts.size() != 2) {
                out << "第 " << lineNumber << " 行：TODAY 命令需要 2 个字段。\n";
            } else if (!parseDate(parts[1], year, month, day)) {
                out << "第 " << lineNumber << " 行：日期无效，应为 2000-2100 年的 YYYY-MM-DD。\n";
            } else {
                todayDate = parts[1];
                todayNumber = dateToNumber(parts[1]);
                hasToday = true;
                out << "当前日期已设置为 " << todayDate << "。\n";
            }
        } else if (command == "ADD") {
            int minutes, importance;
            if (parts.size() != 6) {
                out << "第 " << lineNumber << " 行：ADD 命令需要 6 个字段。\n";
            } else if (!toInt(parts[4], minutes) || !toInt(parts[5], importance)) {
                out << "第 " << lineNumber << " 行：预计用时和重要程度必须是整数。\n";
            } else {
                manager.addTask(parts[1], parts[2], parts[3], minutes, importance, out);
            }
        } else if (command == "DELETE") {
            int id;
            if (parts.size() != 2) {
                out << "第 " << lineNumber << " 行：DELETE 命令需要 2 个字段。\n";
            } else if (!toInt(parts[1], id)) {
                out << "第 " << lineNumber << " 行：任务编号必须是整数。\n";
            } else {
                manager.deleteTask(id, out);
            }
        } else if (command == "MODIFY") {
            int id, minutes, importance, completed;
            if (parts.size() != 8) {
                out << "第 " << lineNumber << " 行：MODIFY 命令需要 8 个字段。\n";
            } else if (!toInt(parts[1], id) || !toInt(parts[5], minutes) ||
                       !toInt(parts[6], importance) || !toInt(parts[7], completed)) {
                out << "第 " << lineNumber
                    << " 行：编号、预计用时、重要程度和完成状态必须是整数。\n";
            } else {
                manager.modifyTask(id, parts[2], parts[3], parts[4],
                                   minutes, importance, completed, out);
            }
        } else if (command == "DONE") {
            int id, completed;
            if (parts.size() != 3) {
                out << "第 " << lineNumber << " 行：DONE 命令需要 3 个字段。\n";
            } else if (!toInt(parts[1], id) || !toInt(parts[2], completed)) {
                out << "第 " << lineNumber << " 行：任务编号和完成状态必须是整数。\n";
            } else {
                manager.setCompleted(id, completed, out);
            }
        } else if (command == "UNFINISHED") {
            if (parts.size() != 1) {
                out << "第 " << lineNumber << " 行：UNFINISHED 命令不需要参数。\n";
            } else {
                showUnfinished(out, manager);
            }
        } else if (command == "OVERDUE") {
            if (parts.size() != 1) {
                out << "第 " << lineNumber << " 行：OVERDUE 命令不需要参数。\n";
            } else if (needToday(out)) {
                showOverdue(out, manager);
            }
        } else if (command == "ALL") {
            if (parts.size() != 1) {
                out << "第 " << lineNumber << " 行：ALL 命令不需要参数。\n";
            } else {
                showAll(out, manager);
            }
        } else if (command == "STAT") {
            if (parts.size() != 1) {
                out << "第 " << lineNumber << " 行：STAT 命令不需要参数。\n";
            } else if (needToday(out)) {
                showStatistics(out, manager);
            }
        } else if (command == "PLAN") {
            int freeMinutes;
            if (parts.size() != 2) {
                out << "第 " << lineNumber << " 行：PLAN 命令需要 2 个字段。\n";
            } else if (!toInt(parts[1], freeMinutes)) {
                out << "第 " << lineNumber << " 行：可用时间必须是整数。\n";
            } else if (freeMinutes < 0 || freeMinutes > 1440) {
                out << "第 " << lineNumber << " 行：可用时间应为 0 到 1440 分钟。\n";
            } else if (needToday(out)) {
                makePlan(out, manager, freeMinutes);
            }
        } else {
            out << "第 " << lineNumber << " 行：未知命令 " << command << "。\n";
        }
    }
}

int main() {
    ofstream out(OUTPUT_FILE.c_str());
    if (!out) {
        cerr << "无法创建输出文件 " << OUTPUT_FILE << "，请确认程序在项目根目录运行。\n";
        return 1;
    }

    out << "学习任务安排系统 运行结果\n";
    out << "==========================\n\n";

    ifstream in(INPUT_FILE.c_str());
    if (!in) {
        out << "错误：无法打开输入文件 " << INPUT_FILE << "。\n";
        return 1;
    }

    TaskManager manager;
    manager.load(TASK_FILE, out);
    processInput(in, out, manager);

    out << "\n";
    bool saved = manager.save(TASK_FILE, out);
    out << "\n程序运行结束。\n";
    if (!saved) {
        return 1;
    }
    return 0;
}
