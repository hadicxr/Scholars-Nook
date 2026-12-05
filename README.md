# scholar’s nook

hey! this is scholar’s nook, a library management system for small libraries that still keep their books and members on paper or in spreadsheets. one librarian, one screen: books, members, borrowing, fines, all saved between runs.

it's my CS110 (programming fundamentals) semester project at SEECS, NUST. it's written in plain C++, with a small web page on top so it actually looks like something.

<!--
  HOW TO ADD THE SCREENSHOT:
  1. run the app and open http://localhost:8080
  2. take a screenshot (windows: win + shift + s) and save it as preview.png
  3. put it in the assets folder of this project
  4. git add . ; git commit -m "add screenshot" ; git push
  the line below already points at assets/preview.png, so it shows up on its own
-->
![the app](assets/preview.png)

## what's in here

- **books:** add, view, edit and delete (id, title, author, category, copies, and whether it was bought or donated)
- **members:** register, view, edit and delete (id, name, contact, warnings, fine rate)
- **issue and return:** checks the member and book exist, checks a copy is free, sets a due date 14 days out, and works out the fine on return
- **overdue list:** everything that's late on a chosen date, with the fine so far
- **search:** by id, title or author, with a bubble sort i wrote myself for title or availability
- **fuzzy search:** typos are fine, "hary poter" still finds "Harry Potter"
- **smart escalating fines:** a late return gives a warning plus a normal per-day fine. from 3 warnings the daily rate goes up, and goes up again with every further late return. on-time returns take warnings off, so there's a way back
- **waitlist (stretch goal):** when a book has no free copy, members can queue up. when a copy comes back it's held for whoever is first in line
- **recommendations (stretch goal):** suggests books by the same author or in the same category as ones a member has borrowed before
- everything is saved to text files, and a missing or messy file never crashes the app

there's also a console version (`main.cpp`) that uses the same rules. the waitlist, book source and recommendations are web-only for now.

## how the fines work

all the numbers are named constants at the top of `core.h`, so they're easy to test and change.

| setting | value |
| --- | --- |
| loan length | 14 days |
| normal fine | Rs 10 per day late |
| warnings before the rate rises | 3 |
| increase per extra warning | +25% of the normal rate |
| warnings removed by an on-time return | 1 |
| highest fine rate | 3.0x |

| warnings when returning late | rate | fine per day |
| --- | --- | --- |
| 0, 1 or 2 | 1.00x | Rs 10.00 |
| 3 | 1.25x | Rs 12.50 |
| 4 | 1.50x | Rs 15.00 |
| 5 | 1.75x | Rs 17.50 |
| 10 or more | 3.00x | Rs 30.00 |

a member is charged at the rate they had *before* that return, then the new warning is added.

## fuzzy search, quickly

it uses **edit distance** (the levenshtein algorithm): the fewest single-letter changes (add one, remove one, or swap one) needed to turn one text into another. "hobit" to "hobbit" is 1 change. it allows up to 2, ranks the results with the closest first, and compare against the whole title and each word in it. the search text needs at least 3 letters.

## how it's built

- plain C++ with arrays, structs, functions and file handling
- `core.h` holds all the rules, with no input or output in it, so the console and the web page share exactly the same logic
- `server.cpp` is a tiny local web server that calls those rules
- [cpp-httplib](https://github.com/yhirose/cpp-httplib) (one header file) for the server
- plain html, css and javascript for the page, no frameworks, no build step
- [Baloo 2](https://fonts.google.com/specimen/Baloo+2) from google fonts

## what you need

- a C++ compiler that supports C++17 (i use g++)
- a web browser
- internet for the first page load, since the font comes from google fonts

## compile and run

run these from the project folder (the one that contains `src`, `web` and `data`).

**web version**

```
g++ -std=c++17 src/server.cpp -o server.exe -lws2_32
server.exe
```

on mac or linux use `g++ -std=c++17 src/server.cpp -o server -pthread` and run `./server`.

then open **http://localhost:8080** in your browser. press ctrl+c in the terminal to stop it.

**console version**

```
g++ -std=c++17 src/main.cpp -o library.exe
library.exe
```

the server only listens on your own computer (127.0.0.1), so nobody else on your network can open it.

the first time you run it with no saved data, it loads a few sample books and members and saves them. make sure the `data` folder exists, or it can't save.

## example session

1. open the **books** tab and add a book: id `10`, "Dune", "Frank Herbert", "SciFi", `2` copies, source "Donated"
2. type "dun" in search, pick "by title, typos allowed", and it comes up
3. open **members** and register member `3`, "Sara Khan", contact `0300-1234567`
4. open **issue & return**, set the date to 1/1/2027, and issue book `10` to member `3`. it says "Due on 15/1/2027"
5. change the date to 20/1/2027, and return it. you get "Returned 5 day(s) late. Fine: Rs 50.00" and the member's warnings go from 0 to 1
6. with the date still at 20/1/2027, the **overdue** list shows anything else that's late
7. open **recommendations**, enter member `3`, and see books like the ones they borrowed

## data files

everything is saved in the `data` folder, one record per line, fields split by `|`.

| file | line looks like |
| --- | --- |
| `books.txt` | `id\|title\|author\|category\|copies\|source` |
| `members.txt` | `id\|name\|contact\|warnings\|fineMultiplier` |
| `issues.txt` | `memberId\|bookId\|issueDay\|issueMonth\|issueYear\|dueDay\|dueMonth\|dueYear\|returned` |
| `reservations.txt` | `memberId\|bookId` (line order is the waiting order) |

older `books.txt` files with 5 fields still load, and those books count as bought. lines that are broken get skipped instead of crashing the app, and a missing file just means starting empty.

## folder structure

```
scholars-nook/
├── src/
│   ├── core.h        all the rules and file handling
│   ├── server.cpp    the web server
│   ├── main.cpp      the console version
│   └── httplib.h     cpp-httplib (not ours, see below)
├── web/
│   └── index.html    the whole web page
├── data/             saved books, members, issues and waitlist
├── assets/
│   ├── favicon.png   the logo
│   └── preview.png   the screenshot in this readme
└── README.md
```

## editing stuff

press ctrl+f and search for these:

| search for | in | what it does |
| --- | --- | --- |
| `BASE_FINE_PER_DAY` | `core.h` | the normal fine per day |
| `WARNING_LIMIT` | `core.h` | warnings before the fine rate starts rising |
| `FINE_INCREASE_PERCENT` | `core.h` | how much the rate rises each time |
| `LOAN_DAYS` | `core.h` | how long a book can be kept |
| `MAX_EDIT_DISTANCE` | `core.h` | how many typos fuzzy search allows |
| `MAX_BOOKS` | `core.h` | how many books fit (members, issues and reservations have their own limits next to it) |
| `const int PORT` | `server.cpp` | the port the web page runs on |
| `:root` | `index.html` | all the colours |
| `<title>` | `index.html` | the text on the browser tab |

## good to know

- it holds up to 100 books, 100 members, 500 issue records and 200 waitlist places
- there's no login, since it's meant for one librarian on one computer
- dates are plain day, month and year numbers. the date boxes start as today, and you can change them to test late returns

## made by

abdul hadi qureshi, reg. no. 585186, section CS16E

BS computer science, first year, SEECS, NUST, Islamabad. CS110 semester project, built solo.

## acknowledgements

- [cpp-httplib](https://github.com/yhirose/cpp-httplib) by Yuji Hirose (MIT license), used as the web server library
- the Levenshtein edit distance algorithm, used for fuzzy search
- [Baloo 2](https://fonts.google.com/specimen/Baloo+2) font from google fonts

<p align="center">
  <img src="assets/favicon.png" width="72" alt="cwypt">
  <br>
  <sub>made by hadi · cwypt</sub>
</p>
