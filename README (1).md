# Guesthouse Management System

A 100-room guesthouse manager, written in C (console) with a web GUI version.

## Features
- Guest registration (with phone validation)
- Check-in / check-out with automatic bill (5+ nights = 10% discount, 10% tax). Rooms: Single 1000, Double 1500, Family 2000 Birr per night
- Extra services (breakfast 150, lunch 200, dinner 300 Birr)
- Search guests, sorted guest list, statistics, admin menu
- Data saved to files (`guesthouse.dat`, `receipts.txt`)

## C concepts used
Functions, arrays, strings, pointers, structures, file operations.

## Build and run (console version)
```
make
./guesthouse
```
Admin password: `admin123`

## GUI version
Open `index.html` in any browser (data is saved in the browser).

## Files
| File | Purpose |
|------|---------|
| guesthouse_management.c | Full C source, 12 commented chapters |
| index.html | GUI version |
| Makefile | Build script |
