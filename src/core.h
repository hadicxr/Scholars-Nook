// core.h - the library's logic.
// There is NO keyboard input and NO screen output (no cin or cout) in this file,
// so the console menus (main.cpp) and the web server (server.cpp) can both use
// exactly the same rules. Functions that can fail return an error message as a
// string: "" means success, anything else is the message to show the user.

#ifndef CORE_H
#define CORE_H

#include <fstream>
#include <string>
using namespace std;

// ---------- Constants ----------
const int MAX_BOOKS = 100;
const int MAX_MEMBERS = 100;
const int MAX_ISSUES = 500;
const int MAX_RESERVATIONS = 200;   // most members that can be waiting in all queues together

const int MAX_TEXT_LENGTH = 50;     // longest allowed title/author/category
const int MAX_ID = 999999;          // biggest allowed ID
const int MAX_COPIES = 1000;        // biggest allowed number of copies
const int MIN_CONTACT_LENGTH = 7;   // shortest allowed contact number
const int MAX_CONTACT_LENGTH = 20;  // longest allowed contact number
const double DEFAULT_FINE_MULTIPLIER = 1.0;   // new members pay the normal rate
const int SORT_BY_TITLE = 1;          // sort mode: A to Z by title
const int SORT_BY_AVAILABILITY = 2;   // sort mode: most copies first
const int MAX_EDIT_DISTANCE = 2;      // fuzzy search allows up to this many typos
const int MIN_FUZZY_QUERY_LENGTH = 3; // shortest fuzzy search text we accept
const int LOAN_DAYS = 14;             // days a member may keep a book
const int MIN_YEAR = 2000;            // earliest year we accept
const int MAX_YEAR = 2100;            // latest year we accept

// Fine rules (see the fine rules table in the docs)
const double BASE_FINE_PER_DAY = 10.0;     // Rs per day late at the normal rate
const int WARNING_LIMIT = 3;               // at this many warnings the rate starts rising
const int FINE_INCREASE_PERCENT = 25;      // each step adds this % of the base rate
const int WARNING_REDUCTION_ON_TIME = 1;   // warnings removed by one on-time return
const double MAX_FINE_MULTIPLIER = 3.0;    // the multiplier never goes above this

const char DELIMITER = '|';
const int MAX_FIELDS = 10;
const string BOOKS_FILE = "data/books.txt";
const string MEMBERS_FILE = "data/members.txt";
const string ISSUES_FILE = "data/issues.txt";
const string RESERVATIONS_FILE = "data/reservations.txt";

// Where a book came from. Stored in books.txt as exactly this text.
const string SOURCE_BOUGHT = "Bought";
const string SOURCE_DONATED = "Donated";
const string SAVE_ERROR_MESSAGE = "Error: could not save data. Does the data folder exist?";

// ---------- Structs ----------
struct Book {
    int id;
    string title;
    string author;
    string category;
    int copiesAvailable;
    string source;           // SOURCE_BOUGHT or SOURCE_DONATED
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

// One place in a book's waiting line. The waiting line (queue) for a book is
// all the reservations with that bookId, in the order they were added:
// the first one in the array is at the front of the line.
struct Reservation {
    int memberId;
    int bookId;
};

// What happened when a book was returned (filled in by returnBookRecord).
struct ReturnResult {
    bool memberFound;        // false only if the member record is missing
    bool wasLate;
    int daysLate;            // 0 or less means on time
    double fine;             // in rupees
    double multiplierUsed;   // the multiplier the fine was charged at
    int warningsBefore;
    int warningsAfter;
    double newMultiplier;    // the member's multiplier after this return
};

// ---------- Sample data ----------
// Takes: the three arrays and their counts. Returns: nothing.
// Changes: fills the arrays and sets the counts (counts by reference).
void loadSampleData(Book books[], int &bookCount,
                    Member members[], int &memberCount,
                    Issue issues[], int &issueCount) {
    books[0] = {1, "Harry Potter", "J.K. Rowling", "Fantasy", 3, SOURCE_BOUGHT};
    books[1] = {2, "The Hobbit", "J.R.R. Tolkien", "Fantasy", 2, SOURCE_DONATED};
    books[2] = {3, "Clean Code", "Robert Martin", "Programming", 1, SOURCE_BOUGHT};
    bookCount = 3;

    members[0] = {1, "Abdul Hadi", "0300-4444444", 0, 1.0};
    members[1] = {2, "Labiba Aurangzeb", "0301-2222222", 0, 1.0};
    memberCount = 2;

    issues[0] = {1, 1, 1, 12, 2026, 15, 12, 2026, false};
    issueCount = 1;
}

// ---------- Small helpers for checking text ----------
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

// Takes: a string. Returns: true if it is empty or only spaces. Changes: nothing.
bool isBlank(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] != ' ' && s[i] != '\t') return false;
    }
    return true;
}

// Takes: a string. Returns: true if it contains the file delimiter '|'.
// Changes: nothing.
bool containsDelimiter(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == DELIMITER) return true;
    }
    return false;
}

// Takes: a string by value. Returns: the same text without spaces, tabs or
// line-end characters at the start and end. Changes: nothing.
string trimSpaces(string s) {
    int start = 0;
    int end = (int)s.length() - 1;
    while (start <= end && (s[start] == ' ' || s[start] == '\t'
                            || s[start] == '\r' || s[start] == '\n')) {
        start++;
    }
    while (end >= start && (s[end] == ' ' || s[end] == '\t'
                            || s[end] == '\r' || s[end] == '\n')) {
        end--;
    }
    return s.substr(start, end - start + 1);
}

// Takes: a string. Returns: true if it is a valid contact number: only digits,
// '-' and '+', with a length between MIN_CONTACT_LENGTH and MAX_CONTACT_LENGTH.
// Changes: nothing.
bool isValidContact(string s) {
    if ((int)s.length() < MIN_CONTACT_LENGTH || (int)s.length() > MAX_CONTACT_LENGTH) {
        return false;
    }
    for (int i = 0; i < (int)s.length(); i++) {
        bool isDigit = (s[i] >= '0' && s[i] <= '9');
        if (!isDigit && s[i] != '-' && s[i] != '+') return false;
    }
    return true;
}

// Takes: a string. Returns: true if it is exactly SOURCE_BOUGHT or SOURCE_DONATED.
// Changes: nothing.
bool isValidSource(string s) {
    return s == SOURCE_BOUGHT || s == SOURCE_DONATED;
}

// ---------- Checks that return an error message ("" means the input is fine) ----------
// Takes: the field's name (for the message) and the text. Returns: "" if the
// text is not empty, has no '|', and is not too long; otherwise a message.
// Changes: nothing.
string checkText(string fieldName, string s) {
    if (isBlank(s)) {
        return fieldName + " cannot be empty.";
    }
    if (containsDelimiter(s)) {
        return fieldName + " cannot contain the '|' character.";
    }
    if ((int)s.length() > MAX_TEXT_LENGTH) {
        return fieldName + " is too long. Maximum is " + to_string(MAX_TEXT_LENGTH)
               + " characters.";
    }
    return "";
}

// Takes: a contact number. Returns: "" if valid, otherwise a message.
// Changes: nothing.
string checkContact(string s) {
    if (isValidContact(s)) return "";
    return "Contact must be " + to_string(MIN_CONTACT_LENGTH) + " to "
           + to_string(MAX_CONTACT_LENGTH) + " characters, using only digits, '-' and '+'.";
}

// Takes: text typed by the user, the smallest and largest allowed number, and
// an int BY REFERENCE for the answer. Returns: "" if the text is a whole number
// in range (and then fills value), otherwise a message. Changes: value.
string parseWholeNumber(string text, int minValue, int maxValue, int &value) {
    if (!isInteger(text)) {
        return "Please enter a whole number using digits only.";
    }
    int number = stoi(text);
    if (number < minValue || number > maxValue) {
        return "The number must be between " + to_string(minValue) + " and "
               + to_string(maxValue) + ".";
    }
    value = number;
    return "";
}

// ---------- Text searching helpers ----------
// Takes: a string by value (we work on a copy).
// Returns: the same text in lowercase. Changes: nothing.
string toLowerText(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') {
            s[i] = s[i] + ('a' - 'A');   // 'a' and 'A' are 32 apart
        }
    }
    return s;
}

// Takes: the text to look in, and the pattern to look for (both by value).
// Returns: true if the pattern appears anywhere inside the text,
// ignoring upper/lower case. Changes: nothing.
bool containsText(string text, string pattern) {
    text = toLowerText(text);
    pattern = toLowerText(pattern);
    int textLength = text.length();
    int patternLength = pattern.length();
    if (patternLength == 0 || patternLength > textLength) return false;

    // Try every starting position in the text.
    for (int start = 0; start <= textLength - patternLength; start++) {
        bool matches = true;
        for (int j = 0; j < patternLength; j++) {
            if (text[start + j] != pattern[j]) {
                matches = false;
                break;
            }
        }
        if (matches) return true;
    }
    return false;
}

// Takes: three whole numbers by value. Returns: the smallest of them.
// Changes: nothing.
int minOfThree(int a, int b, int c) {
    int smallest = a;
    if (b < smallest) smallest = b;
    if (c < smallest) smallest = c;
    return smallest;
}

// Takes: two strings by value. Returns: the edit distance (Levenshtein
// distance): the fewest single-character changes (insert a letter, delete a
// letter, or replace a letter) needed to turn one string into the other.
// Upper and lower case are treated as the same. Changes: nothing.
// Algorithm: table[i][j] holds the distance between the first i letters of a
// and the first j letters of b. We fill the table one cell at a time.
int editDistance(string a, string b) {
    a = toLowerText(a);
    b = toLowerText(b);
    int lengthA = a.length();
    int lengthB = b.length();
    if (lengthA > MAX_TEXT_LENGTH || lengthB > MAX_TEXT_LENGTH) {
        return MAX_TEXT_LENGTH * 2;   // too long for our table: treat as far apart
    }

    int table[MAX_TEXT_LENGTH + 1][MAX_TEXT_LENGTH + 1];

    // Turning i letters into nothing takes i deletions; nothing into j letters
    // takes j insertions.
    for (int i = 0; i <= lengthA; i++) table[i][0] = i;
    for (int j = 0; j <= lengthB; j++) table[0][j] = j;

    for (int i = 1; i <= lengthA; i++) {
        for (int j = 1; j <= lengthB; j++) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;   // same letter costs 0
            int deleteCost = table[i - 1][j] + 1;
            int insertCost = table[i][j - 1] + 1;
            int replaceCost = table[i - 1][j - 1] + cost;
            table[i][j] = minOfThree(deleteCost, insertCost, replaceCost);
        }
    }
    return table[lengthA][lengthB];
}

// Takes: the search text and a title, both by value.
// Returns: the smallest edit distance between the search text and either the
// whole title or any single word of the title (so "hobit" finds "The Hobbit").
// Changes: nothing.
int bestTitleDistance(string query, string title) {
    int best = editDistance(query, title);
    string word = "";
    for (int i = 0; i <= (int)title.length(); i++) {
        if (i == (int)title.length() || title[i] == ' ') {
            if (word.length() > 0) {
                int d = editDistance(query, word);
                if (d < best) best = d;
            }
            word = "";
        } else {
            word += title[i];
        }
    }
    return best;
}

// ---------- Dates ----------
// Takes: a year. Returns: true if it is a leap year. Changes: nothing.
// Rule: divisible by 4, except century years, which must be divisible by 400.
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// Takes: a month (1 to 12) and a year. Returns: how many days that month has.
// Changes: nothing.
int daysInMonth(int month, int year) {
    if (month == 2) {
        return isLeapYear(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

// Takes: day, month, year by value. Returns: true if the date really exists
// (for example 31/4/2026 does not). Changes: nothing.
bool isValidDate(int day, int month, int year) {
    if (year < MIN_YEAR || year > MAX_YEAR) return false;
    if (month < 1 || month > 12) return false;
    return day >= 1 && day <= daysInMonth(month, year);
}

// Takes: day, month, year by value. Returns: the number of days since
// 1 January of MIN_YEAR (that day counts as 1). Changes: nothing.
int dateToDayCount(int day, int month, int year) {
    int total = 0;
    for (int y = MIN_YEAR; y < year; y++) {          // all full years before
        total += isLeapYear(y) ? 366 : 365;
    }
    for (int m = 1; m < month; m++) {                // all full months this year
        total += daysInMonth(m, year);
    }
    total += day;                                    // days in this month
    return total;
}

// Takes: day, month, year BY REFERENCE (we change them) and a number of days.
// Returns: nothing. Changes: moves the date forward by that many days,
// one day at a time, rolling over to the next month or year when needed.
void addDaysToDate(int &day, int &month, int &year, int daysToAdd) {
    for (int i = 0; i < daysToAdd; i++) {
        day++;
        if (day > daysInMonth(month, year)) {
            day = 1;
            month++;
            if (month > 12) {
                month = 1;
                year++;
            }
        }
    }
}

// ---------- Finding records ----------
// Takes: books array and count by value (we only read), and an ID to find.
// Returns: the position of the book in the array, or -1 if not found.
// Changes: nothing.
int findBookIndex(Book books[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (books[i].id == id) return i;
    }
    return -1;
}

// Takes: members array and count by value (we only read), and an ID to find.
// Returns: the position of the member in the array, or -1 if not found.
// Changes: nothing.
int findMemberIndex(Member members[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (members[i].id == id) return i;
    }
    return -1;
}

// Takes: issues array and count by value, a member ID and a book ID.
// Returns: the position of the issue that member has not returned yet for
// that book, or -1 if there is none. Changes: nothing.
int findActiveIssueIndex(Issue issues[], int issueCount, int memberId, int bookId) {
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].memberId == memberId && issues[i].bookId == bookId
            && !issues[i].returned) {
            return i;
        }
    }
    return -1;
}

// Takes: issues array and count by value, and a book ID.
// Returns: true if someone currently has this book (issue not returned).
// Changes: nothing.
bool bookIsIssued(Issue issues[], int issueCount, int bookId) {
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].bookId == bookId && !issues[i].returned) return true;
    }
    return false;
}

// Takes: issues array and count by value, and a member ID.
// Returns: true if this member currently has a book (issue not returned).
// Changes: nothing.
bool memberHasIssuedBooks(Issue issues[], int issueCount, int memberId) {
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].memberId == memberId && !issues[i].returned) return true;
    }
    return false;
}

// Takes: books array and count by value, and a book ID.
// Returns: the book's title, or "(unknown book)" if it is not found.
// Changes: nothing.
string getBookTitle(Book books[], int bookCount, int bookId) {
    int index = findBookIndex(books, bookCount, bookId);
    if (index == -1) return "(unknown book)";
    return books[index].title;
}

// Takes: members array and count by value, and a member ID.
// Returns: the member's name, or "(unknown member)" if not found.
// Changes: nothing.
string getMemberName(Member members[], int memberCount, int memberId) {
    int index = findMemberIndex(members, memberCount, memberId);
    if (index == -1) return "(unknown member)";
    return members[index].name;
}

// ---------- Fine rules ----------
// Takes: a warning count by value. Returns: the fine multiplier for that many
// warnings. Below WARNING_LIMIT the multiplier is 1.0. At the limit it rises by
// FINE_INCREASE_PERCENT percent of the base rate, and again for each extra
// warning, up to MAX_FINE_MULTIPLIER. Changes: nothing.
double multiplierForWarnings(int warnings) {
    if (warnings < WARNING_LIMIT) {
        return DEFAULT_FINE_MULTIPLIER;
    }
    int steps = warnings - WARNING_LIMIT + 1;
    double multiplier = DEFAULT_FINE_MULTIPLIER
                        + steps * (FINE_INCREASE_PERCENT / 100.0);
    if (multiplier > MAX_FINE_MULTIPLIER) {
        multiplier = MAX_FINE_MULTIPLIER;
    }
    return multiplier;
}

// Takes: days late and the member's multiplier, both by value.
// Returns: the fine in rupees (0 if the book is not late). Changes: nothing.
double calculateFine(int daysLate, double multiplier) {
    if (daysLate <= 0) return 0;
    return daysLate * BASE_FINE_PER_DAY * multiplier;
}

// Takes: one Member BY REFERENCE (we change it) and whether the return was late.
// Returns: nothing. Changes: the member's warnings and fine multiplier.
// A late return adds a warning. An on-time return removes
// WARNING_REDUCTION_ON_TIME warnings (never going below 0).
void updateMemberAfterReturn(Member &m, bool wasLate) {
    if (wasLate) {
        m.warnings++;
    } else {
        m.warnings = m.warnings - WARNING_REDUCTION_ON_TIME;
        if (m.warnings < 0) m.warnings = 0;
    }
    m.fineMultiplier = multiplierForWarnings(m.warnings);
}

// ---------- Reading and writing the data files ----------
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

// Takes: books array and count (count by reference, we change it).
// Returns: number of corrupted lines skipped, or -1 if the file was not found.
// Changes: books, count.
int loadBooks(Book books[], int &count) {
    count = 0;
    int skipped = 0;
    ifstream file(BOOKS_FILE);
    if (!file) return -1;
    string line;
    while (getline(file, line)) {
        if (line.length() == 0) continue;
        string f[MAX_FIELDS];
        int n = splitLine(line, f);
        // A line has 5 fields (older files, no source) or 6 fields (with source).
        if ((n != 5 && n != 6) || count >= MAX_BOOKS || !isInteger(f[0]) || !isInteger(f[4])
            || f[1] == "" || f[2] == "" || f[3] == "" || (n == 6 && !isValidSource(f[5]))) {
            skipped++;
            continue;
        }
        books[count].id = stoi(f[0]);
        books[count].title = f[1];
        books[count].author = f[2];
        books[count].category = f[3];
        books[count].copiesAvailable = stoi(f[4]);
        books[count].source = (n == 6) ? f[5] : SOURCE_BOUGHT;   // old files count as bought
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
    if (!file) return -1;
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
    if (!file) return -1;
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

// Takes: books array and count by value (we only read them).
// Returns: true if the file was written. Changes: books.txt on disk.
bool saveBooks(Book books[], int count) {
    ofstream file(BOOKS_FILE);
    if (!file) return false;
    for (int i = 0; i < count; i++) {
        file << books[i].id << DELIMITER << books[i].title << DELIMITER
             << books[i].author << DELIMITER << books[i].category << DELIMITER
             << books[i].copiesAvailable << DELIMITER << books[i].source << endl;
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

// Loads all three files. Changes: all arrays and counts.
// Returns: a message to show the user (empty if there is nothing to report):
// which files were not found and how many corrupted lines were skipped.
string loadData(Book books[], int &bookCount, Member members[], int &memberCount,
                Issue issues[], int &issueCount) {
    string message = "";
    int skipped = 0;

    int result = loadBooks(books, bookCount);
    if (result == -1) message += "books.txt not found, starting with no books.\n";
    else skipped += result;

    result = loadMembers(members, memberCount);
    if (result == -1) message += "members.txt not found, starting with no members.\n";
    else skipped += result;

    result = loadIssues(issues, issueCount);
    if (result == -1) message += "issues.txt not found, starting with no issues.\n";
    else skipped += result;

    if (skipped > 0) {
        message += "Warning: " + to_string(skipped) + " corrupted line(s) skipped.\n";
    }
    return message;
}

// Saves all three files. Returns: true only if all three were written.
// Changes: the three files on disk.
bool saveData(Book books[], int bookCount, Member members[], int memberCount,
              Issue issues[], int issueCount) {
    bool ok = saveBooks(books, bookCount);
    ok = saveMembers(members, memberCount) && ok;
    ok = saveIssues(issues, issueCount) && ok;
    return ok;
}

// What every program does at start-up: load the files; if there was no data at
// all, load the sample data and save it. Returns: a message to show the user.
// Changes: all arrays and counts (and the files, when sample data is saved).
string loadOrCreateData(Book books[], int &bookCount, Member members[], int &memberCount,
                        Issue issues[], int &issueCount) {
    string message = loadData(books, bookCount, members, memberCount, issues, issueCount);
    if (bookCount == 0 && memberCount == 0 && issueCount == 0) {
        message += "No saved data found. Loading sample data and saving it.\n";
        loadSampleData(books, bookCount, members, memberCount, issues, issueCount);
        if (!saveData(books, bookCount, members, memberCount, issues, issueCount)) {
            message += SAVE_ERROR_MESSAGE + "\n";
        }
    }
    return message;
}

// ---------- Books: actions ----------
// Takes: books array and count by value, and a new ID.
// Returns: "" if a book with this ID can be added, otherwise a message
// (the list is full, the ID is out of range, or the ID is already used).
// Changes: nothing.
string checkNewBookId(Book books[], int bookCount, int id) {
    if (bookCount >= MAX_BOOKS) {
        return "The library is full. Cannot add more books.";
    }
    if (id < 1 || id > MAX_ID) {
        return "Book ID must be between 1 and " + to_string(MAX_ID) + ".";
    }
    if (findBookIndex(books, bookCount, id) != -1) {
        return "A book with ID " + to_string(id) + " already exists. Nothing added.";
    }
    return "";
}

// Takes: the five book fields by value. Returns: "" if they are all valid,
// otherwise a message about the first problem. Changes: nothing.
string checkBookFields(string title, string author, string category, int copies,
                       string source) {
    string error = checkText("Title", title);
    if (error != "") return error;
    error = checkText("Author", author);
    if (error != "") return error;
    error = checkText("Category", category);
    if (error != "") return error;
    if (copies < 0 || copies > MAX_COPIES) {
        return "Copies must be between 0 and " + to_string(MAX_COPIES) + ".";
    }
    if (!isValidSource(source)) {
        return "Source must be " + SOURCE_BOUGHT + " or " + SOURCE_DONATED + ".";
    }
    return "";
}

// Takes: books array and bookCount BY REFERENCE (a book is added), and the
// new book's details. Returns: "" on success, otherwise a message.
// Changes: books array and bookCount.
string addBookRecord(Book books[], int &bookCount, int id, string title,
                     string author, string category, int copies,
                     string source = SOURCE_BOUGHT) {
    string error = checkNewBookId(books, bookCount, id);
    if (error != "") return error;
    error = checkBookFields(title, author, category, copies, source);
    if (error != "") return error;

    books[bookCount].id = id;
    books[bookCount].title = title;
    books[bookCount].author = author;
    books[bookCount].category = category;
    books[bookCount].copiesAvailable = copies;
    books[bookCount].source = source;
    bookCount++;
    return "";
}

// Takes: books array (changed in place), the count by value, the ID of the
// book to change, and its new details (source "" keeps the old one). Returns:
// "" on success, otherwise a message. Changes: that book's title, author,
// category, copies and source.
string updateBookRecord(Book books[], int bookCount, int id, string title,
                        string author, string category, int copies,
                        string source = "") {
    int index = findBookIndex(books, bookCount, id);
    if (index == -1) {
        return "No book with ID " + to_string(id) + " found.";
    }
    if (source == "") source = books[index].source;   // no source given: keep the old one
    string error = checkBookFields(title, author, category, copies, source);
    if (error != "") return error;

    books[index].title = title;
    books[index].author = author;
    books[index].category = category;
    books[index].copiesAvailable = copies;
    books[index].source = source;
    return "";
}

// Takes: books array and bookCount BY REFERENCE (a book is removed), the issues
// array and count by value (we only read them), and the ID to delete.
// Returns: "" on success, otherwise a message. Changes: books and bookCount.
string deleteBookRecord(Book books[], int &bookCount, Issue issues[], int issueCount,
                        int id) {
    int index = findBookIndex(books, bookCount, id);
    if (index == -1) {
        return "No book with ID " + to_string(id) + " found.";
    }
    if (bookIsIssued(issues, issueCount, id)) {
        return "This book is currently issued. Cannot delete it.";
    }
    // Move every later book one place to the left to close the gap.
    for (int i = index; i < bookCount - 1; i++) {
        books[i] = books[i + 1];
    }
    bookCount--;
    return "";
}

// ---------- Members: actions ----------
// Takes: members array and count by value, and a new ID.
// Returns: "" if a member with this ID can be registered, otherwise a message.
// Changes: nothing.
string checkNewMemberId(Member members[], int memberCount, int id) {
    if (memberCount >= MAX_MEMBERS) {
        return "Member list is full. Cannot register more members.";
    }
    if (id < 1 || id > MAX_ID) {
        return "Member ID must be between 1 and " + to_string(MAX_ID) + ".";
    }
    if (findMemberIndex(members, memberCount, id) != -1) {
        return "A member with ID " + to_string(id) + " already exists. Nothing added.";
    }
    return "";
}

// Takes: the member's name and contact by value. Returns: "" if both are valid,
// otherwise a message. Changes: nothing.
string checkMemberFields(string name, string contact) {
    string error = checkText("Name", name);
    if (error != "") return error;
    return checkContact(contact);
}

// Takes: members array and memberCount BY REFERENCE (a member is added), and
// the new member's details. Returns: "" on success, otherwise a message.
// Changes: members array and memberCount. A new member starts with 0 warnings
// and the normal fine multiplier.
string registerMemberRecord(Member members[], int &memberCount, int id, string name,
                            string contact) {
    string error = checkNewMemberId(members, memberCount, id);
    if (error != "") return error;
    error = checkMemberFields(name, contact);
    if (error != "") return error;

    members[memberCount].id = id;
    members[memberCount].name = name;
    members[memberCount].contact = contact;
    members[memberCount].warnings = 0;
    members[memberCount].fineMultiplier = DEFAULT_FINE_MULTIPLIER;
    memberCount++;
    return "";
}

// Takes: members array (changed in place), the count by value, the ID of the
// member to change, and the new name and contact. Returns: "" on success,
// otherwise a message. Changes: that member's name and contact. Warnings and
// the fine multiplier are not edited here; the fine rules do that.
string updateMemberRecord(Member members[], int memberCount, int id, string name,
                          string contact) {
    int index = findMemberIndex(members, memberCount, id);
    if (index == -1) {
        return "No member with ID " + to_string(id) + " found.";
    }
    string error = checkMemberFields(name, contact);
    if (error != "") return error;

    members[index].name = name;
    members[index].contact = contact;
    return "";
}

// Takes: members array and memberCount BY REFERENCE (a member is removed), the
// issues array and count by value (we only read them), and the ID to delete.
// Returns: "" on success, otherwise a message. Changes: members and memberCount.
string deleteMemberRecord(Member members[], int &memberCount, Issue issues[],
                          int issueCount, int id) {
    int index = findMemberIndex(members, memberCount, id);
    if (index == -1) {
        return "No member with ID " + to_string(id) + " found.";
    }
    if (memberHasIssuedBooks(issues, issueCount, id)) {
        return "This member still has books issued. Cannot delete.";
    }
    // Move every later member one place to the left to close the gap.
    for (int i = index; i < memberCount - 1; i++) {
        members[i] = members[i + 1];
    }
    memberCount--;
    return "";
}

// ---------- Issue and return: actions ----------
// Takes: all data by value (we only read it), a member ID and a book ID.
// Returns: "" if the book can be issued to the member, otherwise a message.
// Changes: nothing.
string checkCanIssue(Book books[], int bookCount, Member members[], int memberCount,
                     Issue issues[], int issueCount, int memberId, int bookId) {
    if (issueCount >= MAX_ISSUES) {
        return "The issue records are full. Cannot issue more books.";
    }
    if (findMemberIndex(members, memberCount, memberId) == -1) {
        return "No member with ID " + to_string(memberId) + " found.";
    }
    int bookIndex = findBookIndex(books, bookCount, bookId);
    if (bookIndex == -1) {
        return "No book with ID " + to_string(bookId) + " found.";
    }
    if (books[bookIndex].copiesAvailable <= 0) {
        return "No copies of this book are available right now.";
    }
    if (findActiveIssueIndex(issues, issueCount, memberId, bookId) != -1) {
        return "This member already has this book. Cannot issue it again.";
    }
    return "";
}

// Takes: books, members and issues arrays; the book and member counts by value;
// issueCount BY REFERENCE (a new issue is added); the member ID, book ID and
// today's date; and the due date BY REFERENCE (we fill it).
// Returns: "" on success, otherwise a message.
// Changes: one book's copies, the issues array, issueCount and the due date.
string issueBookRecord(Book books[], int bookCount, Member members[], int memberCount,
                       Issue issues[], int &issueCount, int memberId, int bookId,
                       int day, int month, int year,
                       int &dueDay, int &dueMonth, int &dueYear) {
    string error = checkCanIssue(books, bookCount, members, memberCount, issues,
                                 issueCount, memberId, bookId);
    if (error != "") return error;
    if (!isValidDate(day, month, year)) {
        return "That date does not exist.";
    }

    dueDay = day;
    dueMonth = month;
    dueYear = year;
    addDaysToDate(dueDay, dueMonth, dueYear, LOAN_DAYS);

    issues[issueCount].memberId = memberId;
    issues[issueCount].bookId = bookId;
    issues[issueCount].issueDay = day;
    issues[issueCount].issueMonth = month;
    issues[issueCount].issueYear = year;
    issues[issueCount].dueDay = dueDay;
    issues[issueCount].dueMonth = dueMonth;
    issues[issueCount].dueYear = dueYear;
    issues[issueCount].returned = false;
    issueCount++;

    int bookIndex = findBookIndex(books, bookCount, bookId);
    books[bookIndex].copiesAvailable--;
    return "";
}

// Takes: issues array and count by value, a member ID and a book ID.
// Returns: "" if that member has that book out, otherwise a message.
// Changes: nothing.
string checkCanReturn(Issue issues[], int issueCount, int memberId, int bookId) {
    if (findActiveIssueIndex(issues, issueCount, memberId, bookId) == -1) {
        return "No active issue found for that member and book.";
    }
    return "";
}

// Takes: books, members and issues arrays (changed in place), the counts by
// value, the member ID, book ID and today's date, and a ReturnResult BY
// REFERENCE (we fill it). Returns: "" on success, otherwise a message.
// Changes: marks the issue as returned, adds one copy back, updates the
// member's warnings and fine multiplier, and fills result.
// The fine is worked out BEFORE the member is updated, so a member is charged
// at the rate they had when they returned the book.
string returnBookRecord(Book books[], int bookCount, Member members[], int memberCount,
                        Issue issues[], int issueCount, int memberId, int bookId,
                        int day, int month, int year, ReturnResult &result) {
    int issueIndex = findActiveIssueIndex(issues, issueCount, memberId, bookId);
    if (issueIndex == -1) {
        return "No active issue found for that member and book.";
    }
    if (!isValidDate(day, month, year)) {
        return "That date does not exist.";
    }

    int returnCount = dateToDayCount(day, month, year);
    int issuedCount = dateToDayCount(issues[issueIndex].issueDay,
                                     issues[issueIndex].issueMonth,
                                     issues[issueIndex].issueYear);
    if (returnCount < issuedCount) {
        return "The return date cannot be before the issue date. Nothing changed.";
    }
    int dueCount = dateToDayCount(issues[issueIndex].dueDay,
                                  issues[issueIndex].dueMonth,
                                  issues[issueIndex].dueYear);
    int daysLate = returnCount - dueCount;

    issues[issueIndex].returned = true;
    int bookIndex = findBookIndex(books, bookCount, bookId);
    if (bookIndex != -1) {
        books[bookIndex].copiesAvailable++;
    }

    result.memberFound = false;
    result.wasLate = (daysLate > 0);
    result.daysLate = daysLate;
    result.fine = 0;
    result.multiplierUsed = DEFAULT_FINE_MULTIPLIER;
    result.warningsBefore = 0;
    result.warningsAfter = 0;
    result.newMultiplier = DEFAULT_FINE_MULTIPLIER;

    int memberIndex = findMemberIndex(members, memberCount, memberId);
    if (memberIndex != -1) {
        result.memberFound = true;
        result.warningsBefore = members[memberIndex].warnings;
        result.multiplierUsed = multiplierForWarnings(result.warningsBefore);
        if (result.wasLate) {
            result.fine = calculateFine(daysLate, result.multiplierUsed);
        }
        updateMemberAfterReturn(members[memberIndex], result.wasLate);
        result.warningsAfter = members[memberIndex].warnings;
        result.newMultiplier = members[memberIndex].fineMultiplier;
    }
    return "";
}

// ---------- Searching, sorting and reports ----------
// Takes: books array and count by value, the text to look for, true to search
// titles or false to search authors, and an array to fill (matches).
// Returns: how many books matched. Changes: matches[] gets the position of
// each matching book.
int findBooksByText(Book books[], int bookCount, string pattern, bool searchTitle,
                    int matches[]) {
    int found = 0;
    for (int i = 0; i < bookCount; i++) {
        string field = searchTitle ? books[i].title : books[i].author;
        if (containsText(field, pattern)) {
            matches[found] = i;
            found++;
        }
    }
    return found;
}

// Takes: the fuzzy search text. Returns: "" if it is long enough, otherwise a
// message. Changes: nothing.
string checkFuzzyQuery(string query) {
    if ((int)query.length() < MIN_FUZZY_QUERY_LENGTH) {
        return "Please type at least " + to_string(MIN_FUZZY_QUERY_LENGTH)
               + " characters.";
    }
    return "";
}

// Takes: books array and count by value, the search text, and two arrays to
// fill. Returns: how many books are close matches (within MAX_EDIT_DISTANCE
// typos). Changes: matchIndex[] gets the position of each matching book and
// matchDistance[] how many typos away it is, closest first.
int findBooksFuzzy(Book books[], int bookCount, string query, int matchIndex[],
                   int matchDistance[]) {
    int matchCount = 0;
    for (int i = 0; i < bookCount; i++) {
        int d = bestTitleDistance(query, books[i].title);
        if (d <= MAX_EDIT_DISTANCE) {
            matchIndex[matchCount] = i;
            matchDistance[matchCount] = d;
            matchCount++;
        }
    }

    // Bubble sort the matches so the closest (smallest distance) come first.
    for (int pass = 0; pass < matchCount - 1; pass++) {
        for (int i = 0; i < matchCount - 1 - pass; i++) {
            if (matchDistance[i] > matchDistance[i + 1]) {
                int tempDistance = matchDistance[i];
                matchDistance[i] = matchDistance[i + 1];
                matchDistance[i + 1] = tempDistance;
                int tempIndex = matchIndex[i];
                matchIndex[i] = matchIndex[i + 1];
                matchIndex[i + 1] = tempIndex;
            }
        }
    }
    return matchCount;
}

// Takes: two books by value and a sort mode.
// Returns: true if a should come AFTER b (they are in the wrong order).
// Changes: nothing.
bool booksOutOfOrder(Book a, Book b, int mode) {
    if (mode == SORT_BY_TITLE) {
        return toLowerText(a.title) > toLowerText(b.title);
    }
    // Availability: more copies first, so a is wrong if it has fewer copies.
    return a.copiesAvailable < b.copiesAvailable;
}

// Takes: an array and its count, and a sort mode. The array is changed in
// place. Returns: nothing. Changes: the order of the array.
// Algorithm: bubble sort. Compare neighbours and swap them if they are in the
// wrong order. After each pass the last unsorted item is in its final place.
void bubbleSortBooks(Book arr[], int count, int mode) {
    for (int pass = 0; pass < count - 1; pass++) {
        for (int i = 0; i < count - 1 - pass; i++) {
            if (booksOutOfOrder(arr[i], arr[i + 1], mode)) {
                Book temp = arr[i];
                arr[i] = arr[i + 1];
                arr[i + 1] = temp;
            }
        }
    }
}

// Takes: books array and count by value, a sort mode, and an array to fill.
// Returns: nothing. Changes: sorted[] gets a sorted COPY of the books, so the
// real list (and the saved order) is not disturbed.
void sortedBooksCopy(Book books[], int bookCount, int mode, Book sorted[]) {
    for (int i = 0; i < bookCount; i++) {
        sorted[i] = books[i];
    }
    bubbleSortBooks(sorted, bookCount, mode);
}

// Takes: issues array and count by value, and an array to fill.
// Returns: how many issues have not been returned. Changes: indexes[] gets
// the position of each of them.
int findActiveIssues(Issue issues[], int issueCount, int indexes[]) {
    int found = 0;
    for (int i = 0; i < issueCount; i++) {
        if (!issues[i].returned) {
            indexes[found] = i;
            found++;
        }
    }
    return found;
}

// Takes: issues array and count by value, today's date, and two arrays to fill.
// Returns: how many unreturned issues are overdue (due date before today; a
// book due today is not overdue). Changes: indexes[] gets the position of each
// overdue issue and daysOverdue[] how many days overdue it is.
int findOverdueIssues(Issue issues[], int issueCount, int day, int month, int year,
                      int indexes[], int daysOverdue[]) {
    int todayCount = dateToDayCount(day, month, year);
    int found = 0;
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].returned) continue;
        int dueCount = dateToDayCount(issues[i].dueDay, issues[i].dueMonth,
                                      issues[i].dueYear);
        int late = todayCount - dueCount;
        if (late > 0) {
            indexes[found] = i;
            daysOverdue[found] = late;
            found++;
        }
    }
    return found;
}

// ---------- Waitlist (reservations) ----------
// Takes: reservations array and count by value, and a book ID.
// Returns: how many members are waiting for that book. Changes: nothing.
int queueLength(Reservation reservations[], int reservationCount, int bookId) {
    int length = 0;
    for (int i = 0; i < reservationCount; i++) {
        if (reservations[i].bookId == bookId) length++;
    }
    return length;
}

// Takes: reservations array and count by value, a member ID and a book ID.
// Returns: the member's place in that book's line (1 = front), or 0 if the
// member is not waiting for that book. Changes: nothing.
int queuePosition(Reservation reservations[], int reservationCount, int memberId,
                  int bookId) {
    int place = 0;
    for (int i = 0; i < reservationCount; i++) {
        if (reservations[i].bookId == bookId) {
            place++;
            if (reservations[i].memberId == memberId) return place;
        }
    }
    return 0;
}

// Takes: reservations array and count by value, and a book ID.
// Returns: the member ID at the front of that book's line, or 0 if nobody is
// waiting. Changes: nothing.
int frontOfQueue(Reservation reservations[], int reservationCount, int bookId) {
    for (int i = 0; i < reservationCount; i++) {
        if (reservations[i].bookId == bookId) return reservations[i].memberId;
    }
    return 0;
}

// Takes: reservations array (changed in place), the count BY REFERENCE (one
// entry is removed), a member ID and a book ID. Returns: true if that member
// was waiting for that book and has now been removed. Changes: the array
// and the count.
bool removeReservation(Reservation reservations[], int &reservationCount, int memberId,
                       int bookId) {
    for (int i = 0; i < reservationCount; i++) {
        if (reservations[i].memberId == memberId && reservations[i].bookId == bookId) {
            // Move every later entry one place to the left to close the gap.
            for (int j = i; j < reservationCount - 1; j++) {
                reservations[j] = reservations[j + 1];
            }
            reservationCount--;
            return true;
        }
    }
    return false;
}

// Takes: reservations array and count BY REFERENCE, and a book ID.
// Returns: nothing. Changes: removes every reservation for that book (used
// when the book is deleted).
void removeReservationsForBook(Reservation reservations[], int &reservationCount,
                               int bookId) {
    int kept = 0;
    for (int i = 0; i < reservationCount; i++) {
        if (reservations[i].bookId != bookId) {
            reservations[kept] = reservations[i];
            kept++;
        }
    }
    reservationCount = kept;
}

// Takes: reservations array and count BY REFERENCE, and a member ID.
// Returns: nothing. Changes: removes every reservation made by that member
// (used when the member is deleted).
void removeReservationsForMember(Reservation reservations[], int &reservationCount,
                                 int memberId) {
    int kept = 0;
    for (int i = 0; i < reservationCount; i++) {
        if (reservations[i].memberId != memberId) {
            reservations[kept] = reservations[i];
            kept++;
        }
    }
    reservationCount = kept;
}

// Takes: all data by value (we only read it), a member ID and a book ID.
// Returns: "" if the member may join the book's waiting line, otherwise a
// message. Changes: nothing.
// A member may only wait when there is no spare copy: copies that are free but
// already promised to people in the line do not count as spare.
string checkCanReserve(Book books[], int bookCount, Member members[], int memberCount,
                       Issue issues[], int issueCount, Reservation reservations[],
                       int reservationCount, int memberId, int bookId) {
    if (reservationCount >= MAX_RESERVATIONS) {
        return "The waitlist is full. Cannot add more reservations.";
    }
    if (findMemberIndex(members, memberCount, memberId) == -1) {
        return "No member with ID " + to_string(memberId) + " found.";
    }
    int bookIndex = findBookIndex(books, bookCount, bookId);
    if (bookIndex == -1) {
        return "No book with ID " + to_string(bookId) + " found.";
    }
    if (findActiveIssueIndex(issues, issueCount, memberId, bookId) != -1) {
        return "This member already has this book.";
    }
    if (queuePosition(reservations, reservationCount, memberId, bookId) != 0) {
        return "This member is already waiting for this book.";
    }
    int waiting = queueLength(reservations, reservationCount, bookId);
    if (books[bookIndex].copiesAvailable > waiting) {
        return "A copy is available, so there is no need to wait. Issue the book instead.";
    }
    return "";
}

// Takes: the reservations array and reservationCount BY REFERENCE (one is
// added), the other data by value, and the member and book IDs.
// Returns: "" on success, otherwise a message. Changes: the reservations
// array and its count. The new member goes to the back of the line.
string reserveBookRecord(Book books[], int bookCount, Member members[], int memberCount,
                         Issue issues[], int issueCount, Reservation reservations[],
                         int &reservationCount, int memberId, int bookId) {
    string error = checkCanReserve(books, bookCount, members, memberCount, issues,
                                   issueCount, reservations, reservationCount,
                                   memberId, bookId);
    if (error != "") return error;

    reservations[reservationCount].memberId = memberId;
    reservations[reservationCount].bookId = bookId;
    reservationCount++;
    return "";
}

// Takes: reservations array and count BY REFERENCE, a member ID and a book ID.
// Returns: "" on success, otherwise a message. Changes: removes that member
// from that book's line.
string cancelReservationRecord(Reservation reservations[], int &reservationCount,
                               int memberId, int bookId) {
    if (!removeReservation(reservations, reservationCount, memberId, bookId)) {
        return "That member is not waiting for that book.";
    }
    return "";
}

// Takes: all data by value (we only read it), a member ID and a book ID.
// Returns: "" if the waiting line allows this issue, otherwise a message.
// Changes: nothing.
// Rule: free copies are held for the people in the line. A member may take a
// copy if they are among the first N in the line (N = free copies), or if
// there are more free copies than people waiting. Call this after
// checkCanIssue, so the book is known to exist and to have a copy.
string checkQueueAllowsIssue(Book books[], int bookCount, Member members[],
                             int memberCount, Reservation reservations[],
                             int reservationCount, int memberId, int bookId) {
    int bookIndex = findBookIndex(books, bookCount, bookId);
    if (bookIndex == -1) return "";
    int waiting = queueLength(reservations, reservationCount, bookId);
    if (waiting == 0) return "";

    int copies = books[bookIndex].copiesAvailable;
    int place = queuePosition(reservations, reservationCount, memberId, bookId);
    if (place > 0 && place <= copies) return "";
    if (copies > waiting) return "";

    int frontId = frontOfQueue(reservations, reservationCount, bookId);
    return "The free copy is held for the waitlist. Next in line: "
           + getMemberName(members, memberCount, frontId) + " (ID "
           + to_string(frontId) + ").";
}

// ---------- Reading and writing the reservations file ----------
// File format (data/reservations.txt): one reservation per line,
//   memberId|bookId
// The order of the lines is the order of the waiting lines.
// Takes: reservations array and count BY REFERENCE. Returns: the number of
// corrupted lines skipped, or -1 if the file was not found.
// Changes: reservations, count.
int loadReservations(Reservation reservations[], int &count) {
    count = 0;
    int skipped = 0;
    ifstream file(RESERVATIONS_FILE);
    if (!file) return -1;
    string line;
    while (getline(file, line)) {
        if (line.length() == 0) continue;
        string f[MAX_FIELDS];
        int n = splitLine(line, f);
        if (n != 2 || count >= MAX_RESERVATIONS || !isInteger(f[0]) || !isInteger(f[1])) {
            skipped++;
            continue;
        }
        reservations[count].memberId = stoi(f[0]);
        reservations[count].bookId = stoi(f[1]);
        count++;
    }
    file.close();
    return skipped;
}

// Takes: reservations array and count by value. Returns: true if the file was
// written. Changes: reservations.txt on disk.
bool saveReservations(Reservation reservations[], int count) {
    ofstream file(RESERVATIONS_FILE);
    if (!file) return false;
    for (int i = 0; i < count; i++) {
        file << reservations[i].memberId << DELIMITER << reservations[i].bookId << endl;
    }
    file.close();
    return true;
}

// ---------- Recommendations ----------
// Takes: books array and count by value, issues array and count by value, a
// member ID, and two arrays to fill. Returns: how many books are recommended.
// Changes: resultIndex[] gets the position of each recommended book and
// reasons[] a short sentence saying why, best first.
// Rule: look at every book this member has ever borrowed (returned or not).
// Suggest a book they have NOT borrowed if it has the same author (2 points)
// and/or the same category (1 point) as one they have borrowed.
int recommendBooks(Book books[], int bookCount, Issue issues[], int issueCount,
                   int memberId, int resultIndex[], string reasons[]) {
    // borrowed[i] is true if the member has ever borrowed books[i].
    bool borrowed[MAX_BOOKS];
    for (int i = 0; i < bookCount; i++) borrowed[i] = false;
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].memberId == memberId) {
            int index = findBookIndex(books, bookCount, issues[i].bookId);
            if (index != -1) borrowed[index] = true;
        }
    }

    int scores[MAX_BOOKS];
    int found = 0;
    for (int i = 0; i < bookCount; i++) {
        if (borrowed[i]) continue;
        bool sameAuthor = false, sameCategory = false;
        string authorTitle = "";    // the borrowed book that shares the author
        for (int j = 0; j < bookCount; j++) {
            if (!borrowed[j]) continue;
            if (!sameAuthor && toLowerText(books[i].author) == toLowerText(books[j].author)) {
                sameAuthor = true;
                authorTitle = books[j].title;
            }
            if (toLowerText(books[i].category) == toLowerText(books[j].category)) {
                sameCategory = true;
            }
        }
        int score = (sameAuthor ? 2 : 0) + (sameCategory ? 1 : 0);
        if (score == 0) continue;

        string reason = "";
        if (sameAuthor) reason = "Same author as " + authorTitle;
        if (sameAuthor && sameCategory) reason += "; ";
        if (sameCategory) reason += "same category (" + books[i].category + ")";
        // Make the first letter a capital if the sentence starts with "same".
        if (!sameAuthor) reason[0] = 'S';

        resultIndex[found] = i;
        scores[found] = score;
        reasons[found] = reason;
        found++;
    }

    // Bubble sort: highest score first (swap all three arrays together).
    for (int pass = 0; pass < found - 1; pass++) {
        for (int i = 0; i < found - 1 - pass; i++) {
            if (scores[i] < scores[i + 1]) {
                int tempScore = scores[i];
                scores[i] = scores[i + 1];
                scores[i + 1] = tempScore;
                int tempIndex = resultIndex[i];
                resultIndex[i] = resultIndex[i + 1];
                resultIndex[i + 1] = tempIndex;
                string tempReason = reasons[i];
                reasons[i] = reasons[i + 1];
                reasons[i + 1] = tempReason;
            }
        }
    }
    return found;
}

#endif
