// main.cpp - the console (text menu) interface.
// All the rules live in core.h. This file only asks the user for input, calls
// the core, and prints what comes back.

#include <iostream>
#include <cstdlib>
#include <string>
#include "core.h"
using namespace std;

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

// Takes: one issue by value, plus the books and members arrays and counts.
// Returns: nothing. Changes: nothing (prints one line, without a line break).
void printIssueDetails(Issue i, Book books[], int bookCount,
                       Member members[], int memberCount) {
    cout << getMemberName(members, memberCount, i.memberId) << " (ID " << i.memberId
         << ") has \"" << getBookTitle(books, bookCount, i.bookId) << "\" (ID "
         << i.bookId << ") | Issued " << i.issueDay << "/" << i.issueMonth << "/"
         << i.issueYear << " | Due " << i.dueDay << "/" << i.dueMonth << "/"
         << i.dueYear;
}

// ---------- Input helpers ----------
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
        int value = 0;
        string error = parseWholeNumber(s, minValue, maxValue, value);
        if (error == "") return value;
        cout << error << endl;
    }
}

// Takes: a prompt. Returns: text that is not empty, has no '|', and is not
// too long. Keeps asking until the input is valid.
string readText(string prompt) {
    while (true) {
        cout << prompt;
        string s = readLine();
        string error = checkText("This field", s);
        if (error == "") return s;
        cout << error << endl;
    }
}

// Takes: a prompt. Returns: a valid contact number.
// Keeps asking until the input is valid.
string readContact(string prompt) {
    while (true) {
        cout << prompt;
        string s = readLine();
        string error = checkContact(s);
        if (error == "") return s;
        cout << error << endl;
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

// ---------- Books menu ----------
// Takes: books array and bookCount BY REFERENCE (a book is added).
// Returns: nothing. Changes: books array and bookCount.
void addBook(Book books[], int &bookCount) {
    cout << "\n--- Add Book ---" << endl;
    int id = readInt("Book ID (1 to " + to_string(MAX_ID) + "): ", 1, MAX_ID);
    string error = checkNewBookId(books, bookCount, id);
    if (error != "") {
        cout << error << endl;
        return;
    }
    string title = readText("Title: ");
    string author = readText("Author: ");
    string category = readText("Category: ");
    int copies = readInt("Copies available (0 to " + to_string(MAX_COPIES) + "): ",
                         0, MAX_COPIES);

    error = addBookRecord(books, bookCount, id, title, author, category, copies);
    if (error != "") {
        cout << error << endl;
    } else {
        cout << "Book added." << endl;
    }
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

    Book updated = books[index];    // a copy; we change one field, then save it
    if (choice == 1) {
        updated.title = readText("New title: ");
    } else if (choice == 2) {
        updated.author = readText("New author: ");
    } else if (choice == 3) {
        updated.category = readText("New category: ");
    } else if (choice == 4) {
        updated.copiesAvailable = readInt(
            "New copies available (0 to " + to_string(MAX_COPIES) + "): ",
            0, MAX_COPIES);
    } else {
        cout << "Update cancelled." << endl;
        return;
    }
    string error = updateBookRecord(books, bookCount, id, updated.title,
                                    updated.author, updated.category,
                                    updated.copiesAvailable);
    if (error != "") {
        cout << error << endl;
    } else {
        cout << "Book updated." << endl;
    }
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
    string error = deleteBookRecord(books, bookCount, issues, issueCount, id);
    if (error != "") {
        cout << error << endl;
    } else {
        cout << "Book deleted." << endl;
    }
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

// ---------- Members menu ----------
// Takes: members array and memberCount BY REFERENCE (a member is added).
// Returns: nothing. Changes: members array and memberCount.
void registerMember(Member members[], int &memberCount) {
    cout << "\n--- Register Member ---" << endl;
    int id = readInt("Member ID (1 to " + to_string(MAX_ID) + "): ", 1, MAX_ID);
    string error = checkNewMemberId(members, memberCount, id);
    if (error != "") {
        cout << error << endl;
        return;
    }
    string name = readText("Name: ");
    string contact = readContact("Contact number: ");

    error = registerMemberRecord(members, memberCount, id, name, contact);
    if (error != "") {
        cout << error << endl;
    } else {
        cout << "Member registered." << endl;
    }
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

    string name = members[index].name;
    string contact = members[index].contact;
    if (choice == 1) {
        name = readText("New name: ");
    } else if (choice == 2) {
        contact = readContact("New contact number: ");
    } else {
        cout << "Update cancelled." << endl;
        return;
    }
    string error = updateMemberRecord(members, memberCount, id, name, contact);
    if (error != "") {
        cout << error << endl;
    } else {
        cout << "Member updated." << endl;
    }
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
    string error = deleteMemberRecord(members, memberCount, issues, issueCount, id);
    if (error != "") {
        cout << error << endl;
    } else {
        cout << "Member deleted." << endl;
    }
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

// ---------- Search and sort menu ----------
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
    int matches[MAX_BOOKS];
    int found = findBooksByText(books, bookCount, pattern, searchTitle, matches);
    for (int i = 0; i < found; i++) {
        printBook(books[matches[i]]);
    }
    if (found == 0) {
        cout << "No matching books found." << endl;
    } else {
        cout << found << " book(s) found." << endl;
    }
}

// Takes: books array and count by value, and a sort mode.
// Returns: nothing. Changes: nothing in the real list (we sort a copy).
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
    sortedBooksCopy(books, bookCount, mode, sorted);
    for (int i = 0; i < bookCount; i++) {
        printBook(sorted[i]);
    }
}

// Takes: books array and count by value (we only read them).
// Returns: nothing. Changes: nothing (prints the close matches, best first).
void fuzzySearchBooks(Book books[], int bookCount) {
    cout << "\n--- Fuzzy Search by Title ---" << endl;
    string query = readText("Search for (typos allowed): ");
    string error = checkFuzzyQuery(query);
    if (error != "") {
        cout << error << endl;
        return;
    }

    int matchIndex[MAX_BOOKS];
    int matchDistance[MAX_BOOKS];
    int matchCount = findBooksFuzzy(books, bookCount, query, matchIndex, matchDistance);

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

// ---------- Issue and return menu ----------
// Takes: books, members and issues arrays; the book and member counts by value;
// issueCount BY REFERENCE (a new issue is added).
// Returns: nothing. Changes: one book's copies, issues array and issueCount.
void issueBook(Book books[], int bookCount, Member members[], int memberCount,
               Issue issues[], int &issueCount) {
    cout << "\n--- Issue Book ---" << endl;
    int memberId = readInt("Member ID: ", 1, MAX_ID);
    int bookId = readInt("Book ID: ", 1, MAX_ID);
    string error = checkCanIssue(books, bookCount, members, memberCount, issues,
                                 issueCount, memberId, bookId);
    if (error != "") {
        cout << error << endl;
        return;
    }

    int day, month, year;
    readDate("Issue date (today):", day, month, year);
    int dueDay, dueMonth, dueYear;
    error = issueBookRecord(books, bookCount, members, memberCount, issues, issueCount,
                            memberId, bookId, day, month, year,
                            dueDay, dueMonth, dueYear);
    if (error != "") {
        cout << error << endl;
        return;
    }
    cout << "Book issued. Due date: " << dueDay << "/" << dueMonth << "/"
         << dueYear << endl;
}

// Takes: books, members and issues arrays (changed in place) and the counts by value.
// Returns: nothing. Changes: marks the issue as returned, adds one copy back,
// and updates the member's warnings and fine multiplier.
void returnBook(Book books[], int bookCount, Member members[], int memberCount,
                Issue issues[], int issueCount) {
    cout << "\n--- Return Book ---" << endl;
    int memberId = readInt("Member ID: ", 1, MAX_ID);
    int bookId = readInt("Book ID: ", 1, MAX_ID);
    string error = checkCanReturn(issues, issueCount, memberId, bookId);
    if (error != "") {
        cout << error << endl;
        return;
    }

    int day, month, year;
    readDate("Return date (today):", day, month, year);
    ReturnResult result;
    error = returnBookRecord(books, bookCount, members, memberCount, issues, issueCount,
                             memberId, bookId, day, month, year, result);
    if (error != "") {
        cout << error << endl;
        return;
    }

    if (!result.memberFound) {
        // Should not happen, because members with books out cannot be deleted.
        cout << "Book returned. Member not found, so no fine was applied." << endl;
        return;
    }
    if (result.wasLate) {
        cout << "Book returned " << result.daysLate << " day(s) late." << endl;
        cout << "Fine: Rs " << result.fine << " (" << result.daysLate << " days x Rs "
             << BASE_FINE_PER_DAY << " x " << result.multiplierUsed << ")" << endl;
    } else {
        cout << "Book returned on time. No fine." << endl;
    }
    cout << "Warnings: " << result.warningsBefore << " -> " << result.warningsAfter
         << " | Fine multiplier now: x" << result.newMultiplier << endl;
}

// Takes: all data. Shows the issue and return menu until the user chooses 0.
// Changes: books, members, issues and issueCount (through the functions it calls).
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
// Takes: all data by value (we only read it). Returns: nothing.
// Changes: nothing (prints every issue that has not been returned).
void viewIssuedBooks(Book books[], int bookCount, Member members[], int memberCount,
                     Issue issues[], int issueCount) {
    cout << "\n--- Books Currently Issued ---" << endl;
    int indexes[MAX_ISSUES];
    int found = findActiveIssues(issues, issueCount, indexes);
    for (int i = 0; i < found; i++) {
        printIssueDetails(issues[indexes[i]], books, bookCount, members, memberCount);
        cout << endl;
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

    int indexes[MAX_ISSUES];
    int daysOverdue[MAX_ISSUES];
    int found = findOverdueIssues(issues, issueCount, day, month, year,
                                  indexes, daysOverdue);
    for (int i = 0; i < found; i++) {
        printIssueDetails(issues[indexes[i]], books, bookCount, members, memberCount);
        cout << " | " << daysOverdue[i] << " day(s) overdue" << endl;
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

    cout << loadOrCreateData(books, bookCount, members, memberCount, issues, issueCount);

    while (true) {
        cout << "\n=== Scholar's Nook ===" << endl;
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
            if (saveData(books, bookCount, members, memberCount, issues, issueCount)) {
                cout << "Data saved. Goodbye." << endl;
            } else {
                cout << SAVE_ERROR_MESSAGE << endl << "Goodbye." << endl;
            }
            break;
        }
    }
    return 0;
}
