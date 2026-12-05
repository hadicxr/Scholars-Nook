#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

// ---------- Constants ----------
const int MAX_BOOKS = 100;
const int MAX_MEMBERS = 100;
const int MAX_ISSUES = 500;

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

    members[0] = {1, "Abdul Hadi", "0300-4444444", 0, 1.0};
    members[1] = {2, "Labiba Aurangzeb", "0301-2222222", 0, 1.0};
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

// ---------- Input helpers (used by every module) ----------
// Takes: nothing. Returns: one line typed by the user. Changes: nothing.
// If the input stream ends (no more input), the program exits cleanly
// instead of looping forever.
string readLine() {
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput ended. Exiting." << endl;
        exit(0);
    }
    return line;
}

// Takes: a prompt, and the smallest and largest allowed number.
// Returns: a valid whole number. Keeps asking until the input is valid.
int readInt(string prompt, int minValue, int maxValue) {
    while (true) {
        cout << prompt;
        string s = readLine();
        if (!isInteger(s)) {
            cout << "Please enter a whole number using digits only." << endl;
            continue;
        }
        int value = stoi(s);
        if (value < minValue || value > maxValue) {
            cout << "The number must be between " << minValue
                 << " and " << maxValue << "." << endl;
            continue;
        }
        return value;
    }
}

// Takes: a prompt. Returns: text that is not empty, has no '|', and is not
// too long. Keeps asking until the input is valid.
string readText(string prompt) {
    while (true) {
        cout << prompt;
        string s = readLine();
        if (isBlank(s)) {
            cout << "This field cannot be empty." << endl;
        } else if (containsDelimiter(s)) {
            cout << "This field cannot contain the '|' character." << endl;
        } else if ((int)s.length() > MAX_TEXT_LENGTH) {
            cout << "Too long. Maximum is " << MAX_TEXT_LENGTH
                 << " characters." << endl;
        } else {
            return s;
        }
    }
}

// ---------- Helpers for reading files ----------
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

// ---------- Books module ----------
// Takes: books array and count by value (we only read), and an ID to find.
// Returns: the position of the book in the array, or -1 if not found.
// Changes: nothing.
int findBookIndex(Book books[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (books[i].id == id) return i;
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

// Takes: books array and bookCount BY REFERENCE (a book is added).
// Returns: nothing. Changes: books array and bookCount.
void addBook(Book books[], int &bookCount) {
    if (bookCount >= MAX_BOOKS) {
        cout << "The library is full. Cannot add more books." << endl;
        return;
    }
    cout << "\n--- Add Book ---" << endl;
    int id = readInt("Book ID (1 to " + to_string(MAX_ID) + "): ", 1, MAX_ID);
    if (findBookIndex(books, bookCount, id) != -1) {
        cout << "A book with ID " << id << " already exists. Nothing added." << endl;
        return;
    }
    string title = readText("Title: ");
    string author = readText("Author: ");
    string category = readText("Category: ");
    int copies = readInt("Copies available (0 to " + to_string(MAX_COPIES) + "): ",
                         0, MAX_COPIES);

    books[bookCount].id = id;
    books[bookCount].title = title;
    books[bookCount].author = author;
    books[bookCount].category = category;
    books[bookCount].copiesAvailable = copies;
    bookCount++;
    cout << "Book added." << endl;
}

// Takes: books array and count by value (we only read them).
// Returns: nothing. Changes: nothing (prints the list).
void viewBooks(Book books[], int bookCount) {
    cout << "\n--- All Books ---" << endl;
    if (bookCount == 0) {
        cout << "No books in the library yet." << endl;
        return;
    }
    for (int i = 0; i < bookCount; i++) {
        printBook(books[i]);
    }
}

// Takes: books array (arrays are changed in place) and count by value.
// Returns: nothing. Changes: one field of one book.
void updateBook(Book books[], int bookCount) {
    cout << "\n--- Update Book ---" << endl;
    if (bookCount == 0) {
        cout << "No books to update." << endl;
        return;
    }
    int id = readInt("Book ID to update: ", 1, MAX_ID);
    int index = findBookIndex(books, bookCount, id);
    if (index == -1) {
        cout << "No book with ID " << id << " found." << endl;
        return;
    }
    cout << "Current record: ";
    printBook(books[index]);
    cout << "1. Title\n2. Author\n3. Category\n4. Copies available\n0. Cancel" << endl;
    int choice = readInt("What do you want to change? ", 0, 4);

    if (choice == 1) {
        books[index].title = readText("New title: ");
    } else if (choice == 2) {
        books[index].author = readText("New author: ");
    } else if (choice == 3) {
        books[index].category = readText("New category: ");
    } else if (choice == 4) {
        books[index].copiesAvailable = readInt(
            "New copies available (0 to " + to_string(MAX_COPIES) + "): ",
            0, MAX_COPIES);
    } else {
        cout << "Update cancelled." << endl;
        return;
    }
    cout << "Book updated." << endl;
}

// Takes: books array and bookCount BY REFERENCE (a book is removed),
// and the issues array and count by value (we only read them).
// Returns: nothing. Changes: books array and bookCount.
void deleteBook(Book books[], int &bookCount, Issue issues[], int issueCount) {
    cout << "\n--- Delete Book ---" << endl;
    if (bookCount == 0) {
        cout << "No books to delete." << endl;
        return;
    }
    int id = readInt("Book ID to delete: ", 1, MAX_ID);
    int index = findBookIndex(books, bookCount, id);
    if (index == -1) {
        cout << "No book with ID " << id << " found." << endl;
        return;
    }
    if (bookIsIssued(issues, issueCount, id)) {
        cout << "This book is currently issued. Cannot delete it." << endl;
        return;
    }
    // Move every later book one place to the left to close the gap.
    for (int i = index; i < bookCount - 1; i++) {
        books[i] = books[i + 1];
    }
    bookCount--;
    cout << "Book deleted." << endl;
}

// Takes: all book data. Shows the books menu until the user chooses 0.
// Changes: books and bookCount (through the functions it calls).
void booksMenu(Book books[], int &bookCount, Issue issues[], int issueCount) {
    while (true) {
        cout << "\n=== Books Menu ===" << endl;
        cout << "1. Add book\n2. View all books\n3. Update book\n"
             << "4. Delete book\n0. Back" << endl;
        int choice = readInt("Choose: ", 0, 4);
        if (choice == 1) addBook(books, bookCount);
        else if (choice == 2) viewBooks(books, bookCount);
        else if (choice == 3) updateBook(books, bookCount);
        else if (choice == 4) deleteBook(books, bookCount, issues, issueCount);
        else return;
    }
}

// ---------- Search and sort module ----------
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

// Takes: books array and count by value (we only read them).
// Returns: nothing. Changes: nothing (prints the book with the given ID).
void searchBooksById(Book books[], int bookCount) {
    cout << "\n--- Search by ID ---" << endl;
    int id = readInt("Book ID: ", 1, MAX_ID);
    int index = findBookIndex(books, bookCount, id);
    if (index == -1) {
        cout << "No book with ID " << id << " found." << endl;
    } else {
        printBook(books[index]);
    }
}

// Takes: books array and count by value, and a mode: true searches titles,
// false searches authors. Returns: nothing. Changes: nothing (prints matches).
void searchBooksByText(Book books[], int bookCount, bool searchTitle) {
    if (searchTitle) {
        cout << "\n--- Search by Title ---" << endl;
    } else {
        cout << "\n--- Search by Author ---" << endl;
    }
    string pattern = readText("Search for: ");
    int found = 0;
    for (int i = 0; i < bookCount; i++) {
        string field = searchTitle ? books[i].title : books[i].author;
        if (containsText(field, pattern)) {
            printBook(books[i]);
            found++;
        }
    }
    if (found == 0) {
        cout << "No matching books found." << endl;
    } else {
        cout << found << " book(s) found." << endl;
    }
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

// Takes: books array and count by value, and a sort mode.
// Returns: nothing. Changes: nothing in the real list. We sort a COPY so the
// saved order of the library is not disturbed.
void showSortedBooks(Book books[], int bookCount, int mode) {
    if (mode == SORT_BY_TITLE) {
        cout << "\n--- Books sorted by title (A to Z) ---" << endl;
    } else {
        cout << "\n--- Books sorted by availability (most copies first) ---" << endl;
    }
    if (bookCount == 0) {
        cout << "No books in the library yet." << endl;
        return;
    }
    Book sorted[MAX_BOOKS];
    for (int i = 0; i < bookCount; i++) {
        sorted[i] = books[i];
    }
    bubbleSortBooks(sorted, bookCount, mode);
    for (int i = 0; i < bookCount; i++) {
        printBook(sorted[i]);
    }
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

// Takes: books array and count by value (we only read them).
// Returns: nothing. Changes: nothing (prints the close matches, best first).
void fuzzySearchBooks(Book books[], int bookCount) {
    cout << "\n--- Fuzzy Search by Title ---" << endl;
    string query = readText("Search for (typos allowed): ");
    if ((int)query.length() < MIN_FUZZY_QUERY_LENGTH) {
        cout << "Please type at least " << MIN_FUZZY_QUERY_LENGTH
             << " characters." << endl;
        return;
    }

    // Two matching arrays: the position of each matching book, and how far
    // away it is.
    int matchIndex[MAX_BOOKS];
    int matchDistance[MAX_BOOKS];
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

    if (matchCount == 0) {
        cout << "No close matches found (up to " << MAX_EDIT_DISTANCE
             << " typos allowed)." << endl;
        return;
    }
    cout << "Closest first (the number is how many typos away):" << endl;
    for (int i = 0; i < matchCount; i++) {
        cout << "[" << matchDistance[i] << "] ";
        printBook(books[matchIndex[i]]);
    }
}

// Takes: books array and count by value. Shows the search and sort menu until
// the user chooses 0. Changes: nothing (searching and sorting only display).
void searchSortMenu(Book books[], int bookCount) {
    while (true) {
        cout << "\n=== Search and Sort Books ===" << endl;
        cout << "1. Search by ID\n2. Search by title\n3. Search by author\n"
             << "4. Sort by title\n5. Sort by availability\n"
             << "6. Fuzzy search by title (typos allowed)\n0. Back" << endl;
        int choice = readInt("Choose: ", 0, 6);
        if (choice == 1) searchBooksById(books, bookCount);
        else if (choice == 2) searchBooksByText(books, bookCount, true);
        else if (choice == 3) searchBooksByText(books, bookCount, false);
        else if (choice == 4) showSortedBooks(books, bookCount, SORT_BY_TITLE);
        else if (choice == 5) showSortedBooks(books, bookCount, SORT_BY_AVAILABILITY);
        else if (choice == 6) fuzzySearchBooks(books, bookCount);
        else return;
    }
}

// ---------- Members module ----------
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

// Takes: a prompt. Returns: a valid contact number.
// Keeps asking until the input is valid.
string readContact(string prompt) {
    while (true) {
        cout << prompt;
        string s = readLine();
        if (isValidContact(s)) return s;
        cout << "Contact must be " << MIN_CONTACT_LENGTH << " to "
             << MAX_CONTACT_LENGTH << " characters, using only digits, '-' and '+'."
             << endl;
    }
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

// Takes: issues array and count by value, and a member ID.
// Returns: true if this member currently has a book (issue not returned).
// Changes: nothing.
bool memberHasIssuedBooks(Issue issues[], int issueCount, int memberId) {
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].memberId == memberId && !issues[i].returned) return true;
    }
    return false;
}

// Takes: members array and memberCount BY REFERENCE (a member is added).
// Returns: nothing. Changes: members array and memberCount.
void registerMember(Member members[], int &memberCount) {
    if (memberCount >= MAX_MEMBERS) {
        cout << "Member list is full. Cannot register more members." << endl;
        return;
    }
    cout << "\n--- Register Member ---" << endl;
    int id = readInt("Member ID (1 to " + to_string(MAX_ID) + "): ", 1, MAX_ID);
    if (findMemberIndex(members, memberCount, id) != -1) {
        cout << "A member with ID " << id << " already exists. Nothing added." << endl;
        return;
    }
    string name = readText("Name: ");
    string contact = readContact("Contact number: ");

    members[memberCount].id = id;
    members[memberCount].name = name;
    members[memberCount].contact = contact;
    members[memberCount].warnings = 0;
    members[memberCount].fineMultiplier = DEFAULT_FINE_MULTIPLIER;
    memberCount++;
    cout << "Member registered." << endl;
}

// Takes: members array and count by value (we only read them).
// Returns: nothing. Changes: nothing (prints the list).
void viewMembers(Member members[], int memberCount) {
    cout << "\n--- All Members ---" << endl;
    if (memberCount == 0) {
        cout << "No members registered yet." << endl;
        return;
    }
    for (int i = 0; i < memberCount; i++) {
        printMember(members[i]);
    }
}

// Takes: members array (arrays are changed in place) and count by value.
// Returns: nothing. Changes: the name or contact of one member.
// Warnings and the fine multiplier are not edited here; the fine rules do that.
void updateMember(Member members[], int memberCount) {
    cout << "\n--- Update Member ---" << endl;
    if (memberCount == 0) {
        cout << "No members to update." << endl;
        return;
    }
    int id = readInt("Member ID to update: ", 1, MAX_ID);
    int index = findMemberIndex(members, memberCount, id);
    if (index == -1) {
        cout << "No member with ID " << id << " found." << endl;
        return;
    }
    cout << "Current record: ";
    printMember(members[index]);
    cout << "1. Name\n2. Contact\n0. Cancel" << endl;
    int choice = readInt("What do you want to change? ", 0, 2);

    if (choice == 1) {
        members[index].name = readText("New name: ");
    } else if (choice == 2) {
        members[index].contact = readContact("New contact number: ");
    } else {
        cout << "Update cancelled." << endl;
        return;
    }
    cout << "Member updated." << endl;
}

// Takes: members array and memberCount BY REFERENCE (a member is removed),
// and the issues array and count by value (we only read them).
// Returns: nothing. Changes: members array and memberCount.
void deleteMember(Member members[], int &memberCount, Issue issues[], int issueCount) {
    cout << "\n--- Delete Member ---" << endl;
    if (memberCount == 0) {
        cout << "No members to delete." << endl;
        return;
    }
    int id = readInt("Member ID to delete: ", 1, MAX_ID);
    int index = findMemberIndex(members, memberCount, id);
    if (index == -1) {
        cout << "No member with ID " << id << " found." << endl;
        return;
    }
    if (memberHasIssuedBooks(issues, issueCount, id)) {
        cout << "This member still has books issued. Cannot delete." << endl;
        return;
    }
    // Move every later member one place to the left to close the gap.
    for (int i = index; i < memberCount - 1; i++) {
        members[i] = members[i + 1];
    }
    memberCount--;
    cout << "Member deleted." << endl;
}

// Takes: all member data. Shows the members menu until the user chooses 0.
// Changes: members and memberCount (through the functions it calls).
void membersMenu(Member members[], int &memberCount, Issue issues[], int issueCount) {
    while (true) {
        cout << "\n=== Members Menu ===" << endl;
        cout << "1. Register member\n2. View all members\n3. Update member\n"
             << "4. Delete member\n0. Back" << endl;
        int choice = readInt("Choose: ", 0, 4);
        if (choice == 1) registerMember(members, memberCount);
        else if (choice == 2) viewMembers(members, memberCount);
        else if (choice == 3) updateMember(members, memberCount);
        else if (choice == 4) deleteMember(members, memberCount, issues, issueCount);
        else return;
    }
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

// Takes: a label to show, and day, month, year BY REFERENCE (we fill them).
// Returns: nothing. Changes: day, month, year. Keeps asking until the
// date is a real date.
void readDate(string label, int &day, int &month, int &year) {
    while (true) {
        cout << label << endl;
        day = readInt("  Day (1-31): ", 1, 31);
        month = readInt("  Month (1-12): ", 1, 12);
        year = readInt("  Year (" + to_string(MIN_YEAR) + "-" + to_string(MAX_YEAR) + "): ",
                       MIN_YEAR, MAX_YEAR);
        if (isValidDate(day, month, year)) return;
        cout << "That date does not exist. Please enter it again." << endl;
    }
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

// ---------- Issue and return module ----------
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

// Takes: books, members and issues arrays; the book and member counts by value;
// issueCount BY REFERENCE (a new issue is added).
// Returns: nothing. Changes: one book's copies, issues array and issueCount.
void issueBook(Book books[], int bookCount, Member members[], int memberCount,
               Issue issues[], int &issueCount) {
    cout << "\n--- Issue Book ---" << endl;
    if (issueCount >= MAX_ISSUES) {
        cout << "The issue records are full. Cannot issue more books." << endl;
        return;
    }
    int memberId = readInt("Member ID: ", 1, MAX_ID);
    if (findMemberIndex(members, memberCount, memberId) == -1) {
        cout << "No member with ID " << memberId << " found." << endl;
        return;
    }
    int bookId = readInt("Book ID: ", 1, MAX_ID);
    int bookIndex = findBookIndex(books, bookCount, bookId);
    if (bookIndex == -1) {
        cout << "No book with ID " << bookId << " found." << endl;
        return;
    }
    if (books[bookIndex].copiesAvailable <= 0) {
        cout << "No copies of this book are available right now." << endl;
        return;
    }
    if (findActiveIssueIndex(issues, issueCount, memberId, bookId) != -1) {
        cout << "This member already has this book. Cannot issue it again." << endl;
        return;
    }

    int day, month, year;
    readDate("Issue date (today):", day, month, year);
    int dueDay = day, dueMonth = month, dueYear = year;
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

    books[bookIndex].copiesAvailable--;
    cout << "Book issued. Due date: " << dueDay << "/" << dueMonth << "/"
         << dueYear << endl;
}

// Takes: books, members and issues arrays (changed in place) and the counts by value.
// Returns: nothing. Changes: marks the issue as returned, adds one copy back,
// and updates the member's warnings and fine multiplier.
// The fine is worked out BEFORE the member is updated, so a member is charged
// at the rate they had when they returned the book.
void returnBook(Book books[], int bookCount, Member members[], int memberCount,
                Issue issues[], int issueCount) {
    cout << "\n--- Return Book ---" << endl;
    int memberId = readInt("Member ID: ", 1, MAX_ID);
    int bookId = readInt("Book ID: ", 1, MAX_ID);
    int issueIndex = findActiveIssueIndex(issues, issueCount, memberId, bookId);
    if (issueIndex == -1) {
        cout << "No active issue found for that member and book." << endl;
        return;
    }

    int day, month, year;
    readDate("Return date (today):", day, month, year);
    int returnCount = dateToDayCount(day, month, year);
    int issueCountDays = dateToDayCount(issues[issueIndex].issueDay,
                                        issues[issueIndex].issueMonth,
                                        issues[issueIndex].issueYear);
    if (returnCount < issueCountDays) {
        cout << "The return date cannot be before the issue date. Nothing changed."
             << endl;
        return;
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

    int memberIndex = findMemberIndex(members, memberCount, memberId);
    if (memberIndex == -1) {
        // Should not happen, because members with books out cannot be deleted.
        cout << "Book returned. Member not found, so no fine was applied." << endl;
        return;
    }

    int warningsBefore = members[memberIndex].warnings;
    double multiplier = multiplierForWarnings(warningsBefore);
    bool wasLate = (daysLate > 0);

    if (wasLate) {
        double fine = calculateFine(daysLate, multiplier);
        cout << "Book returned " << daysLate << " day(s) late." << endl;
        cout << "Fine: Rs " << fine << " (" << daysLate << " days x Rs "
             << BASE_FINE_PER_DAY << " x " << multiplier << ")" << endl;
    } else {
        cout << "Book returned on time. No fine." << endl;
    }

    updateMemberAfterReturn(members[memberIndex], wasLate);
    cout << "Warnings: " << warningsBefore << " -> " << members[memberIndex].warnings
         << " | Fine multiplier now: x" << members[memberIndex].fineMultiplier << endl;
}

// Takes: all data. Shows the issue and return menu until the user chooses 0.
// Changes: books, issues and issueCount (through the functions it calls).
void issueReturnMenu(Book books[], int bookCount, Member members[], int memberCount,
                     Issue issues[], int &issueCount) {
    while (true) {
        cout << "\n=== Issue and Return ===" << endl;
        cout << "1. Issue a book\n2. Return a book\n0. Back" << endl;
        int choice = readInt("Choose: ", 0, 2);
        if (choice == 1) {
            issueBook(books, bookCount, members, memberCount, issues, issueCount);
        } else if (choice == 2) {
            returnBook(books, bookCount, members, memberCount, issues, issueCount);
        } else {
            return;
        }
    }
}

// ---------- Issued and overdue reports ----------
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

// Takes: one issue by value, plus the books and members arrays and counts.
// Returns: nothing. Changes: nothing (prints one line).
void printIssueDetails(Issue i, Book books[], int bookCount,
                       Member members[], int memberCount) {
    cout << getMemberName(members, memberCount, i.memberId) << " (ID " << i.memberId
         << ") has \"" << getBookTitle(books, bookCount, i.bookId) << "\" (ID "
         << i.bookId << ") | Issued " << i.issueDay << "/" << i.issueMonth << "/"
         << i.issueYear << " | Due " << i.dueDay << "/" << i.dueMonth << "/"
         << i.dueYear;
}

// Takes: all data by value (we only read it). Returns: nothing.
// Changes: nothing (prints every issue that has not been returned).
void viewIssuedBooks(Book books[], int bookCount, Member members[], int memberCount,
                     Issue issues[], int issueCount) {
    cout << "\n--- Books Currently Issued ---" << endl;
    int found = 0;
    for (int i = 0; i < issueCount; i++) {
        if (!issues[i].returned) {
            printIssueDetails(issues[i], books, bookCount, members, memberCount);
            cout << endl;
            found++;
        }
    }
    if (found == 0) {
        cout << "No books are currently issued." << endl;
    } else {
        cout << found << " book(s) currently issued." << endl;
    }
}

// Takes: all data by value (we only read it). Asks for today's date.
// Returns: nothing. Changes: nothing (prints every unreturned issue whose
// due date is before today, with the number of days overdue).
void viewOverdueBooks(Book books[], int bookCount, Member members[], int memberCount,
                      Issue issues[], int issueCount) {
    cout << "\n--- Overdue Books ---" << endl;
    int day, month, year;
    readDate("Today's date:", day, month, year);
    int todayCount = dateToDayCount(day, month, year);

    int found = 0;
    for (int i = 0; i < issueCount; i++) {
        if (issues[i].returned) continue;
        int dueCount = dateToDayCount(issues[i].dueDay, issues[i].dueMonth,
                                      issues[i].dueYear);
        int daysOverdue = todayCount - dueCount;
        if (daysOverdue > 0) {
            printIssueDetails(issues[i], books, bookCount, members, memberCount);
            cout << " | " << daysOverdue << " day(s) overdue" << endl;
            found++;
        }
    }
    if (found == 0) {
        cout << "No overdue books on that date." << endl;
    } else {
        cout << found << " overdue book(s)." << endl;
    }
}

// Takes: all data by value. Shows the reports menu until the user chooses 0.
// Changes: nothing (reports only display).
void reportsMenu(Book books[], int bookCount, Member members[], int memberCount,
                 Issue issues[], int issueCount) {
    while (true) {
        cout << "\n=== Issued and Overdue Reports ===" << endl;
        cout << "1. View all issued books\n2. View overdue books\n0. Back" << endl;
        int choice = readInt("Choose: ", 0, 2);
        if (choice == 1) {
            viewIssuedBooks(books, bookCount, members, memberCount, issues, issueCount);
        } else if (choice == 2) {
            viewOverdueBooks(books, bookCount, members, memberCount, issues, issueCount);
        } else {
            return;
        }
    }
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

    while (true) {
        cout << "\n=== Library Management System ===" << endl;
        cout << "1. Books\n2. Members\n3. Search and sort books\n"
             << "4. Issue and return\n5. Issued and overdue reports\n"
             << "0. Save and exit" << endl;
        int choice = readInt("Choose: ", 0, 5);
        if (choice == 1) {
            booksMenu(books, bookCount, issues, issueCount);
        } else if (choice == 2) {
            membersMenu(members, memberCount, issues, issueCount);
        } else if (choice == 3) {
            searchSortMenu(books, bookCount);
        } else if (choice == 4) {
            issueReturnMenu(books, bookCount, members, memberCount, issues, issueCount);
        } else if (choice == 5) {
            reportsMenu(books, bookCount, members, memberCount, issues, issueCount);
        } else {
            saveData(books, bookCount, members, memberCount, issues, issueCount);
            cout << "Data saved. Goodbye." << endl;
            break;
        }
    }
    return 0;
}