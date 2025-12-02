#include <iostream>
#include <vector>
#include <string>
#include <fstream>
using namespace std;

struct Task {
    string title;
    string description;
    string deadline;
    bool completed;
};

void addTask(vector<Task>& tasks) {
    Task t;
    cout << "輸入標題: ";
    getline(cin, t.title);
    cout << "輸入描述: ";
    getline(cin, t.description);
    cout << "輸入截止日期 (YYYY-MM-DD): ";
    getline(cin, t.deadline);
    t.completed = false;
    tasks.push_back(t);
}

void listTasks(const vector<Task>& tasks) {
    cout << "\n待辦事項清單:\n";
    for (size_t i = 0; i < tasks.size(); i++) {
        cout << i+1 << ". " << tasks[i].title 
             << " [截止: " << tasks[i].deadline << "] "
             << (tasks[i].completed ? "? 已完成" : "? 未完成") << endl;
    }
}

void markCompleted(vector<Task>& tasks, int index) {
    if (index > 0 && index <= tasks.size()) {
        tasks[index-1].completed = true;
        cout << "已標記完成 ?\n";
    } else {
        cout << "索引無效 ?\n";
    }
}

int main() {
    vector<Task> tasks;
    int choice;
    do {
        cout << "\n1. 新增待辦事項\n2. 顯示待辦事項\n3. 標記完成\n4. 離開\n選擇: ";
        cin >> choice;
        cin.ignore(); // 清除換行符
        if (choice == 1) addTask(tasks);
        else if (choice == 2) listTasks(tasks);
        else if (choice == 3) {
            int idx;
            cout << "輸入待辦事項編號: ";
            cin >> idx;
            markCompleted(tasks, idx);
        }
    } while (choice != 4);
    return 0;
}
