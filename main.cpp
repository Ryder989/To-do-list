#include <iostream>
#include <vector>
#include <string>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
using namespace std;

struct Task {
    int id;
    string title;
    string description;
    string deadline;
    bool completed;
};

// 顯示 ODBC 錯誤訊息
void showError(SQLSMALLINT handleType, SQLHANDLE handle) {
    SQLCHAR sqlstate[6];
    SQLCHAR message[1024];
    SQLINTEGER nativeError;
    SQLSMALLINT textLength;

    SQLRETURN ret = SQLGetDiagRecA(handleType, handle, 1, sqlstate, &nativeError,
        message, sizeof(message), &textLength);

    if (SQL_SUCCEEDED(ret)) {
        cout << "ODBC 錯誤: " << message << " (SQLSTATE: " << sqlstate << ")\n";
    }
    else {
        cout << "無法取得錯誤訊息 \n";
    }
}

// 建立 ODBC 連線（不使用 DSN）
bool connectToSQL(SQLHENV& hEnv, SQLHDBC& hDbc) {
    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
    SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (void*)SQL_OV_ODBC3, 0);
    SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);

    SQLCHAR connStr[] =
        "DRIVER={SQL Server};SERVER=**********;DATABASE=**********k;UID=**;PWD=********;";
    SQLCHAR outConnStr[1024];
    SQLSMALLINT outConnStrLen;

    SQLRETURN ret = SQLDriverConnectA(hDbc, NULL,
        connStr, SQL_NTS,
        outConnStr, sizeof(outConnStr), &outConnStrLen,
        SQL_DRIVER_COMPLETE);

    if (!SQL_SUCCEEDED(ret)) {
        showError(SQL_HANDLE_DBC, hDbc);
        return false;
    }
    return true;
}

// 從資料庫載入待辦事項
void loadTasksFromSQL(SQLHDBC hDbc, vector<Task>& tasks) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    SQLRETURN ret = SQLExecDirectA(hStmt, (SQLCHAR*)"SELECT TaskID, Title, Description, Deadline, Completed FROM Tasks", SQL_NTS);
    if (!SQL_SUCCEEDED(ret)) {
        showError(SQL_HANDLE_STMT, hStmt);
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return;
    }

    SQLINTEGER id, completed;
    SQLCHAR title[100], description[255], deadline[20];

    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        Task t;
        SQLGetData(hStmt, 1, SQL_C_LONG, &id, 0, NULL);
        SQLGetData(hStmt, 2, SQL_C_CHAR, title, sizeof(title), NULL);
        SQLGetData(hStmt, 3, SQL_C_CHAR, description, sizeof(description), NULL);
        SQLGetData(hStmt, 4, SQL_C_CHAR, deadline, sizeof(deadline), NULL);
        SQLGetData(hStmt, 5, SQL_C_LONG, &completed, 0, NULL);

        t.id = id;
        t.title = (char*)title;
        t.description = (char*)description;
        t.deadline = (char*)deadline;
        t.completed = (completed == 1);
        tasks.push_back(t);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}

// 將任務寫入 SQL Server
void insertTaskToSQL(SQLHDBC hDbc, Task& t) {
    SQLHSTMT hStmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);

    string query = "INSERT INTO Tasks (Title, Description, Deadline, Completed) VALUES (N'" +
        t.title + "', N'" + t.description + "', '" + t.deadline + "', 0)";

    SQLRETURN ret = SQLExecDirectA(hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);
    if (!SQL_SUCCEEDED(ret)) {
        showError(SQL_HANDLE_STMT, hStmt);
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}

void addTask(vector<Task>& tasks, SQLHDBC hDbc) {
    Task t;
    cin.ignore();
    cout << "輸入標題: ";
    getline(cin, t.title);
    cout << "輸入描述: ";
    getline(cin, t.description);
    cout << "輸入截止日期 (YYYY-MM-DD): ";
    getline(cin, t.deadline);
    t.completed = false;
    insertTaskToSQL(hDbc, t);
    tasks.push_back(t);
    cout << " 已新增並儲存至資料庫\n";
}

void listTasks(const vector<Task>& tasks) {
    cout << "\n 待辦事項清單:\n";
    for (const auto& t : tasks) {
        cout << t.id << ". " << t.title
            << " [截止: " << t.deadline << "] "
            << (t.completed ? " 已完成" : " 未完成") << endl;
    }
}

void markCompleted(vector<Task>& tasks, int index, SQLHDBC hDbc) {
    for (auto& t : tasks) {
        if (t.id == index) {
            t.completed = true;
            cout << " 已標記完成\n";

            SQLHSTMT hStmt;
            SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
            string query = "UPDATE Tasks SET Completed=1 WHERE TaskID=" + to_string(index);
            SQLRETURN ret = SQLExecDirectA(hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);
            if (!SQL_SUCCEEDED(ret)) {
                showError(SQL_HANDLE_STMT, hStmt);
            }
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return;
        }
    }
    cout << " 索引無效\n";
}
void deleteTask(vector<Task>& tasks, int index, SQLHDBC hDbc) {
    for (auto it = tasks.begin(); it != tasks.end(); ++it) {
        if (it->id == index) {
            tasks.erase(it);
            cout << " 已刪除待辦事項\n";
            SQLHSTMT hStmt;
            SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
            string query = "DELETE FROM Tasks WHERE TaskID=" + to_string(index);
            SQLRETURN ret = SQLExecDirectA(hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);
            if (!SQL_SUCCEEDED(ret)) {
                showError(SQL_HANDLE_STMT, hStmt);
            }
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            return;
        }
    }
    cout << " 索引無效\n";
}
int main() {
    vector<Task> tasks;
    SQLHENV hEnv;
    SQLHDBC hDbc;

    if (!connectToSQL(hEnv, hDbc)) {
        cout << " 無法連線到 SQL Server，請確認連線字串設定\n";
        return 1;
    }

    loadTasksFromSQL(hDbc, tasks);

    int choice;
    do {
        cout << "\n1. 新增待辦事項\n2. 顯示待辦事項\n3. 標記完成\n4. 離開\n5. 刪除\n選擇: ";
        cin >> choice;
        if (choice == 1) addTask(tasks, hDbc);
        else if (choice == 2) listTasks(tasks);
        else if (choice == 3) {
            int idx;
            cout << "輸入待辦事項編號(TaskID): ";
            cin >> idx;
            markCompleted(tasks, idx, hDbc);
        }
        else if (choice == 5) {
            int idx;
            cout << "輸入欲刪除事項編號(TaskID): ";
            cin >> idx;
            deleteTask(tasks, idx, hDbc);
        }
    } while (choice != 4);

    SQLDisconnect(hDbc);
    SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
    SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
    return 0;
}
