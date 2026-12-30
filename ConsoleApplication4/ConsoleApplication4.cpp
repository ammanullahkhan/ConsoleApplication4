#include <windows.h>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#include <string>
#include <vector>
using namespace std;

// ===========================
// CLASS 1: Student
// ===========================
class Student {
private:
    string name, department;
    int id, age;
    float cgpa;

public:
    Student(string n, string d, int i, int a, float c)
        : name(n), department(d), id(i), age(a), cgpa(c) {
    }

    string getName() const { return name; }
    int    getId()   const { return id; }

    string getInfo() const {
        string c = to_string(cgpa);
        c = c.substr(0, c.find('.') + 3);
        return "ID: " + to_string(id) + "  |  " + name +
            "  |  " + department +
            "  |  Age: " + to_string(age) +
            "  |  CGPA: " + c;
    }
};

// ===========================
// CLASS 2: Database
// ===========================
class Database {
private:
    vector<Student> students;

public:
    void addStudent(const Student& s) { students.push_back(s); }

    const vector<Student>& getAll() const { return students; }

    bool idExists(int id) const {
        for (const auto& s : students)
            if (s.getId() == id) return true;
        return false;
    }

    vector<Student> search(const string& q) const {
        vector<Student> result;
        for (const auto& s : students)
            if (s.getName() == q || to_string(s.getId()) == q)
                result.push_back(s);
        return result;
    }

    bool removeById(int id) {
        for (auto it = students.begin(); it != students.end(); ++it) {
            if (it->getId() == id) {
                students.erase(it);
                return true;
            }
        }
        return false;
    }
};

// ===========================
// CLASS 3: App (Window)
// ===========================
class App {
private:
    HWND hwnd;
    HWND eName, eDept, eId, eAge, eCgpa, eSearch;
    HWND list, status;
    Database db;
    vector<int> shownIds;   // student id for each row in the list

    enum { ID_ADD = 101, ID_DELETE, ID_SEARCH, ID_SHOWALL };

    // ---------- helpers ----------
    string getText(HWND h) {
        int len = GetWindowTextLengthA(h);
        vector<char> buf(len + 1, 0);
        GetWindowTextA(h, buf.data(), len + 1);
        return string(buf.data());
    }

    void setStatus(const string& msg) {
        SetWindowTextA(status, msg.c_str());
    }

    HWND makeLabel(const char* text, int x, int y, int w) {
        HWND h = CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE,
            x, y, w, 22, hwnd, NULL, NULL, NULL);
        SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
        return h;
    }

    HWND makeEdit(int x, int y, int w, bool numOnly = false) {
        DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
        if (numOnly) style |= ES_NUMBER;
        HWND h = CreateWindowA("EDIT", "", style,
            x, y, w, 24, hwnd, NULL, NULL, NULL);
        SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
        return h;
    }

    HWND makeButton(const char* text, int x, int y, int w, int id) {
        HWND h = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            x, y, w, 30, hwnd, (HMENU)(INT_PTR)id, NULL, NULL);
        SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
        return h;
    }

    void showList(const vector<Student>& items) {
        SendMessageA(list, LB_RESETCONTENT, 0, 0);
        shownIds.clear();
        for (const auto& s : items) {
            SendMessageA(list, LB_ADDSTRING, 0, (LPARAM)s.getInfo().c_str());
            shownIds.push_back(s.getId());
        }
    }

    void clearInputs() {
        SetWindowTextA(eName, "");
        SetWindowTextA(eDept, "");
        SetWindowTextA(eId, "");
        SetWindowTextA(eAge, "");
        SetWindowTextA(eCgpa, "");
    }

    // ---------- actions ----------
    void onAdd() {
        string name = getText(eName);
        string dept = getText(eDept);
        string sId = getText(eId);
        string sAge = getText(eAge);
        string sCg = getText(eCgpa);

        if (name.empty() || sId.empty() || sAge.empty() || sCg.empty()) {
            setStatus("Please fill Name, ID, Age and CGPA!");
            return;
        }

        int id = 0, age = 0;
        float cgpa = 0;
        try {
            id = stoi(sId);
            age = stoi(sAge);
            cgpa = stof(sCg);
        }
        catch (...) {
            setStatus("Invalid number entered!");
            return;
        }

        if (db.idExists(id)) { setStatus("This ID already exists!");  return; }
        if (age < 1 || age > 120) { setStatus("Age must be 1 - 120!");     return; }
        if (cgpa < 0.0f || cgpa > 4.0f) { setStatus("CGPA must be 0 - 4!");    return; }

        db.addStudent(Student(name, dept, id, age, cgpa));
        showList(db.getAll());
        clearInputs();
        setStatus("Student added successfully!");
    }

    void onDelete() {
        int row = (int)SendMessageA(list, LB_GETCURSEL, 0, 0);
        if (row == LB_ERR || row >= (int)shownIds.size()) {
            setStatus("Select a student in the list first!");
            return;
        }
        db.removeById(shownIds[row]);
        showList(db.getAll());
        setStatus("Student deleted!");
    }

    void onSearch() {
        string q = getText(eSearch);
        if (q.empty()) { setStatus("Type a name or ID to search!"); return; }
        vector<Student> found = db.search(q);
        showList(found);
        setStatus(found.empty() ? "No student found!"
            : "Found " + to_string(found.size()) + " student(s).");
    }

    void onShowAll() {
        showList(db.getAll());
        SetWindowTextA(eSearch, "");
        setStatus("Showing all students: " + to_string(db.getAll().size()));
    }

    // ---------- window procedure ----------
    LRESULT handle(HWND h, UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
        case WM_CREATE:
            createControls();
            return 0;
        case WM_COMMAND:
            if (HIWORD(w) == BN_CLICKED) {
                switch (LOWORD(w)) {
                case ID_ADD:     onAdd();     break;
                case ID_DELETE:  onDelete();  break;
                case ID_SEARCH:  onSearch();  break;
                case ID_SHOWALL: onShowAll(); break;
                }
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcA(h, msg, w, l);
    }

    static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
        App* self = (App*)GetWindowLongPtrA(h, GWLP_USERDATA);
        if (msg == WM_NCCREATE) {
            CREATESTRUCTA* cs = (CREATESTRUCTA*)l;
            self = (App*)cs->lpCreateParams;
            SetWindowLongPtrA(h, GWLP_USERDATA, (LONG_PTR)self);
            if (self) self->hwnd = h;
        }
        if (self) return self->handle(h, msg, w, l);
        return DefWindowProcA(h, msg, w, l);
    }

    void createControls() {
        makeLabel("Name:", 20, 20, 90);  eName = makeEdit(120, 18, 200);
        makeLabel("Department:", 20, 55, 90);  eDept = makeEdit(120, 53, 200);
        makeLabel("ID:", 20, 90, 90);  eId = makeEdit(120, 88, 200, true);
        makeLabel("Age:", 20, 125, 90);  eAge = makeEdit(120, 123, 200, true);
        makeLabel("CGPA (0-4):", 20, 160, 90);  eCgpa = makeEdit(120, 158, 200);

        makeButton("Add Student", 20, 200, 300, ID_ADD);

        makeLabel("Search (Name or ID):", 360, 20, 160);
        eSearch = makeEdit(360, 45, 230);
        makeButton("Search", 600, 42, 90, ID_SEARCH);
        makeButton("Show All", 700, 42, 90, ID_SHOWALL);

        list = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER |
            WS_VSCROLL | LBS_NOTIFY, 360, 85, 430, 300, hwnd, NULL, NULL, NULL);
        SendMessageA(list, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

        makeButton("Delete Selected Student", 360, 395, 430, ID_DELETE);

        status = makeLabel("Welcome! Add your first student.", 20, 450, 770);
    }

public:
    App() : hwnd(NULL), eName(NULL), eDept(NULL), eId(NULL), eAge(NULL),
        eCgpa(NULL), eSearch(NULL), list(NULL), status(NULL) {
    }

    void run() {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = GetModuleHandleA(NULL);
        wc.lpszClassName = "StudentMgmtWindow";
        wc.hCursor = LoadCursorA(NULL, MAKEINTRESOURCEA(32512));
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassA(&wc);

        hwnd = CreateWindowExA(0, "StudentMgmtWindow",
            "Student Management System",
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
            CW_USEDEFAULT, CW_USEDEFAULT, 830, 520,
            NULL, NULL, wc.hInstance, this);

        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);

        MSG msg;
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
};

// ===========================
// MAIN FUNCTION
// ===========================
int main() {
    FreeConsole();   // hide the black console window
    App app;
    app.run();
    return 0;
}