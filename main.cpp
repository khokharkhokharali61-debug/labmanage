/*
========================================================================
   UNIVERSITY LIBRARY MANAGEMENT SYSTEM
   Language  : C++ (Standard C++17)
   Compiler  : g++ / MinGW (Dev-C++ compatible)
   Author    : [Your Name]
   Course    : CS-2xx  Object-Oriented Programming  |  Semester 2
========================================================================
   OOP Concepts Demonstrated:
     - Classes & Objects
     - Inheritance  (Student -> Person,  Admin -> Person)
     - Polymorphism (virtual displayInfo())
     - Constructors & Destructors
     - File Handling (ifstream / ofstream)
     - Vectors
     - Encapsulation (private data + getters/setters)
========================================================================
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <ctime>
#include <limits>
#include <cstdlib>  // system()

using namespace std;

// ======================================================================
//  SECTION 1 :  ANSI COLOR CODES  (console beautification)
// ======================================================================
#define RST  "\033[0m"
#define BLD  "\033[1m"
#define RED  "\033[31m"
#define GRN  "\033[32m"
#define YLW  "\033[33m"
#define BLU  "\033[34m"
#define MAG  "\033[35m"
#define CYN  "\033[36m"

// ======================================================================
//  SECTION 2 :  GLOBAL CONSTANTS  &  FILE NAMES
// ======================================================================
const string BOOKS_FILE     = "books.txt";
const string STUDENTS_FILE  = "students.txt";
const string ISSUED_FILE    = "issued.txt";
const string ADMIN_FILE     = "admin.txt";

const int    FINE_PER_DAY   = 5;   // PKR 5 per day overdue
const int    LOAN_DAYS      = 14;  // 14-day free loan period
const int    MAX_BORROW     = 3;   // max books per student

// ======================================================================
//  SECTION 3 :  UTILITY FUNCTIONS  (date, input, display helpers)
// ======================================================================

// Returns today's date as "YYYY-MM-DD"
string todayStr() {
    time_t now = time(nullptr);
    char buf[12];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&now));
    return string(buf);
}

// Adds 'days' to a "YYYY-MM-DD" string; returns new date string
string addDays(const string& date, int days) {
    struct tm t = {};
    sscanf(date.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
    t.tm_year -= 1900; t.tm_mon -= 1; t.tm_isdst = -1;
    time_t raw = mktime(&t) + (time_t)days * 86400;
    char buf[12];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&raw));
    return string(buf);
}

// Returns positive int if date2 is later than date1 (i.e. overdue days)
int daysBetween(const string& date1, const string& date2) {
    auto parse = [](const string& d) -> time_t {
        struct tm t = {};
        sscanf(d.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
        t.tm_year -= 1900; t.tm_mon -= 1; t.tm_isdst = -1;
        return mktime(&t);
    };
    return (int)(difftime(parse(date2), parse(date1)) / 86400.0);
}

// Print a full-width horizontal line
void hLine(char ch = '-', int w = 72) {
    cout << CYN;
    for (int i = 0; i < w; i++) cout << ch;
    cout << RST << "\n";
}

// Print a centered title inside a bordered box
void printTitle(const string& title) {
    hLine('=');
    int pad = (70 - (int)title.size()) / 2;
    cout << BLD << BLU << "=" << string(pad, ' ') << title
         << string(70 - pad - (int)title.size(), ' ') << "=" << RST << "\n";
    hLine('=');
}

// Clear the console (works on Linux, macOS, Windows)
void cls() {
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[H\033[J\033[3J";
#endif
}

// Pause until user presses Enter
void pause() {
    cout << CYN << "\n  Press Enter to continue..." << RST;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    // Absorb a second newline if needed
    if (cin.peek() == '\n') cin.ignore();
}

// Read a non-empty string from stdin
string readStr(const string& prompt, bool allowEmpty = false) {
    string val;
    while (true) {
        cout << BLD << "  " << prompt << RST;
        getline(cin, val);
        // trim
        size_t s = val.find_first_not_of(" \t");
        size_t e = val.find_last_not_of(" \t");
        val = (s == string::npos) ? "" : val.substr(s, e - s + 1);
        if (!val.empty() || allowEmpty) return val;
        cout << RED << "  [!] Input cannot be empty.\n" << RST;
    }
}

// Read an integer in [lo, hi]
int readInt(const string& prompt, int lo = 0, int hi = 999999) {
    int val;
    while (true) {
        cout << BLD << "  " << prompt << RST;
        if (cin >> val && val >= lo && val <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return val;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << RED << "  [!] Enter a number between "
             << lo << " and " << hi << ".\n" << RST;
    }
}

// Yes/No confirmation
bool confirm(const string& msg) {
    cout << YLW << "  " << msg << " (y/n): " << RST;
    string a; getline(cin, a);
    return (!a.empty() && (a[0]=='y'||a[0]=='Y'));
}

// Print colored status tags
void ok(const string& m)   { cout << GRN << "  [OK]  " << m << RST << "\n"; }
void err(const string& m)  { cout << RED << "  [ERR] " << m << RST << "\n"; }
void info(const string& m) { cout << CYN << "  [i]   " << m << RST << "\n"; }
void warn(const string& m) { cout << YLW << "  [!]   " << m << RST << "\n"; }

// ======================================================================
//  SECTION 4 :  BASE CLASS  —  Person
//               Demonstrates ABSTRACTION and serves as the base for
//               inheritance by Admin and Student.
// ======================================================================
class Person {
protected:
    int    id;
    string name;
    string email;
    string phone;

public:
    // Default constructor
    Person() : id(0) {}

    // Parameterized constructor
    Person(int id, const string& name, const string& email, const string& phone)
        : id(id), name(name), email(email), phone(phone) {}

    // Virtual destructor — good practice for base classes
    virtual ~Person() {}

    // Getters (Encapsulation)
    int    getID()    const { return id; }
    string getName()  const { return name; }
    string getEmail() const { return email; }
    string getPhone() const { return phone; }

    // Setters
    void setName(const string& v)  { name = v; }
    void setEmail(const string& v) { email = v; }
    void setPhone(const string& v) { phone = v; }

    // Pure virtual — forces derived classes to implement this
    virtual void displayInfo() const = 0;
};

// ======================================================================
//  SECTION 5 :  CLASS  Book
//               Encapsulates all book data and behaviour.
// ======================================================================
class Book {
private:
    int    bookID;
    string isbn;
    string title;
    string author;
    string publisher;
    string category;
    int    year;
    int    totalCopies;
    int    availCopies;
    string shelfNo;

public:
    // --- Constructors ---
    Book() : bookID(0), year(0), totalCopies(0), availCopies(0) {}

    Book(int id, const string& isbn, const string& title,
         const string& author, const string& publisher,
         const string& category, int year, int qty, const string& shelf)
        : bookID(id), isbn(isbn), title(title), author(author),
          publisher(publisher), category(category), year(year),
          totalCopies(qty), availCopies(qty), shelfNo(shelf) {}

    // --- Destructor ---
    ~Book() {}

    // --- Getters ---
    int    getID()          const { return bookID; }
    string getISBN()        const { return isbn; }
    string getTitle()       const { return title; }
    string getAuthor()      const { return author; }
    string getPublisher()   const { return publisher; }
    string getCategory()    const { return category; }
    int    getYear()        const { return year; }
    int    getTotalCopies() const { return totalCopies; }
    int    getAvailCopies() const { return availCopies; }
    string getShelf()       const { return shelfNo; }
    bool   isAvailable()    const { return availCopies > 0; }

    // --- Setters ---
    void setISBN(const string& v)      { isbn = v; }
    void setTitle(const string& v)     { title = v; }
    void setAuthor(const string& v)    { author = v; }
    void setPublisher(const string& v) { publisher = v; }
    void setCategory(const string& v)  { category = v; }
    void setYear(int v)                { year = v; }
    void setTotalCopies(int v)         { totalCopies = v; }
    void setAvailCopies(int v)         { availCopies = v; }
    void setShelf(const string& v)     { shelfNo = v; }

    // Decrease available count when issuing
    bool borrow() {
        if (availCopies <= 0) return false;
        availCopies--;
        return true;
    }

    // Increase available count on return
    void returnBook() {
        if (availCopies < totalCopies) availCopies++;
    }

    // Display a detailed single-book record
    void display() const {
        hLine();
        cout << "  " << BLD << "Book ID   : " << RST << bookID      << "\n"
             << "  " << BLD << "ISBN      : " << RST << isbn         << "\n"
             << "  " << BLD << "Title     : " << RST << title        << "\n"
             << "  " << BLD << "Author    : " << RST << author       << "\n"
             << "  " << BLD << "Publisher : " << RST << publisher    << "\n"
             << "  " << BLD << "Category  : " << RST << category     << "\n"
             << "  " << BLD << "Year      : " << RST << year         << "\n"
             << "  " << BLD << "Copies    : " << RST
             << availCopies << " / " << totalCopies  << "\n"
             << "  " << BLD << "Shelf     : " << RST << shelfNo      << "\n"
             << "  " << BLD << "Status    : " << RST
             << (isAvailable() ? GRN "Available" RST : RED "Unavailable" RST) << "\n";
    }

    // One-line summary for tables
    void displayRow() const {
        string avail = to_string(availCopies) + "/" + to_string(totalCopies);
        string status = isAvailable() ? (GRN "Available" RST) : (RED "Unavail  " RST);
        cout << " " << left
             << setw(5)  << bookID
             << setw(30) << title.substr(0, 28)
             << setw(20) << author.substr(0, 18)
             << setw(14) << category
             << setw(7)  << avail
             << status   << "\n";
    }

    // Serialize to pipe-delimited string for file storage
    string serialize() const {
        return to_string(bookID)    + "|" + isbn      + "|" + title    + "|"
             + author               + "|" + publisher + "|" + category + "|"
             + to_string(year)      + "|" + to_string(totalCopies)
             + "|" + to_string(availCopies) + "|" + shelfNo;
    }

    // Deserialize from pipe-delimited string
    bool deserialize(const string& line) {
        if (line.empty()) return false;
        istringstream ss(line);
        string tok;
        vector<string> f;
        while (getline(ss, tok, '|')) f.push_back(tok);
        if (f.size() < 10) return false;
        try {
            bookID     = stoi(f[0]); isbn       = f[1]; title   = f[2];
            author     = f[3];       publisher  = f[4]; category= f[5];
            year       = stoi(f[6]); totalCopies= stoi(f[7]);
            availCopies= stoi(f[8]); shelfNo    = f[9];
        } catch (...) { return false; }
        return true;
    }
};

// ======================================================================
//  SECTION 6 :  CLASS  Student  — inherits from Person
//               Demonstrates INHERITANCE and POLYMORPHISM
// ======================================================================
class Student : public Person {
private:
    string department;
    string semester;
    string regDate;
    int    borrowedCount;
    int    totalFinesPaid;

public:
    static const int MAX_BORROW = 3;

    // --- Constructors ---
    Student() : Person(), borrowedCount(0), totalFinesPaid(0) {}

    Student(int id, const string& name, const string& email,
            const string& phone, const string& dept, const string& sem)
        : Person(id, name, email, phone),
          department(dept), semester(sem),
          regDate(todayStr()), borrowedCount(0), totalFinesPaid(0) {}

    // --- Destructor ---
    ~Student() {}

    // --- Getters ---
    string getDept()         const { return department; }
    string getSemester()     const { return semester; }
    string getRegDate()      const { return regDate; }
    int    getBorrowedCount()const { return borrowedCount; }
    int    getTotalFines()   const { return totalFinesPaid; }
    bool   canBorrow()       const { return borrowedCount < MAX_BORROW; }

    // --- Setters ---
    void setDept(const string& v)     { department = v; }
    void setSemester(const string& v) { semester   = v; }
    void setRegDate(const string& v)  { regDate    = v; }
    void incBorrowed()  { borrowedCount++; }
    void decBorrowed()  { if (borrowedCount > 0) borrowedCount--; }
    void addFine(int f) { totalFinesPaid += f; }

    // --- Polymorphic display (overrides Person::displayInfo) ---
    void displayInfo() const override {
        hLine();
        cout << "  " << BLD << "Student ID  : " << RST << id           << "\n"
             << "  " << BLD << "Name        : " << RST << name         << "\n"
             << "  " << BLD << "Email       : " << RST << email        << "\n"
             << "  " << BLD << "Phone       : " << RST << phone        << "\n"
             << "  " << BLD << "Department  : " << RST << department   << "\n"
             << "  " << BLD << "Semester    : " << RST << semester     << "\n"
             << "  " << BLD << "Registered  : " << RST << regDate      << "\n"
             << "  " << BLD << "Books Held  : " << RST << borrowedCount<< "\n"
             << "  " << BLD << "Fines Paid  : " << RST << "Rs. " << totalFinesPaid << "\n";
    }

    // One-line row for tables
    void displayRow() const {
        cout << " " << left
             << setw(6)  << id
             << setw(22) << name.substr(0, 20)
             << setw(18) << department.substr(0, 16)
             << setw(10) << semester
             << setw(8)  << borrowedCount
             << "Rs. " << totalFinesPaid << "\n";
    }

    // File I/O
    string serialize() const {
        return to_string(id) + "|" + name + "|" + email + "|" + phone + "|"
             + department    + "|" + semester + "|" + regDate + "|"
             + to_string(borrowedCount) + "|" + to_string(totalFinesPaid);
    }

    bool deserialize(const string& line) {
        if (line.empty()) return false;
        istringstream ss(line);
        string tok; vector<string> f;
        while (getline(ss, tok, '|')) f.push_back(tok);
        if (f.size() < 9) return false;
        try {
            id           = stoi(f[0]); name        = f[1]; email = f[2];
            phone        = f[3];       department  = f[4]; semester = f[5];
            regDate      = f[6];
            borrowedCount= stoi(f[7]); totalFinesPaid = stoi(f[8]);
        } catch (...) { return false; }
        return true;
    }
};

// ======================================================================
//  SECTION 7 :  CLASS  IssueRecord
//               Tracks a single book borrowing event.
// ======================================================================
class IssueRecord {
public:
    int    recordID;
    int    studentID;
    int    bookID;
    string studentName;
    string bookTitle;
    string issueDate;
    string dueDate;
    string returnDate;
    bool   returned;
    int    fine;

    // Default constructor
    IssueRecord()
        : recordID(0), studentID(0), bookID(0),
          returned(false), fine(0) {}

    // Parameterized constructor
    IssueRecord(int rid, int sid, int bid,
                const string& sname, const string& btitle,
                const string& idate)
        : recordID(rid), studentID(sid), bookID(bid),
          studentName(sname), bookTitle(btitle),
          issueDate(idate), dueDate(addDays(idate, LOAN_DAYS)),
          returned(false), fine(0) {}

    // Compute fine based on today vs due date
    int calcFine() const {
        if (returned) return fine;
        int overdue = daysBetween(dueDate, todayStr());
        return (overdue > 0) ? overdue * FINE_PER_DAY : 0;
    }

    bool isOverdue() const { return !returned && daysBetween(dueDate, todayStr()) > 0; }

    // Display full record
    void display() const {
        hLine();
        cout << "  " << BLD << "Record ID    : " << RST << recordID    << "\n"
             << "  " << BLD << "Student      : " << RST << studentName << " (ID: " << studentID << ")\n"
             << "  " << BLD << "Book         : " << RST << bookTitle   << " (ID: " << bookID    << ")\n"
             << "  " << BLD << "Issued On    : " << RST << issueDate   << "\n"
             << "  " << BLD << "Due Date     : " << RST << dueDate     << "\n"
             << "  " << BLD << "Return Date  : " << RST
             << (returned ? returnDate : "Not returned") << "\n"
             << "  " << BLD << "Fine         : " << RST << "Rs. " << calcFine() << "\n"
             << "  " << BLD << "Status       : " << RST;
        if (returned)
            cout << GRN "Returned" RST;
        else if (isOverdue())
            cout << RED "OVERDUE" RST;
        else
            cout << YLW "Active" RST;
        cout << "\n";
    }

    // One-line row for tables
    void displayRow() const {
        string status = returned ? "Returned" : (isOverdue() ? "OVERDUE" : "Active  ");
        cout << " " << left
             << setw(5)  << recordID
             << setw(18) << studentName.substr(0, 16)
             << setw(26) << bookTitle.substr(0, 24)
             << setw(12) << dueDate
             << setw(10) << status
             << "Rs." << calcFine() << "\n";
    }

    // Serialize / Deserialize for file storage
    string serialize() const {
        return to_string(recordID)  + "|" + to_string(studentID) + "|"
             + to_string(bookID)    + "|" + studentName + "|" + bookTitle + "|"
             + issueDate            + "|" + dueDate + "|" + returnDate + "|"
             + (returned ? "1" : "0") + "|" + to_string(fine);
    }

    bool deserialize(const string& line) {
        if (line.empty()) return false;
        istringstream ss(line); string tok; vector<string> f;
        while (getline(ss, tok, '|')) f.push_back(tok);
        if (f.size() < 10) return false;
        try {
            recordID    = stoi(f[0]); studentID = stoi(f[1]); bookID = stoi(f[2]);
            studentName = f[3];       bookTitle = f[4];
            issueDate   = f[5];       dueDate   = f[6]; returnDate = f[7];
            returned    = (f[8] == "1");
            fine        = stoi(f[9]);
        } catch (...) { return false; }
        return true;
    }
};

// ======================================================================
//  SECTION 8 :  CLASS  Admin  — inherits from Person
//               Demonstrates INHERITANCE and POLYMORPHISM
// ======================================================================
class Admin : public Person {
private:
    string passwordHash;  // simple hash — sufficient for a uni project
    string department;

    // djb2 hash — not cryptographic but deterministic
    static string hashPwd(const string& pwd) {
        size_t h = 5381;
        for (char c : pwd) h = ((h << 5) + h) + (unsigned char)c;
        return to_string(h);
    }

public:
    Admin() : Person() {}

    Admin(int id, const string& name, const string& email,
          const string& phone, const string& pwd, const string& dept)
        : Person(id, name, email, phone), department(dept) {
        passwordHash = hashPwd(pwd);
    }

    // Verify password
    bool authenticate(const string& pwd) const { return passwordHash == hashPwd(pwd); }
    void setPassword(const string& pwd)         { passwordHash = hashPwd(pwd); }

    string getDept() const { return department; }

    // --- Polymorphic display ---
    void displayInfo() const override {
        hLine();
        cout << "  " << BLD << "Admin ID    : " << RST << id         << "\n"
             << "  " << BLD << "Name        : " << RST << name       << "\n"
             << "  " << BLD << "Email       : " << RST << email      << "\n"
             << "  " << BLD << "Phone       : " << RST << phone      << "\n"
             << "  " << BLD << "Department  : " << RST << department << "\n";
    }

    // File I/O
    string serialize() const {
        return to_string(id) + "|" + name + "|" + email + "|" + phone
             + "|" + passwordHash + "|" + department;
    }

    bool deserialize(const string& line) {
        if (line.empty()) return false;
        istringstream ss(line); string tok; vector<string> f;
        while (getline(ss, tok, '|')) f.push_back(tok);
        if (f.size() < 6) return false;
        try {
            id           = stoi(f[0]); name  = f[1]; email = f[2];
            phone        = f[3];       passwordHash = f[4]; department = f[5];
        } catch (...) { return false; }
        return true;
    }
};

// ======================================================================
//  SECTION 9 :  CLASS  Library  (Central Controller)
//               Aggregates all data; handles all operations.
//               Demonstrates Aggregation, Vectors, File Handling.
// ======================================================================
class Library {
private:
    string            libraryName;
    vector<Book>      books;
    vector<Student>   students;
    vector<Admin>     admins;
    vector<IssueRecord> records;

    int nextBookID    = 1;
    int nextStudentID = 1;
    int nextRecordID  = 1;

    // ---- Internal helpers ----

    int findBook(int id) const {
        for (int i = 0; i < (int)books.size(); i++)
            if (books[i].getID() == id) return i;
        return -1;
    }

    int findStudent(int id) const {
        for (int i = 0; i < (int)students.size(); i++)
            if (students[i].getID() == id) return i;
        return -1;
    }

    int findAdmin(int id) const {
        for (int i = 0; i < (int)admins.size(); i++)
            if (admins[i].getID() == id) return i;
        return -1;
    }

    // Find active (not returned) record for student + book
    int findActiveRecord(int sid, int bid) const {
        for (int i = 0; i < (int)records.size(); i++)
            if (records[i].studentID == sid && records[i].bookID == bid
                && !records[i].returned) return i;
        return -1;
    }

    // Recompute next IDs from loaded data
    void refreshIDs() {
        for (auto& b : books)    nextBookID    = max(nextBookID,    b.getID() + 1);
        for (auto& s : students) nextStudentID = max(nextStudentID, s.getID() + 1);
        for (auto& r : records)  nextRecordID  = max(nextRecordID,  r.recordID + 1);
    }

    // ---- File persistence ----

    void saveBooks() const {
        ofstream f(BOOKS_FILE);
        for (auto& b : books) f << b.serialize() << "\n";
    }

    void loadBooks() {
        books.clear();
        ifstream f(BOOKS_FILE); string line;
        while (getline(f, line)) {
            Book b;
            if (b.deserialize(line)) books.push_back(b);
        }
    }

    void saveStudents() const {
        ofstream f(STUDENTS_FILE);
        for (auto& s : students) f << s.serialize() << "\n";
    }

    void loadStudents() {
        students.clear();
        ifstream f(STUDENTS_FILE); string line;
        while (getline(f, line)) {
            Student s;
            if (s.deserialize(line)) students.push_back(s);
        }
    }

    void saveRecords() const {
        ofstream f(ISSUED_FILE);
        for (auto& r : records) f << r.serialize() << "\n";
    }

    void loadRecords() {
        records.clear();
        ifstream f(ISSUED_FILE); string line;
        while (getline(f, line)) {
            IssueRecord r;
            if (r.deserialize(line)) records.push_back(r);
        }
    }

    void saveAdmins() const {
        ofstream f(ADMIN_FILE);
        for (auto& a : admins) f << a.serialize() << "\n";
    }

    void loadAdmins() {
        admins.clear();
        ifstream f(ADMIN_FILE); string line;
        while (getline(f, line)) {
            Admin a;
            if (a.deserialize(line)) admins.push_back(a);
        }
    }

public:
    // ---- Constructor / Destructor ----
    Library(const string& name = "University Library") : libraryName(name) {}
    ~Library() { saveAll(); }  // auto-save on exit

    // ---- Load / Save all ----
    void loadAll() {
        loadBooks(); loadStudents(); loadAdmins(); loadRecords();
        refreshIDs();
    }

    void saveAll() const {
        saveBooks(); saveStudents(); saveAdmins(); saveRecords();
    }

    // ---- Seed default data on first run ----
    void seedIfEmpty() {
        if (!admins.empty()) return;
        admins.push_back(Admin(1, "Dr. Sarah Ali", "admin@uni.edu",
                               "0300-1234567", "admin123", "Library Admin"));
        saveAdmins();
        info("Default admin created. ID=1, Password=admin123");
    }

    // ====================================================================
    //  BOOK OPERATIONS
    // ====================================================================

    // Add a new book
    void addBook() {
        printTitle("ADD NEW BOOK");
        string isbn  = readStr("ISBN           : ");
        string title = readStr("Title          : ");
        string auth  = readStr("Author         : ");
        string pub   = readStr("Publisher      : ");
        cout << "  Categories: Programming | CS Theory | AI | Systems\n"
             << "              Databases | Networks | Literature | Mathematics\n";
        string cat   = readStr("Category       : ");
        int    yr    = readInt("Publication Year: ", 1000, 2030);
        int    qty   = readInt("Number of Copies: ", 1, 500);
        string shelf = readStr("Shelf Number   : ");

        Book b(nextBookID++, isbn, title, auth, pub, cat, yr, qty, shelf);
        books.push_back(b);
        saveBooks();
        ok("Book added successfully! ID = " + to_string(b.getID()));
    }

    // View all books in a formatted table
    void viewAllBooks() const {
        printTitle("ALL BOOKS — " + libraryName);
        if (books.empty()) { warn("No books in the system."); return; }

        // Table header
        cout << BLD << " " << left
             << setw(5)  << "ID"
             << setw(30) << "Title"
             << setw(20) << "Author"
             << setw(14) << "Category"
             << setw(7)  << "Avail"
             << "Status" << RST << "\n";
        hLine();
        for (auto& b : books) b.displayRow();
        hLine();
        cout << "  Total: " << books.size() << " books\n";
    }

    // Search books by keyword (checks title, author, category, ISBN)
    void searchBook() const {
        printTitle("SEARCH BOOKS");
        string kw = readStr("Enter keyword (title/author/category/ISBN): ");
        string low = kw;
        transform(low.begin(), low.end(), low.begin(), ::tolower);

        vector<Book> hits;
        for (auto& b : books) {
            auto hasKw = [&](const string& s) {
                string sl = s;
                transform(sl.begin(), sl.end(), sl.begin(), ::tolower);
                return sl.find(low) != string::npos;
            };
            if (hasKw(b.getTitle()) || hasKw(b.getAuthor())
             || hasKw(b.getCategory()) || hasKw(b.getISBN()))
                hits.push_back(b);
        }

        if (hits.empty()) { warn("No books matched \"" + kw + "\"."); return; }

        cout << "\n  " << GRN << hits.size() << " result(s) found:" << RST << "\n\n";
        cout << BLD << " " << left
             << setw(5) << "ID" << setw(30) << "Title"
             << setw(20) << "Author" << setw(14) << "Category"
             << setw(7) << "Avail" << "Status" << RST << "\n";
        hLine();
        for (auto& b : hits) b.displayRow();

        // Offer full detail view
        if (hits.size() == 1 && confirm("\nView full details?")) hits[0].display();
    }

    // Update an existing book
    void updateBook() {
        printTitle("UPDATE BOOK");
        int id = readInt("Enter Book ID to update: ", 1);
        int idx = findBook(id);
        if (idx == -1) { err("Book ID " + to_string(id) + " not found."); return; }

        Book& b = books[idx];
        b.display();
        cout << "\n  (Press Enter to keep existing value)\n\n";

        // Helper lambda: prompt with current value, keep if empty input
        auto keep = [](const string& p, const string& cur) {
            cout << BLD << "  " << p << " [" << cur << "]: " << RST;
            string v; getline(cin, v);
            size_t s = v.find_first_not_of(" \t");
            if (s == string::npos) return cur;
            return v.substr(s, v.find_last_not_of(" \t") - s + 1);
        };

        b.setISBN(keep("ISBN",       b.getISBN()));
        b.setTitle(keep("Title",     b.getTitle()));
        b.setAuthor(keep("Author",   b.getAuthor()));
        b.setPublisher(keep("Publisher", b.getPublisher()));
        b.setCategory(keep("Category",  b.getCategory()));
        b.setShelf(keep("Shelf",     b.getShelf()));

        cout << BLD << "  Year [" << b.getYear() << "]: " << RST;
        string yr; getline(cin, yr);
        if (!yr.empty()) b.setYear(stoi(yr));

        cout << BLD << "  Total Copies [" << b.getTotalCopies() << "]: " << RST;
        string qtyStr; getline(cin, qtyStr);
        if (!qtyStr.empty()) {
            int newQty = stoi(qtyStr);
            int diff   = newQty - b.getTotalCopies();
            b.setTotalCopies(newQty);
            b.setAvailCopies(max(0, b.getAvailCopies() + diff));
        }

        saveBooks();
        ok("Book updated successfully.");
    }

    // Delete a book (only if no active borrows)
    void deleteBook() {
        printTitle("DELETE BOOK");
        int id = readInt("Enter Book ID to delete: ", 1);
        int idx = findBook(id);
        if (idx == -1) { err("Book not found."); return; }

        // Check no active issue records
        for (auto& r : records)
            if (r.bookID == id && !r.returned) {
                err("Cannot delete — book is currently issued."); return;
            }

        books[idx].display();
        if (!confirm("Permanently delete this book?")) { info("Cancelled."); return; }

        books.erase(books.begin() + idx);
        saveBooks();
        ok("Book deleted.");
    }

    // ====================================================================
    //  STUDENT OPERATIONS
    // ====================================================================

    void addStudent() {
        printTitle("ADD STUDENT");
        string name  = readStr("Full Name   : ");
        string email = readStr("Email       : ");
        string phone = readStr("Phone       : ");
        string dept  = readStr("Department  : ");
        string sem   = readStr("Semester    : ");

        Student s(nextStudentID++, name, email, phone, dept, sem);
        students.push_back(s);
        saveStudents();
        ok("Student registered. ID = " + to_string(s.getID()));
    }

    void viewAllStudents() const {
        printTitle("ALL STUDENTS");
        if (students.empty()) { warn("No students registered."); return; }
        cout << BLD << " " << left
             << setw(6) << "ID" << setw(22) << "Name" << setw(18) << "Department"
             << setw(10) << "Semester" << setw(8) << "Books" << "Fines" << RST << "\n";
        hLine();
        for (auto& s : students) s.displayRow();
        hLine();
        cout << "  Total: " << students.size() << " students\n";
    }

    void searchStudent() const {
        printTitle("SEARCH STUDENT");
        string kw = readStr("Name or ID: ");
        string low = kw;
        transform(low.begin(), low.end(), low.begin(), ::tolower);

        bool found = false;
        for (auto& s : students) {
            string nm = s.getName();
            transform(nm.begin(), nm.end(), nm.begin(), ::tolower);
            bool byName = nm.find(low) != string::npos;
            bool byID   = to_string(s.getID()) == kw;
            if (byName || byID) {
                // Polymorphism: calling virtual displayInfo() through Student object
                s.displayInfo();
                found = true;
            }
        }
        if (!found) warn("No matching student found.");
    }

    void updateStudent() {
        printTitle("UPDATE STUDENT");
        int id = readInt("Student ID: ", 1);
        int idx = findStudent(id);
        if (idx == -1) { err("Student not found."); return; }

        Student& s = students[idx];
        s.displayInfo();
        cout << "\n  (Press Enter to keep existing value)\n\n";

        auto keep = [](const string& p, const string& cur) {
            cout << BLD << "  " << p << " [" << cur << "]: " << RST;
            string v; getline(cin, v);
            size_t st = v.find_first_not_of(" \t");
            if (st == string::npos) return cur;
            return v.substr(st, v.find_last_not_of(" \t") - st + 1);
        };

        s.setName(keep("Name",       s.getName()));
        s.setEmail(keep("Email",     s.getEmail()));
        s.setPhone(keep("Phone",     s.getPhone()));
        s.setDept(keep("Department", s.getDept()));
        s.setSemester(keep("Semester", s.getSemester()));

        saveStudents();
        ok("Student record updated.");
    }

    void deleteStudent() {
        printTitle("DELETE STUDENT");
        int id = readInt("Student ID: ", 1);
        int idx = findStudent(id);
        if (idx == -1) { err("Student not found."); return; }

        for (auto& r : records)
            if (r.studentID == id && !r.returned) {
                err("Cannot delete — student has unreturned books."); return;
            }

        students[idx].displayInfo();
        if (!confirm("Delete this student?")) { info("Cancelled."); return; }
        students.erase(students.begin() + idx);
        saveStudents();
        ok("Student deleted.");
    }

    // ====================================================================
    //  ISSUE / RETURN OPERATIONS
    // ====================================================================

    void issueBook() {
        printTitle("ISSUE BOOK");
        int sid = readInt("Student ID : ", 1);
        int bid = readInt("Book ID    : ", 1);

        int si = findStudent(sid);
        int bi = findBook(bid);

        if (si == -1)  { err("Student ID " + to_string(sid) + " not found."); return; }
        if (bi == -1)  { err("Book ID "    + to_string(bid) + " not found."); return; }
        if (!students[si].canBorrow()) {
            err("Student has reached the maximum borrow limit (" +
                to_string(MAX_BORROW) + " books)."); return;
        }
        if (!books[bi].isAvailable()) { err("No copies available."); return; }
        if (findActiveRecord(sid, bid) != -1) {
            err("Student already has this book."); return;
        }

        IssueRecord rec(nextRecordID++, sid, bid,
                        students[si].getName(), books[bi].getTitle(),
                        todayStr());
        books[bi].borrow();
        students[si].incBorrowed();
        records.push_back(rec);
        saveAll();

        ok("Book issued successfully!");
        cout << "  " << BLD << "Due Date : " << RST << rec.dueDate << "\n";
        cout << "  " << BLD << "Fine Rule: " << RST
             << "Rs." << FINE_PER_DAY << "/day after due date.\n";
    }

    void returnBook() {
        printTitle("RETURN BOOK");
        int sid = readInt("Student ID : ", 1);
        int bid = readInt("Book ID    : ", 1);

        int ri = findActiveRecord(sid, bid);
        if (ri == -1) { err("No active issue record found."); return; }

        IssueRecord& rec = records[ri];
        int fine = rec.calcFine();

        if (fine > 0)
            warn("Overdue fine: Rs." + to_string(fine) + " — collect before processing.");

        if (!confirm("Confirm return?")) { info("Cancelled."); return; }

        rec.returned   = true;
        rec.returnDate = todayStr();
        rec.fine       = fine;

        int bi = findBook(bid);
        int si = findStudent(sid);
        if (bi != -1) books[bi].returnBook();
        if (si != -1) {
            students[si].decBorrowed();
            if (fine > 0) students[si].addFine(fine);
        }
        saveAll();
        ok("Book returned. Thank you!");
        if (fine > 0) ok("Fine collected: Rs." + to_string(fine));
    }

    // ====================================================================
    //  REPORTS
    // ====================================================================

    void viewIssuedBooks() const {
        printTitle("CURRENTLY ISSUED BOOKS");
        bool any = false;
        cout << BLD << " " << left
             << setw(5) << "#" << setw(18) << "Student"
             << setw(26) << "Book" << setw(12) << "Due Date"
             << setw(10) << "Status" << "Fine" << RST << "\n";
        hLine();
        for (auto& r : records)
            if (!r.returned) { r.displayRow(); any = true; }
        hLine();
        if (!any) info("No books currently issued.");
    }

    void viewOverdueBooks() const {
        printTitle("OVERDUE BOOKS");
        bool any = false;
        cout << BLD << " " << left
             << setw(5) << "#" << setw(18) << "Student"
             << setw(26) << "Book" << setw(12) << "Due Date"
             << setw(10) << "Status" << "Fine" << RST << "\n";
        hLine();
        for (auto& r : records)
            if (r.isOverdue()) { r.displayRow(); any = true; }
        hLine();
        if (!any) ok("No overdue books.");
    }

    void viewAllRecords() const {
        printTitle("COMPLETE ISSUE HISTORY");
        if (records.empty()) { warn("No records found."); return; }
        cout << BLD << " " << left
             << setw(5) << "#" << setw(18) << "Student"
             << setw(26) << "Book" << setw(12) << "Due Date"
             << setw(10) << "Status" << "Fine" << RST << "\n";
        hLine();
        for (auto& r : records) r.displayRow();
        hLine();
        cout << "  Total records: " << records.size() << "\n";
    }

    void studentHistory() const {
        printTitle("STUDENT BORROW HISTORY");
        int sid = readInt("Student ID: ", 1);
        int si = findStudent(sid);
        if (si == -1) { err("Student not found."); return; }

        // Polymorphism demo: calling virtual through base pointer
        const Person* p = &students[si];
        p->displayInfo();

        cout << "\n" << BLD << "  Borrow History:\n" << RST;
        hLine('.');
        bool found = false;
        for (auto& r : records)
            if (r.studentID == sid) { r.displayRow(); found = true; }
        if (!found) info("No borrowing history.");
    }

    void bookAvailabilityStatus() const {
        printTitle("BOOK AVAILABILITY STATUS");
        int bid = readInt("Book ID: ", 1);
        int bi = findBook(bid);
        if (bi == -1) { err("Book not found."); return; }
        books[bi].display();
    }

    void dashboardStats() const {
        printTitle("LIBRARY DASHBOARD — " + libraryName);
        int totalCopies = 0, availCopies = 0;
        for (auto& b : books) {
            totalCopies += b.getTotalCopies();
            availCopies += b.getAvailCopies();
        }
        int active = 0, overdue = 0;
        double finesOwed = 0;
        for (auto& r : records) {
            if (!r.returned) { active++; finesOwed += r.calcFine(); }
            if (r.isOverdue()) overdue++;
        }

        cout << "\n";
        cout << CYN << "  +----------------------------------+----------+\n" << RST;
        auto row = [](const string& label, const string& val) {
            cout << CYN << "  | " << RST << BLD << left << setw(32) << label
                 << RST << CYN << "| " << RST << left << setw(9) << val
                 << CYN << "|\n" << RST;
        };
        row("Total Book Titles",       to_string(books.size()));
        row("Total Copies",            to_string(totalCopies));
        row("Available Copies",        to_string(availCopies));
        row("Registered Students",     to_string(students.size()));
        row("Books Currently Issued",  to_string(active));
        row("Overdue Books",           to_string(overdue));
        row("Outstanding Fines (Rs.)", to_string((int)finesOwed));
        cout << CYN << "  +----------------------------------+----------+\n" << RST;
    }

    // Export overdue report to a text file
    void exportOverdueReport() const {
        string fname = "overdue_report_" + todayStr() + ".txt";
        ofstream f(fname);
        if (!f) { err("Cannot create file."); return; }
        f << "OVERDUE BOOKS REPORT — " << todayStr() << "\n";
        f << string(60, '=') << "\n";
        for (auto& r : records) {
            if (r.isOverdue()) {
                f << "Record: " << r.recordID
                  << " | Student: " << r.studentName
                  << " | Book: " << r.bookTitle
                  << " | Due: " << r.dueDate
                  << " | Fine: Rs." << r.calcFine() << "\n";
            }
        }
        ok("Exported to " + fname);
    }

    // ====================================================================
    //  AUTHENTICATION
    // ====================================================================
    Admin* loginAdmin(int id, const string& pwd) {
        int idx = findAdmin(id);
        if (idx == -1) return nullptr;
        if (admins[idx].authenticate(pwd)) return &admins[idx];
        return nullptr;
    }

    string getName() const { return libraryName; }
};

// ======================================================================
//  SECTION 10 :  MENUS
// ======================================================================

// ---- Book Management Sub-Menu ----
void menuBooks(Library& lib) {
    while (true) {
        cls();
        printTitle("BOOK MANAGEMENT");
        cout << "  " << BLD << "[1]" << RST << " Add New Book\n"
             << "  " << BLD << "[2]" << RST << " View All Books\n"
             << "  " << BLD << "[3]" << RST << " Search Book\n"
             << "  " << BLD << "[4]" << RST << " Update Book\n"
             << "  " << BLD << "[5]" << RST << " Delete Book\n"
             << "  " << BLD << "[6]" << RST << " Check Book Availability\n"
             << "  " << BLD << "[0]" << RST << " Back\n\n";
        int ch = readInt("Choice: ", 0, 6);
        cls();
        switch (ch) {
            case 1: lib.addBook();               break;
            case 2: lib.viewAllBooks();          break;
            case 3: lib.searchBook();            break;
            case 4: lib.updateBook();            break;
            case 5: lib.deleteBook();            break;
            case 6: lib.bookAvailabilityStatus();break;
            case 0: return;
        }
        pause();
    }
}

// ---- Student Management Sub-Menu ----
void menuStudents(Library& lib) {
    while (true) {
        cls();
        printTitle("STUDENT MANAGEMENT");
        cout << "  " << BLD << "[1]" << RST << " Register New Student\n"
             << "  " << BLD << "[2]" << RST << " View All Students\n"
             << "  " << BLD << "[3]" << RST << " Search Student\n"
             << "  " << BLD << "[4]" << RST << " Update Student\n"
             << "  " << BLD << "[5]" << RST << " Delete Student\n"
             << "  " << BLD << "[6]" << RST << " View Student History\n"
             << "  " << BLD << "[0]" << RST << " Back\n\n";
        int ch = readInt("Choice: ", 0, 6);
        cls();
        switch (ch) {
            case 1: lib.addStudent();      break;
            case 2: lib.viewAllStudents(); break;
            case 3: lib.searchStudent();   break;
            case 4: lib.updateStudent();   break;
            case 5: lib.deleteStudent();   break;
            case 6: lib.studentHistory();  break;
            case 0: return;
        }
        pause();
    }
}

// ---- Circulation Sub-Menu ----
void menuCirculation(Library& lib) {
    while (true) {
        cls();
        printTitle("BOOK CIRCULATION");
        cout << "  " << BLD << "[1]" << RST << " Issue Book to Student\n"
             << "  " << BLD << "[2]" << RST << " Return Book\n"
             << "  " << BLD << "[3]" << RST << " View Issued Books\n"
             << "  " << BLD << "[4]" << RST << " View Overdue Books\n"
             << "  " << BLD << "[5]" << RST << " View All Issue History\n"
             << "  " << BLD << "[0]" << RST << " Back\n\n";
        int ch = readInt("Choice: ", 0, 5);
        cls();
        switch (ch) {
            case 1: lib.issueBook();      break;
            case 2: lib.returnBook();     break;
            case 3: lib.viewIssuedBooks();break;
            case 4: lib.viewOverdueBooks();break;
            case 5: lib.viewAllRecords(); break;
            case 0: return;
        }
        pause();
    }
}

// ---- Reports Sub-Menu ----
void menuReports(Library& lib) {
    while (true) {
        cls();
        printTitle("REPORTS & ANALYTICS");
        cout << "  " << BLD << "[1]" << RST << " Dashboard Summary\n"
             << "  " << BLD << "[2]" << RST << " View Overdue Books\n"
             << "  " << BLD << "[3]" << RST << " Export Overdue Report to File\n"
             << "  " << BLD << "[4]" << RST << " Complete Issue History\n"
             << "  " << BLD << "[0]" << RST << " Back\n\n";
        int ch = readInt("Choice: ", 0, 4);
        cls();
        switch (ch) {
            case 1: lib.dashboardStats();       break;
            case 2: lib.viewOverdueBooks();     break;
            case 3: lib.exportOverdueReport();  break;
            case 4: lib.viewAllRecords();       break;
            case 0: return;
        }
        pause();
    }
}

// ---- Main Admin Menu ----
void adminMenu(Library& lib, Admin* admin) {
    while (true) {
        cls();
        printTitle(lib.getName() + "  —  Admin Panel");
        // Polymorphism: calling virtual displayInfo() through Admin object
        admin->displayInfo();
        cout << "\n";
        cout << "  " << BLD << "[1]" << RST << " Book Management\n"
             << "  " << BLD << "[2]" << RST << " Student Management\n"
             << "  " << BLD << "[3]" << RST << " Book Circulation (Issue / Return)\n"
             << "  " << BLD << "[4]" << RST << " Reports & Analytics\n"
             << "  " << BLD << "[5]" << RST << " Dashboard Summary\n"
             << "  " << BLD << "[0]" << RST << " Logout\n\n";
        int ch = readInt("Choice: ", 0, 5);
        cls();
        switch (ch) {
            case 1: menuBooks(lib);       break;
            case 2: menuStudents(lib);    break;
            case 3: menuCirculation(lib); break;
            case 4: menuReports(lib);     break;
            case 5: lib.dashboardStats(); pause(); break;
            case 0:
                ok("Logged out successfully.");
                return;
        }
    }
}

// ======================================================================
//  SECTION 11 :  main()
// ======================================================================
int main() {
    Library lib("City University Library");
    lib.loadAll();
    lib.seedIfEmpty();   // create default admin on first run

    while (true) {
        cls();
        // Splash screen
        cout << "\n";
        hLine('*');
        cout << BLD << MAG
             << "  *" << setw(70) << left
             << "        CITY UNIVERSITY — LIBRARY MANAGEMENT SYSTEM" << "*\n"
             << RST;
        hLine('*');
        cout << "\n"
             << "  " << BLD << "[1]" << RST << " Administrator Login\n"
             << "  " << BLD << "[2]" << RST << " Search / View Books (Guest)\n"
             << "  " << BLD << "[0]" << RST << " Exit\n\n";

        int choice = readInt("Select option: ", 0, 2);

        if (choice == 0) {
            lib.saveAll();
            cls();
            printTitle("Thank you for using the Library System!");
            cout << "\n  " << GRN << "All data saved successfully." << RST << "\n\n";
            break;
        }

        if (choice == 2) {
            cls();
            lib.searchBook();
            pause();
            continue;
        }

        // Admin Login
        cls();
        printTitle("ADMINISTRATOR LOGIN");
        int  id  = readInt("Admin ID  : ", 1);
        string pwd = readStr("Password  : ");

        Admin* a = lib.loginAdmin(id, pwd);
        if (!a) {
            err("Invalid credentials. Access denied.");
            pause();
            continue;
        }
        ok("Login successful. Welcome, " + a->getName() + "!");
        pause();
        adminMenu(lib, a);
    }

    return 0;
}

/*
========================================================================
  SAMPLE OUTPUT (first run)
========================================================================

  [i]   Default admin created. ID=1, Password=admin123

  *** CITY UNIVERSITY — LIBRARY MANAGEMENT SYSTEM ***

  [1] Administrator Login
  [2] Search / View Books (Guest)
  [0] Exit

  Select option: 1

  ======== ADMINISTRATOR LOGIN ========
  Admin ID  : 1
  Password  : admin123
  [OK]  Login successful. Welcome, Dr. Sarah Ali!

  ======= City University Library  —  Admin Panel =======
  Admin ID    : 1
  Name        : Dr. Sarah Ali
  Department  : Library Admin

  [1] Book Management
  [2] Student Management
  [3] Book Circulation
  [4] Reports & Analytics
  [5] Dashboard Summary
  [0] Logout

  ...and so on.

========================================================================
  COMPILATION COMMAND (g++)
========================================================================
  g++ -std=c++17 -Wall -o library main.cpp && ./library

  On Windows (Dev-C++ / MinGW):
  g++ -std=c++17 -Wall -o library.exe main.cpp

========================================================================
  OOP CONCEPTS DEMONSTRATED IN THIS FILE
  --------------------------------------------------------
  Abstraction   : Person is an abstract-like base (pure virtual displayInfo)
  Inheritance   : Student : Person    Admin : Person
  Polymorphism  : displayInfo() called via Person* in studentHistory()
  Encapsulation : All data private; accessed via getters/setters
  Constructors  : Default + parameterized in every class
  Destructor    : Library::~Library() auto-saves all data
  File Handling : ifstream/ofstream in every load/save method
  Vectors       : books, students, admins, records all use vector<T>
  Function OL   : searchBook() covers title/author/category/ISBN
  Operator OL   : Not applicable in console app (no need to force it)
========================================================================
*/
