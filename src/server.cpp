// server.cpp - the web interface for Scholar's Nook.
// It runs a small web server on this computer only (127.0.0.1, port 8080).
// The browser page (web/index.html) asks this server for data, and the server
// answers by calling the same rules in core.h that the console version uses.
//
// Third-party code: httplib.h is cpp-httplib by Yuji Hirose (MIT license),
// https://github.com/yhirose/cpp-httplib

#include <iostream>
#include <mutex>
#include <string>
#include "httplib.h"
#include "core.h"
using namespace std;

const int PORT = 8080;
const string WEB_FOLDER = "./web";

// ---------- Helpers for building answers ----------
// Takes: a string by value. Returns: the same text made safe to place inside
// a JSON string (quotes, backslashes and line breaks are escaped).
// Changes: nothing.
string jsonEscape(string s) {
    string out = "";
    for (int i = 0; i < (int)s.length(); i++) {
        char c = s[i];
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if ((unsigned char)c < 0x20) out += " ";   // other control characters
        else out += c;
    }
    return out;
}

// Takes: one Book by value. Returns: the book as JSON text, for example
// {"id":1,"title":"Harry Potter",...}. Changes: nothing.
string bookToJson(Book b) {
    return "{\"id\":" + to_string(b.id)
           + ",\"title\":\"" + jsonEscape(b.title) + "\""
           + ",\"author\":\"" + jsonEscape(b.author) + "\""
           + ",\"category\":\"" + jsonEscape(b.category) + "\""
           + ",\"copies\":" + to_string(b.copiesAvailable)
           + ",\"source\":\"" + jsonEscape(b.source) + "\"}";
}

// Takes: one Member by value. Returns: the member as JSON text, for example
// {"id":1,"name":"Abdul Hadi",...}. Changes: nothing.
string memberToJson(Member m) {
    return "{\"id\":" + to_string(m.id)
           + ",\"name\":\"" + jsonEscape(m.name) + "\""
           + ",\"contact\":\"" + jsonEscape(m.contact) + "\""
           + ",\"warnings\":" + to_string(m.warnings)
           + ",\"multiplier\":" + to_string(m.fineMultiplier) + "}";
}

// Takes: day, month and year by value. Returns: the date as text, like "15/12/2026".
// Changes: nothing.
string dateToText(int day, int month, int year) {
    return to_string(day) + "/" + to_string(month) + "/" + to_string(year);
}

// Takes: the response to fill. Returns: nothing. Changes: res (says "ok").
void sendOk(httplib::Response &res) {
    res.set_content("{\"ok\":true}", "application/json");
}

// Takes: the response to fill and an error message. Returns: nothing.
// Changes: res (status 400 with the message, which the page shows to the user).
void sendError(httplib::Response &res, string message) {
    res.status = 400;
    res.set_content("{\"ok\":false,\"error\":\"" + jsonEscape(message) + "\"}",
                    "application/json");
}

// Takes: the request and the name of a value the page sent in a form.
// Returns: that value, or "" if it was not sent. Changes: nothing.
string getParam(const httplib::Request &req, string name) {
    if (req.has_param(name)) return req.get_param_value(name);
    return "";
}

// Takes: the request. Returns: "" if the page sent a valid date (day, month and
// year fields), and then fills day, month and year (BY REFERENCE). Otherwise
// returns a message. Changes: day, month, year. The check that the date really
// exists (for example 31/4) is done later by the core functions.
string getDateParams(const httplib::Request &req, int &day, int &month, int &year) {
    string error = parseWholeNumber(getParam(req, "day"), 1, 31, day);
    if (error != "") return "Day: " + error;
    error = parseWholeNumber(getParam(req, "month"), 1, 12, month);
    if (error != "") return "Month: " + error;
    error = parseWholeNumber(getParam(req, "year"), MIN_YEAR, MAX_YEAR, year);
    if (error != "") return "Year: " + error;
    return "";
}

const string SAVE_FAILED_MESSAGE =
    "The change was made, but the data files could not be written. "
    "Check that the data folder exists.";

// ---------- Main ----------
int main() {
    Book books[MAX_BOOKS];
    Member members[MAX_MEMBERS];
    Issue issues[MAX_ISSUES];
    Reservation reservations[MAX_RESERVATIONS];
    int bookCount = 0, memberCount = 0, issueCount = 0, reservationCount = 0;

    cout << loadOrCreateData(books, bookCount, members, memberCount, issues, issueCount);
    int skippedReservations = loadReservations(reservations, reservationCount);
    if (skippedReservations > 0) {
        cout << "Warning: " << skippedReservations
             << " corrupted line(s) skipped in reservations.txt." << endl;
    }   // a missing reservations.txt is fine: we start with an empty waitlist

    // Saves every data file. Both saves always run; returns true only if both worked.
    auto saveEverything = [&]() {
        bool mainFilesSaved = saveData(books, bookCount, members, memberCount, issues, issueCount);
        bool waitlistSaved = saveReservations(reservations, reservationCount);
        return mainFilesSaved && waitlistSaved;
    };

    // The server can answer several requests at the same time, so only one
    // request at a time may touch the data. Each handler takes this lock first.
    mutex dataLock;

    httplib::Server server;
    if (!server.set_mount_point("/", WEB_FOLDER)) {
        cout << "Could not find the folder \"web\". Run this program from the "
             << "project folder (the one that contains src, web and data)." << endl;
        return 1;
    }

    // Each route below gives the server a small function to run when the page
    // asks for that address. [&] lets the function use the arrays above.

    // GET /api/books -> books as a JSON list.
    // Optional query values: search (text), by (id, title, author or fuzzy), sort (title or availability).
    // With no search text every book is listed. With no sort the saved order is kept.
    server.Get("/api/books", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        string searchText = trimSpaces(getParam(req, "search"));
        string by = getParam(req, "by");
        string sortBy = getParam(req, "sort");

        // "shown" is a COPY of the books we will send, so searching and sorting
        // never change the real list or the saved order.
        Book shown[MAX_BOOKS];
        int shownCount = 0;
        bool isFuzzy = (searchText != "" && by == "fuzzy");
        int shownDistance[MAX_BOOKS];   // typos away, only filled for a fuzzy search

        if (searchText == "") {
            for (int i = 0; i < bookCount; i++) shown[shownCount++] = books[i];
        } else if (isFuzzy) {
            string error = checkFuzzyQuery(searchText);
            if (error != "") { sendError(res, error); return; }
            int matchIndex[MAX_BOOKS];
            int matchDistance[MAX_BOOKS];
            int found = findBooksFuzzy(books, bookCount, searchText, matchIndex, matchDistance);
            // Results arrive already ranked: closest match first.
            for (int i = 0; i < found; i++) {
                shown[shownCount] = books[matchIndex[i]];
                shownDistance[shownCount] = matchDistance[i];
                shownCount++;
            }
        } else if (by == "id") {
            int id = 0;
            string error = parseWholeNumber(searchText, 1, MAX_ID, id);
            if (error != "") { sendError(res, "Book ID: " + error); return; }
            int index = findBookIndex(books, bookCount, id);
            if (index != -1) shown[shownCount++] = books[index];
        } else {
            int matches[MAX_BOOKS];
            int found = findBooksByText(books, bookCount, searchText, by != "author", matches);
            for (int i = 0; i < found; i++) shown[shownCount++] = books[matches[i]];
        }

        // A fuzzy search keeps its own order (closest first), so sorting is skipped.
        if (isFuzzy) { /* keep ranking */ }
        else if (sortBy == "title") bubbleSortBooks(shown, shownCount, SORT_BY_TITLE);
        else if (sortBy == "availability") bubbleSortBooks(shown, shownCount, SORT_BY_AVAILABILITY);

        string json = "[";
        for (int i = 0; i < shownCount; i++) {
            if (i > 0) json += ",";
            string bookJson = bookToJson(shown[i]);
            if (isFuzzy) {
                bookJson.pop_back();   // remove the closing }, then add the distance
                bookJson += ",\"distance\":" + to_string(shownDistance[i]) + "}";
            }
            json += bookJson;
        }
        json += "]";
        res.set_header("Cache-Control", "no-store");
        res.set_content(json, "application/json");
    });

    // POST /api/books -> add a book (form fields: id, title, author, category, copies, source)
    server.Post("/api/books", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int id = 0, copies = 0;
        string error = parseWholeNumber(getParam(req, "id"), 1, MAX_ID, id);
        if (error != "") { sendError(res, "Book ID: " + error); return; }
        error = parseWholeNumber(getParam(req, "copies"), 0, MAX_COPIES, copies);
        if (error != "") { sendError(res, "Copies: " + error); return; }

        error = addBookRecord(books, bookCount, id,
                              trimSpaces(getParam(req, "title")),
                              trimSpaces(getParam(req, "author")),
                              trimSpaces(getParam(req, "category")), copies,
                              getParam(req, "source") == "" ? SOURCE_BOUGHT : getParam(req, "source"));
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // POST /api/books/update -> change a book (same form fields; id says which book)
    server.Post("/api/books/update", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int id = 0, copies = 0;
        string error = parseWholeNumber(getParam(req, "id"), 1, MAX_ID, id);
        if (error != "") { sendError(res, "Book ID: " + error); return; }
        error = parseWholeNumber(getParam(req, "copies"), 0, MAX_COPIES, copies);
        if (error != "") { sendError(res, "Copies: " + error); return; }

        error = updateBookRecord(books, bookCount, id,
                                 trimSpaces(getParam(req, "title")),
                                 trimSpaces(getParam(req, "author")),
                                 trimSpaces(getParam(req, "category")), copies,
                                 getParam(req, "source"));   // "" keeps the old source
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // POST /api/books/delete -> delete a book (form field: id)
    server.Post("/api/books/delete", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int id = 0;
        string error = parseWholeNumber(getParam(req, "id"), 1, MAX_ID, id);
        if (error != "") { sendError(res, "Book ID: " + error); return; }

        error = deleteBookRecord(books, bookCount, issues, issueCount, id);
        if (error != "") { sendError(res, error); return; }
        removeReservationsForBook(reservations, reservationCount, id);   // nobody waits for a deleted book
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // ---------- Members ----------

    // GET /api/members -> all members as a JSON list
    server.Get("/api/members", [&](const httplib::Request &, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        string json = "[";
        for (int i = 0; i < memberCount; i++) {
            if (i > 0) json += ",";
            json += memberToJson(members[i]);
        }
        json += "]";
        res.set_header("Cache-Control", "no-store");
        res.set_content(json, "application/json");
    });

    // POST /api/members -> register a member (form fields: id, name, contact)
    server.Post("/api/members", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int id = 0;
        string error = parseWholeNumber(getParam(req, "id"), 1, MAX_ID, id);
        if (error != "") { sendError(res, "Member ID: " + error); return; }

        error = registerMemberRecord(members, memberCount, id,
                                     trimSpaces(getParam(req, "name")),
                                     trimSpaces(getParam(req, "contact")));
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // POST /api/members/update -> change a member's name and contact (id says which member)
    server.Post("/api/members/update", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int id = 0;
        string error = parseWholeNumber(getParam(req, "id"), 1, MAX_ID, id);
        if (error != "") { sendError(res, "Member ID: " + error); return; }

        error = updateMemberRecord(members, memberCount, id,
                                   trimSpaces(getParam(req, "name")),
                                   trimSpaces(getParam(req, "contact")));
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // POST /api/members/delete -> delete a member (form field: id)
    server.Post("/api/members/delete", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int id = 0;
        string error = parseWholeNumber(getParam(req, "id"), 1, MAX_ID, id);
        if (error != "") { sendError(res, "Member ID: " + error); return; }

        error = deleteMemberRecord(members, memberCount, issues, issueCount, id);
        if (error != "") { sendError(res, error); return; }
        removeReservationsForMember(reservations, reservationCount, id);   // remove them from any waiting line
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // ---------- Issue and return ----------

    // GET /api/issues -> every book that is currently issued (not returned yet)
    server.Get("/api/issues", [&](const httplib::Request &, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int active[MAX_ISSUES];
        int activeCount = findActiveIssues(issues, issueCount, active);
        string json = "[";
        for (int i = 0; i < activeCount; i++) {
            Issue it = issues[active[i]];
            if (i > 0) json += ",";
            json += "{\"memberId\":" + to_string(it.memberId)
                    + ",\"memberName\":\"" + jsonEscape(getMemberName(members, memberCount, it.memberId)) + "\""
                    + ",\"bookId\":" + to_string(it.bookId)
                    + ",\"bookTitle\":\"" + jsonEscape(getBookTitle(books, bookCount, it.bookId)) + "\""
                    + ",\"issued\":\"" + dateToText(it.issueDay, it.issueMonth, it.issueYear) + "\""
                    + ",\"due\":\"" + dateToText(it.dueDay, it.dueMonth, it.dueYear) + "\"}";
        }
        json += "]";
        res.set_header("Cache-Control", "no-store");
        res.set_content(json, "application/json");
    });

    // GET /api/overdue?day=..&month=..&year=.. -> unreturned books due before that date
    server.Get("/api/overdue", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int day = 0, month = 0, year = 0;
        string error = getDateParams(req, day, month, year);
        if (error != "") { sendError(res, error); return; }
        if (!isValidDate(day, month, year)) { sendError(res, "That date does not exist."); return; }

        int overdue[MAX_ISSUES];
        int daysOverdue[MAX_ISSUES];
        int overdueCount = findOverdueIssues(issues, issueCount, day, month, year,
                                             overdue, daysOverdue);
        string json = "[";
        for (int i = 0; i < overdueCount; i++) {
            Issue it = issues[overdue[i]];
            // Fine so far = days overdue at the member's current rate (an estimate:
            // the real fine is worked out when the book is returned).
            double multiplier = DEFAULT_FINE_MULTIPLIER;
            int memberIndex = findMemberIndex(members, memberCount, it.memberId);
            if (memberIndex != -1) multiplier = multiplierForWarnings(members[memberIndex].warnings);
            if (i > 0) json += ",";
            json += "{\"memberId\":" + to_string(it.memberId)
                    + ",\"memberName\":\"" + jsonEscape(getMemberName(members, memberCount, it.memberId)) + "\""
                    + ",\"bookTitle\":\"" + jsonEscape(getBookTitle(books, bookCount, it.bookId)) + "\""
                    + ",\"due\":\"" + dateToText(it.dueDay, it.dueMonth, it.dueYear) + "\""
                    + ",\"daysOverdue\":" + to_string(daysOverdue[i])
                    + ",\"fine\":" + to_string(calculateFine(daysOverdue[i], multiplier)) + "}";
        }
        json += "]";
        res.set_header("Cache-Control", "no-store");
        res.set_content(json, "application/json");
    });

    // POST /api/issues/issue -> issue a book (form fields: memberId, bookId, day, month, year)
    server.Post("/api/issues/issue", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int memberId = 0, bookId = 0, day = 0, month = 0, year = 0;
        string error = parseWholeNumber(getParam(req, "memberId"), 1, MAX_ID, memberId);
        if (error != "") { sendError(res, "Member ID: " + error); return; }
        error = parseWholeNumber(getParam(req, "bookId"), 1, MAX_ID, bookId);
        if (error != "") { sendError(res, "Book ID: " + error); return; }
        error = getDateParams(req, day, month, year);
        if (error != "") { sendError(res, error); return; }

        // Check the usual rules first, then the waiting line for this book.
        error = checkCanIssue(books, bookCount, members, memberCount, issues, issueCount,
                              memberId, bookId);
        if (error != "") { sendError(res, error); return; }
        error = checkQueueAllowsIssue(books, bookCount, members, memberCount,
                                      reservations, reservationCount, memberId, bookId);
        if (error != "") { sendError(res, error); return; }

        int dueDay = 0, dueMonth = 0, dueYear = 0;
        error = issueBookRecord(books, bookCount, members, memberCount, issues, issueCount,
                                memberId, bookId, day, month, year,
                                dueDay, dueMonth, dueYear);
        if (error != "") { sendError(res, error); return; }
        // If this member was waiting for the book, they have now got it.
        removeReservation(reservations, reservationCount, memberId, bookId);
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        res.set_content("{\"ok\":true,\"due\":\"" + dateToText(dueDay, dueMonth, dueYear) + "\"}",
                        "application/json");
    });

    // POST /api/issues/return -> return a book (same fields) and answer with the fine details
    server.Post("/api/issues/return", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int memberId = 0, bookId = 0, day = 0, month = 0, year = 0;
        string error = parseWholeNumber(getParam(req, "memberId"), 1, MAX_ID, memberId);
        if (error != "") { sendError(res, "Member ID: " + error); return; }
        error = parseWholeNumber(getParam(req, "bookId"), 1, MAX_ID, bookId);
        if (error != "") { sendError(res, "Book ID: " + error); return; }
        error = getDateParams(req, day, month, year);
        if (error != "") { sendError(res, error); return; }

        ReturnResult result;
        error = returnBookRecord(books, bookCount, members, memberCount, issues, issueCount,
                                 memberId, bookId, day, month, year, result);
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        // If someone is waiting for this book, offer the returned copy to the front of the line.
        string offer = "";
        int bookIndex = findBookIndex(books, bookCount, bookId);
        int frontId = frontOfQueue(reservations, reservationCount, bookId);
        if (bookIndex != -1 && frontId != 0 && books[bookIndex].copiesAvailable > 0) {
            offer = ",\"offeredId\":" + to_string(frontId)
                    + ",\"offeredName\":\"" + jsonEscape(getMemberName(members, memberCount, frontId)) + "\"";
        }
        res.set_content(string("{\"ok\":true")
                        + offer
                        + ",\"wasLate\":" + (result.wasLate ? "true" : "false")
                        + ",\"daysLate\":" + to_string(result.daysLate)
                        + ",\"fine\":" + to_string(result.fine)
                        + ",\"multiplierUsed\":" + to_string(result.multiplierUsed)
                        + ",\"warningsBefore\":" + to_string(result.warningsBefore)
                        + ",\"warningsAfter\":" + to_string(result.warningsAfter)
                        + ",\"newMultiplier\":" + to_string(result.newMultiplier) + "}",
                        "application/json");
    });

    // ---------- Waitlist (reservations) ----------

    // GET /api/reservations -> every waiting line, grouped by book.
    // "ready" is true when a free copy is being held for that place in the line.
    server.Get("/api/reservations", [&](const httplib::Request &, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        string json = "[";
        bool first = true;
        for (int b = 0; b < bookCount; b++) {
            int place = 0;
            for (int i = 0; i < reservationCount; i++) {
                if (reservations[i].bookId != books[b].id) continue;
                place++;
                if (!first) json += ",";
                first = false;
                json += "{\"bookId\":" + to_string(books[b].id)
                        + ",\"bookTitle\":\"" + jsonEscape(books[b].title) + "\""
                        + ",\"position\":" + to_string(place)
                        + ",\"memberId\":" + to_string(reservations[i].memberId)
                        + ",\"memberName\":\"" + jsonEscape(getMemberName(members, memberCount, reservations[i].memberId)) + "\""
                        + ",\"ready\":" + (place <= books[b].copiesAvailable ? "true" : "false") + "}";
            }
        }
        json += "]";
        res.set_header("Cache-Control", "no-store");
        res.set_content(json, "application/json");
    });

    // POST /api/reservations -> join a book's waiting line (form fields: memberId, bookId)
    server.Post("/api/reservations", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int memberId = 0, bookId = 0;
        string error = parseWholeNumber(getParam(req, "memberId"), 1, MAX_ID, memberId);
        if (error != "") { sendError(res, "Member ID: " + error); return; }
        error = parseWholeNumber(getParam(req, "bookId"), 1, MAX_ID, bookId);
        if (error != "") { sendError(res, "Book ID: " + error); return; }

        error = reserveBookRecord(books, bookCount, members, memberCount, issues, issueCount,
                                  reservations, reservationCount, memberId, bookId);
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        int place = queuePosition(reservations, reservationCount, memberId, bookId);
        res.set_content("{\"ok\":true,\"position\":" + to_string(place) + "}", "application/json");
    });

    // POST /api/reservations/cancel -> leave a waiting line (form fields: memberId, bookId)
    server.Post("/api/reservations/cancel", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int memberId = 0, bookId = 0;
        string error = parseWholeNumber(getParam(req, "memberId"), 1, MAX_ID, memberId);
        if (error != "") { sendError(res, "Member ID: " + error); return; }
        error = parseWholeNumber(getParam(req, "bookId"), 1, MAX_ID, bookId);
        if (error != "") { sendError(res, "Book ID: " + error); return; }

        error = cancelReservationRecord(reservations, reservationCount, memberId, bookId);
        if (error != "") { sendError(res, error); return; }
        if (!saveEverything()) {
            sendError(res, SAVE_FAILED_MESSAGE);
            return;
        }
        sendOk(res);
    });

    // ---------- Recommendations ----------

    // GET /api/recommendations?memberId=.. -> books this member has not borrowed
    // that share an author or category with ones they have, best match first.
    server.Get("/api/recommendations", [&](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> lock(dataLock);
        int memberId = 0;
        string error = parseWholeNumber(getParam(req, "memberId"), 1, MAX_ID, memberId);
        if (error != "") { sendError(res, "Member ID: " + error); return; }
        if (findMemberIndex(members, memberCount, memberId) == -1) {
            sendError(res, "No member with ID " + to_string(memberId) + " found.");
            return;
        }

        int picks[MAX_BOOKS];
        string reasons[MAX_BOOKS];
        int found = recommendBooks(books, bookCount, issues, issueCount, memberId, picks, reasons);
        string json = "[";
        for (int i = 0; i < found; i++) {
            if (i > 0) json += ",";
            string bookJson = bookToJson(books[picks[i]]);
            bookJson.pop_back();   // remove the closing }, then add the reason
            json += bookJson + ",\"reason\":\"" + jsonEscape(reasons[i]) + "\"}";
        }
        json += "]";
        res.set_header("Cache-Control", "no-store");
        res.set_content(json, "application/json");
    });

    cout << "Scholar's Nook web server is running." << endl;
    cout << "Open http://localhost:" << PORT << " in your browser." << endl;
    cout << "Press Ctrl+C in this window to stop it." << endl;

    // 127.0.0.1 means only this computer can connect, not other devices.
    if (!server.listen("127.0.0.1", PORT)) {
        cout << "Could not start the server. Is port " << PORT
             << " already used by another program?" << endl;
        return 1;
    }
    return 0;
}
