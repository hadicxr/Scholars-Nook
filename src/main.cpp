#include <iostream>
#include <string>
using namespace std;

const int MAX_BOOKS = 100;
const int MAX_MEMBERS = 100;
const int MAX_ISSUES = 500;

struct Book 
{
    int id;
    string title;
    string author;
    string category;
    int copiesAvailable;
};

struct Member 
{
    int id;
    string name;
    string contact;
    int warnings;
    double fineMultiplier;   // 1.0 = normal rate
};

struct Issue 
{
    int memberId;
    int bookId;
    int issueDay, issueMonth, issueYear;
    int dueDay, dueMonth, dueYear;
    bool returned;
};

// Takes: the three arrays and their counts. Returns: nothing.
// Changes: fills the arrays and sets the counts (counts by reference).
void loadSampleData(Book books[], int &bookCount,
                    Member members[], int &memberCount,
                    Issue issues[], int &issueCount) 
                    {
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

// Takes: one Book by value (we only read it, a copy is fine).
// Returns: nothing. Changes: nothing (prints a line).
void printBook(Book b) 
{
    cout << "ID: " << b.id << " | " << b.title << " | " << b.author
         << " | " << b.category << " | Copies: " << b.copiesAvailable << endl;
}

// Takes: one Member by value. Returns: nothing. Changes: nothing.
void printMember(Member m) 
{
    cout << "ID: " << m.id << " | " << m.name << " | " << m.contact
         << " | Warnings: " << m.warnings
         << " | Fine x" << m.fineMultiplier << endl;
}

// Takes: one Issue by value. Returns: nothing. Changes: nothing.
void printIssue(Issue i) 
{
    cout << "Member " << i.memberId << " has Book " << i.bookId
         << " | Issued " << i.issueDay << "/" << i.issueMonth << "/" << i.issueYear
         << " | Due " << i.dueDay << "/" << i.dueMonth << "/" << i.dueYear
         << " | Returned: " << (i.returned ? "Yes" : "No") << endl;
}

int main() 
{
    Book books[MAX_BOOKS];
    Member members[MAX_MEMBERS];
    Issue issues[MAX_ISSUES];
    int bookCount = 0, memberCount = 0, issueCount = 0;

    loadSampleData(books, bookCount, members, memberCount, issues, issueCount);

    cout << "=== Books ===" << endl;
    for (int i = 0; i < bookCount; i++) printBook(books[i]);
    cout << "\n=== Members ===" << endl;
    for (int i = 0; i < memberCount; i++) printMember(members[i]);
    cout << "\n=== Issues ===" << endl;
    for (int i = 0; i < issueCount; i++) printIssue(issues[i]);
    return 0;
}