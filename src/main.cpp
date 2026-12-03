#include <iostream>
#include <fstream>
#include <string>
using namespace std;

// ---------- Constants ----------
const int MAX_BOOKS = 100;
const int MAX_MEMBERS = 100;
const int MAX_ISSUES = 500;

const char DELIMITER = '|';
const int MAX_FIELDS = 10;
const string BOOKS_FILE = "data/books.txt";
const string MEMBERS_FILE = "data/members.txt";
const string ISSUES_FILE = "data/issues.txt";

// ---------- Structs ----------
struct Book {
    int id;
    string title;
    string author;
    string category;
    int copiesAvailable;
};

struct Member {
    int id;
    string name;
    string contact;
    int warnings;
    double fineMultiplier;   // 1.0 = normal rate
};

struct Issue {
    int memberId;
    int bookId;
    int issueDay, issueMonth, issueYear;
    int dueDay, dueMonth, dueYear;
    bool returned;
};

// ---------- Sample data ----------
// Takes: the three arrays and their counts. Returns: nothing.
// Changes: fills the arrays and sets the counts (counts by reference).
void loadSampleData(Book books[], int &bookCount,
                    Member members[], int &memberCount,
                    Issue issues[], int &issueCount) {
    books[0] = {1, "Harry Potter", "J.K. Rowling", "Fantasy", 3};
    books[1] = {2, "The Hobbit", "J.R.R. Tolkien", "Fantasy", 2};
    books[2] = {3, "Clean Code", "Robert Martin", "Programming", 1};
    bookCount = 3;

    members[0] = {1, "Ali Khan", "0300-1111111", 0, 1.0};
    members[1] = {2, "Sara Ahmed", "0301-2222222", 0, 1.0};
    memberCount = 2;

    issues[0] = {1, 1, 1, 12, 2026, 15, 12, 2026, false};
    issueCount = 1;
}

// ---------- Printing ----------
// Takes: one Book by value (we only read it, a copy is fine).
// Returns: nothing. Changes: nothing (prints a line).
void printBook(Book b) {
    cout << "ID: " << b.id << " | " << b.title << " | " << b.author
         << " | " << b.category << " | Copies: " << b.copiesAvailable << endl;
}

// Takes: one Member by value. Returns: nothing. Changes: nothing.
void printMember(Member m) {
    cout << "ID: " << m.id << " | " << m.name << " | " << m.contact
         << " | Warnings: " << m.warnings
         << " | Fine x" << m.fineMultiplier << endl;
}

// Takes: one Issue by value. Returns: nothing. Changes: nothing.
void printIssue(Issue i) {
    cout << "Member " << i.memberId << " has Book " << i.bookId
         << " | Issued " << i.issueDay << "/" << i.issueMonth << "/" << i.issueYear
         << " | Due " << i.dueDay << "/" << i.dueMonth << "/" << i.dueYear
         << " | Returned: " << (i.returned ? "Yes" : "No") << endl;
}

// ---------- Small helpers for reading files ----------
// Takes: a string. Returns: true if it is 1 to 9 digits only (no minus sign).
// Changes: nothing.
bool isInteger(string s) {
    if (s.length() == 0 || s.length() > 9) return false;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

// Takes: a string. Returns: true if digits with at most one '.', e.g. "1.5".
// Changes: nothing.
bool isDecimal(string s) {
    if (s.length() == 0 || s.length() > 9) return false;
    int dots = 0, digits = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == '.') dots++;
        else if (s[i] >= '0' && s[i] <= '9') digits++;
        else return false;
    }
    return dots <= 1 && digits > 0;
}

// Takes: a line, and an array to fill (arrays are always changed in place).
// Returns: how many fields the line has. Changes: fills fields[].
int splitLine(string line, string fields[]) {
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == DELIMITER) {
            if (count < MAX_FIELDS) fields[count] = current;
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    if (count < MAX_FIELDS) fields[count] = current;
    count++;
    return count;
}

// ---------- Loading ----------
// Takes: books array and count (count by reference, we change it).
// Returns: number of corrupted lines skipped. Changes: books, count.
int loadBooks(Book books[], int &count) {
    count = 0;
    int skipped = 0;
    ifstream file(BOOKS_FILE);
    if (!file) {
        cout << "books.txt not found, starting with no books." << endl;
        return 0;
    }
    string line;
    while (getline(file, line)) {
        if (line.length() == 0) continue;
        string f[MAX_FIELDS];
        int n = splitLine(line, f);
        if (n != 5 || count >= MAX_BOOKS || !isInteger(f[0]) || !isInteger(f[4])
            || f[1] == "" || f[2] == "" || f[3] == "") {
            skipped++;
            continue;
        }
        books[count].id = stoi(f[0]);
        books[count].title = f[1];
        books[count].author = f[2];
        books[count].category = f[3];
        books[count].copiesAvailable = stoi(f[4]);
        count++;
    }
    file.close();
    return skipped;
}

// Same idea as loadBooks, for members.
int loadMembers(Member members[], int &count) {
    count = 0;
    int skipped = 0;
    ifstream file(MEMBERS_FILE);
    if (!file) {
        cout << "members.txt not found, starting with no members." << endl;
        return 0;
    }
    string line;
    while (getline(file, line)) {
        if (line.length() == 0) continue;
        string f[MAX_FIELDS];
        int n = splitLine(line, f);
        if (n != 5 || count >= MAX_MEMBERS || !isInteger(f[0]) || !isInteger(f[3])
            || !isDecimal(f[4]) || f[1] == "" || f[2] == "") {
            skipped++;
            continue;
        }
        members[count].id = stoi(f[0]);
        members[count].name = f[1];
        members[count].contact = f[2];
        members[count].warnings = stoi(f[3]);
        members[count].fineMultiplier = stod(f[4]);
        count++;
    }
    file.close();
    return skipped;
}

// Same idea as loadBooks, for issues.
int loadIssues(Issue issues[], int &count) {
    count = 0;
    int skipped = 0;
    ifstream file(ISSUES_FILE);
    if (!file) {
        cout << "issues.txt not found, starting with no issues." << endl;
        return 0;
    }
    string line;
    while (getline(file, line)) {
        if (line.length() == 0) continue;
        string f[MAX_FIELDS];
        int n = splitLine(line, f);
        bool ok = (n == 9 && count < MAX_ISSUES);
        for (int i = 0; ok && i < 9; i++) {
            if (!isInteger(f[i])) ok = false;
        }
        if (ok && f[8] != "0" && f[8] != "1") ok = false;
        if (!ok) {
            skipped++;
            continue;
        }
        issues[count].memberId = stoi(f[0]);
        issues[count].bookId = stoi(f[1]);
        issues[count].issueDay = stoi(f[2]);
        issues[count].issueMonth = stoi(f[3]);
        issues[count].issueYear = stoi(f[4]);
        issues[count].dueDay = stoi(f[5]);
        issues[count].dueMonth = stoi(f[6]);
        issues[count].dueYear = stoi(f[7]);
        issues[count].returned = (f[8] == "1");
        count++;
    }
    file.close();
    return skipped;
}

// ---------- Saving ----------
// Takes: books array and count by value (we only read them).
// Returns: true if the file was written. Changes: books.txt on disk.
bool saveBooks(Book books[], int count) {
    ofstream file(BOOKS_FILE);
    if (!file) return false;
    for (int i = 0; i < count; i++) {
        file << books[i].id << DELIMITER << books[i].title << DELIMITER
             << books[i].author << DELIMITER << books[i].category << DELIMITER
             << books[i].copiesAvailable << endl;
    }
    file.close();
    return true;
}

// Same idea as saveBooks, for members.
bool saveMembers(Member members[], int count) {
    ofstream file(MEMBERS_FILE);
    if (!file) return false;
    for (int i = 0; i < count; i++) {
        file << members[i].id << DELIMITER << members[i].name << DELIMITER
             << members[i].contact << DELIMITER << members[i].warnings << DELIMITER
             << members[i].fineMultiplier << endl;
    }
    file.close();
    return true;
}

// Same idea as saveBooks, for issues.
bool saveIssues(Issue issues[], int count) {
    ofstream file(ISSUES_FILE);
    if (!file) return false;
    for (int i = 0; i < count; i++) {
        file << issues[i].memberId << DELIMITER << issues[i].bookId << DELIMITER
             << issues[i].issueDay << DELIMITER << issues[i].issueMonth << DELIMITER
             << issues[i].issueYear << DELIMITER << issues[i].dueDay << DELIMITER
             << issues[i].dueMonth << DELIMITER << issues[i].dueYear << DELIMITER
             << (issues[i].returned ? 1 : 0) << endl;
    }
    file.close();
    return true;
}

// ---------- Load / save everything ----------
// Loads all three files. Changes: all arrays and counts.
// Prints a warning if any lines were skipped.
void loadData(Book books[], int &bookCount, Member members[], int &memberCount,
              Issue issues[], int &issueCount) {
    int skipped = loadBooks(books, bookCount);
    skipped += loadMembers(members, memberCount);
    skipped += loadIssues(issues, issueCount);
    if (skipped > 0) {
        cout << "Warning: " << skipped << " corrupted line(s) skipped." << endl;
    }
}

// Saves all three files. Returns: true only if all three were written.
// Changes: the three files on disk.
bool saveData(Book books[], int bookCount, Member members[], int memberCount,
              Issue issues[], int issueCount) {
    bool ok = saveBooks(books, bookCount);
    ok = saveMembers(members, memberCount) && ok;
    ok = saveIssues(issues, issueCount) && ok;
    if (!ok) cout << "Error: could not save data. Does the data folder exist?" << endl;
    return ok;
}

// ---------- Main ----------
int main() {
    Book books[MAX_BOOKS];
    Member members[MAX_MEMBERS];
    Issue issues[MAX_ISSUES];
    int bookCount = 0, memberCount = 0, issueCount = 0;

    loadData(books, bookCount, members, memberCount, issues, issueCount);

    if (bookCount == 0 && memberCount == 0 && issueCount == 0) {
        cout << "No saved data found. Loading sample data and saving it." << endl;
        loadSampleData(books, bookCount, members, memberCount, issues, issueCount);
        saveData(books, bookCount, members, memberCount, issues, issueCount);
    }

    cout << "\n=== Books ===" << endl;
    for (int i = 0; i < bookCount; i++) printBook(books[i]);
    cout << "\n=== Members ===" << endl;
    for (int i = 0; i < memberCount; i++) printMember(members[i]);
    cout << "\n=== Issues ===" << endl;
    for (int i = 0; i < issueCount; i++) printIssue(issues[i]);
    return 0;
}