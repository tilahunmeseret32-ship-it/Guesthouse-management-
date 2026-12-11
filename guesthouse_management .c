/* ======================================================================
   GUESTHOUSE MANAGEMENT SYSTEM  (C Language Project)
   ----------------------------------------------------------------------
   Topics used: Functions, Arrays, Strings, Pointers, Structures,
                File Operations (binary + text)
   Rooms: 100  (floors 1-10, 10 rooms per floor: 101-110, 201-210 ...)

   CHAPTERS
     1. Header files, constants and structures
     2. Global data (arrays)
     3. Utility functions (strings & pointers)
     4. File operations (save / load / receipt)
     5. Room setup and room display
     6. Guest registration
     7. Check-in
     8. Extra services (additional topic)
     9. Check-out and billing
    10. Search and reports (additional topic)
    11. Admin login (additional topic)
    12. Main menu
   ====================================================================== */


/* ======================================================================
   CHAPTER 1: HEADER FILES, CONSTANTS AND STRUCTURES
   ====================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TOTAL_ROOMS   100          /* number of rooms in the guesthouse        */
#define MAX_GUESTS    500          /* max guest records stored            */
#define NAME_LEN      50
#define PHONE_LEN     20
#define DATA_FILE     "guesthouse.dat"  /* binary file: rooms + guests         */
#define RECEIPT_FILE  "receipts.txt" /* text file: printed bills          */
#define ADMIN_PASS    "admin123"

#define TAX_RATE      0.10         /* 10% tax                             */
#define DISCOUNT_RATE 0.10         /* 10% discount for 5+ nights          */

/* Room status */
#define FREE      0
#define OCCUPIED  1

/* Structure: one guesthouse room */
typedef struct {
    int    number;      /* room number, e.g. 101                */
    int    type;        /* 1 = Single, 2 = Double, 3 = Family    */
    float  price;       /* price per night                      */
    int    status;      /* FREE or OCCUPIED                     */
    int    guestId;     /* id of guest staying (0 if free)      */
} Room;

/* Structure: one guest */
typedef struct {
    int    id;
    char   name[NAME_LEN];
    char   phone[PHONE_LEN];
    char   idCard[NAME_LEN];
    int    roomNumber;      /* 0 if not checked in                */
    int    nights;          /* number of nights booked            */
    float  services;        /* total extra services charge        */
    int    active;          /* 1 = currently staying, 0 = left    */
} Guest;


/* ======================================================================
   CHAPTER 2: GLOBAL DATA (ARRAYS)
   ====================================================================== */
Room  rooms[TOTAL_ROOMS];       /* array of 100 rooms   */
Guest guests[MAX_GUESTS];       /* array of guests      */
int   guestCount = 0;           /* how many guests exist */
float totalIncome = 0;          /* income from all check-outs */

/* function prototypes */
void  saveData(void);
void  loadData(void);
void  initRooms(void);
const char *roomTypeName(int type);


/* ======================================================================
   CHAPTER 3: UTILITY FUNCTIONS (STRINGS AND POINTERS)
   ====================================================================== */

/* Read a line safely and remove the newline character */
void readLine(char *buffer, int size)
{
    if (fgets(buffer, size, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
}

/* Read an integer safely */
int readInt(void)
{
    char line[50];
    readLine(line, sizeof(line));
    return atoi(line);
}

/* Convert string to lower case using a pointer */
void toLowerStr(char *dest, const char *src)
{
    while (*src) {
        *dest++ = (char)tolower((unsigned char)*src++);
    }
    *dest = '\0';
}

/* Check if the phone contains only digits (pointer walk) */
int isValidPhone(const char *p)
{
    if (*p == '\0') return 0;
    while (*p) {
        if (!isdigit((unsigned char)*p)) return 0;
        p++;
    }
    return 1;
}

/* Find a guest by id and return a POINTER to it (NULL if not found) */
Guest *findGuestById(int id)
{
    int i;
    for (i = 0; i < guestCount; i++) {
        if (guests[i].id == id) return &guests[i];
    }
    return NULL;
}

/* Find a room by its number and return a POINTER to it */
Room *findRoom(int number)
{
    int i;
    for (i = 0; i < TOTAL_ROOMS; i++) {
        if (rooms[i].number == number) return &rooms[i];
    }
    return NULL;
}

void pauseScreen(void)
{
    printf("\nPress Enter to continue...");
    getchar();
}


/* ======================================================================
   CHAPTER 4: FILE OPERATIONS
   ====================================================================== */

/* Save rooms and guests to a binary file */
void saveData(void)
{
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {
        printf("Error: cannot save data!\n");
        return;
    }
    fwrite(&guestCount, sizeof(int), 1, fp);
    fwrite(&totalIncome, sizeof(float), 1, fp);
    fwrite(rooms, sizeof(Room), TOTAL_ROOMS, fp);
    fwrite(guests, sizeof(Guest), guestCount, fp);
    fclose(fp);
}

/* Load data. Returns silently if the file does not exist yet */
void loadData(void)
{
    FILE *fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) return;

    if (fread(&guestCount, sizeof(int), 1, fp) != 1 ||
        fread(&totalIncome, sizeof(float), 1, fp) != 1 ||
        fread(rooms, sizeof(Room), TOTAL_ROOMS, fp) != TOTAL_ROOMS ||
        fread(guests, sizeof(Guest), guestCount, fp) != (size_t)guestCount) {
        printf("Data file is damaged. Starting fresh.\n");
        guestCount = 0;
        totalIncome = 0;
        initRooms();
        fclose(fp);
        return;
    }
    fclose(fp);
    printf("Previous data loaded (%d guests).\n", guestCount);
}

/* Append a bill to the text file (receipt) */
void writeReceipt(const Guest *g, float room, float discount,
                  float tax, float total)
{
    FILE *fp = fopen(RECEIPT_FILE, "a");
    if (fp == NULL) return;
    fprintf(fp, "-----------------------------------\n");
    fprintf(fp, "Guest : %s (ID %d)\n", g->name, g->id);
    fprintf(fp, "Room  : %d   Nights: %d\n", g->roomNumber, g->nights);
    fprintf(fp, "Room charge : %.2f Birr\n", room);
    fprintf(fp, "Services    : %.2f Birr\n", g->services);
    fprintf(fp, "Discount    : -%.2f Birr\n", discount);
    fprintf(fp, "Tax         : %.2f Birr\n", tax);
    fprintf(fp, "TOTAL       : %.2f Birr\n", total);
    fclose(fp);
}

/* Show all receipts stored in the text file */
void viewReceipts(void)
{
    char line[100];
    FILE *fp = fopen(RECEIPT_FILE, "r");
    if (fp == NULL) {
        printf("No receipts yet.\n");
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        printf("%s", line);
    }
    fclose(fp);
}


/* ======================================================================
   CHAPTER 5: ROOM SETUP AND ROOM DISPLAY
   ====================================================================== */

const char *roomTypeName(int type)
{
    switch (type) {
        case 1:  return "Single";
        case 2:  return "Double";
        default: return "Family";
    }
}

/* Create the 100 guesthouse rooms: 10 floors x 10 rooms */
void initRooms(void)
{
    int floor, r, i = 0;
    for (floor = 1; floor <= 10; floor++) {
        for (r = 1; r <= 10; r++) {
            rooms[i].number  = floor * 100 + r;
            rooms[i].status  = FREE;
            rooms[i].guestId = 0;

            /* rooms 1-5 single, 6-9 double, 10 family on each block */
            if (r <= 5)      { rooms[i].type = 1; rooms[i].price = 1000.0f; }
            else if (r <= 9) { rooms[i].type = 2; rooms[i].price = 1500.0f; }
            else             { rooms[i].type = 3; rooms[i].price = 2000.0f; }
            i++;
        }
    }
}

/* Show every room with its status */
void displayAllRooms(void)
{
    int i;
    printf("\n%-6s %-8s %-8s %-10s\n", "Room", "Type", "Price", "Status");
    printf("--------------------------------------\n");
    for (i = 0; i < TOTAL_ROOMS; i++) {
        printf("%-6d %-8s %-4.0f Birr    %-10s\n", rooms[i].number,
               roomTypeName(rooms[i].type), rooms[i].price,
               rooms[i].status == FREE ? "Free" : "Occupied");
    }
}

/* Show only free rooms, optionally filtered by type (0 = all) */
void displayFreeRooms(int type)
{
    int i, count = 0;
    printf("\nAvailable rooms:\n");
    for (i = 0; i < TOTAL_ROOMS; i++) {
        if (rooms[i].status == FREE && (type == 0 || rooms[i].type == type)) {
            printf("%d(%s) ", rooms[i].number, roomTypeName(rooms[i].type));
            count++;
            if (count % 6 == 0) printf("\n");
        }
    }
    printf("\nTotal available: %d\n", count);
}


/* ======================================================================
   CHAPTER 6: GUEST REGISTRATION
   ====================================================================== */

/* Register a new guest and give an automatic ID */
void registerGuest(void)
{
    Guest *g;

    if (guestCount >= MAX_GUESTS) {
        printf("Guest list is full!\n");
        return;
    }

    g = &guests[guestCount];          /* pointer to the new record */
    memset(g, 0, sizeof(Guest));
    g->id = guestCount + 1;

    printf("\n=== GUEST REGISTRATION ===\n");
    printf("Full name   : ");
    readLine(g->name, NAME_LEN);
    if (strlen(g->name) == 0) {
        printf("Name cannot be empty.\n");
        return;
    }

    do {
        printf("Phone (digits only): ");
        readLine(g->phone, PHONE_LEN);
    } while (!isValidPhone(g->phone));

    printf("ID / Passport number: ");
    readLine(g->idCard, NAME_LEN);

    g->roomNumber = 0;
    g->active = 0;
    guestCount++;
    saveData();
    printf("Registered successfully. Guest ID = %d\n", g->id);
}


/* ======================================================================
   CHAPTER 7: CHECK-IN
   ====================================================================== */

void checkIn(void)
{
    int id, type, roomNo, nights;
    Guest *g;
    Room  *r;

    printf("\n=== CHECK-IN ===\n");
    printf("Guest ID: ");
    id = readInt();
    g = findGuestById(id);
    if (g == NULL)      { printf("Guest not found. Register first.\n"); return; }
    if (g->active)      { printf("This guest is already checked in.\n"); return; }

    printf("Room type (1=Single 1000 Birr, 2=Double 1500 Birr, 3=Family 2000 Birr, 0=All): ");
    type = readInt();
    displayFreeRooms(type);

    printf("Choose room number: ");
    roomNo = readInt();
    r = findRoom(roomNo);
    if (r == NULL)               { printf("Room does not exist.\n"); return; }
    if (r->status == OCCUPIED)   { printf("Room is occupied.\n");    return; }

    printf("Number of nights: ");
    nights = readInt();
    if (nights <= 0) { printf("Invalid nights.\n"); return; }

    /* update both structures through pointers */
    r->status   = OCCUPIED;
    r->guestId  = g->id;
    g->roomNumber = roomNo;
    g->nights   = nights;
    g->services = 0;
    g->active   = 1;

    saveData();
    printf("%s checked in to room %d for %d night(s).\n",
           g->name, roomNo, nights);
}


/* ======================================================================
   CHAPTER 8: EXTRA SERVICES (ADDITIONAL TOPIC)
   Uses an array of strings and an array of prices.
   ====================================================================== */

void addService(void)
{
    const char *names[] = { "Breakfast", "Lunch", "Dinner" };
    float prices[]      = { 150.0f, 200.0f, 300.0f };
    int count = 3, i, id, choice, qty;
    Guest *g;

    printf("\n=== EXTRA SERVICES ===\n");
    printf("Guest ID: ");
    id = readInt();
    g = findGuestById(id);
    if (g == NULL || !g->active) {
        printf("Guest not found or not checked in.\n");
        return;
    }

    for (i = 0; i < count; i++)
        printf("%d. %-10s %.2f Birr\n", i + 1, names[i], prices[i]);

    printf("Choose service: ");
    choice = readInt();
    if (choice < 1 || choice > count) { printf("Invalid.\n"); return; }

    printf("Quantity: ");
    qty = readInt();
    if (qty <= 0) { printf("Invalid.\n"); return; }

    g->services += prices[choice - 1] * qty;
    saveData();
    printf("Added %d x %s. Services total: %.2f Birr\n",
           qty, names[choice - 1], g->services);
}


/* ======================================================================
   CHAPTER 9: CHECK-OUT AND BILLING
   ====================================================================== */

void checkOut(void)
{
    int id;
    Guest *g;
    Room  *r;
    float roomCharge, discount = 0, tax, total;

    printf("\n=== CHECK-OUT ===\n");
    printf("Guest ID: ");
    id = readInt();
    g = findGuestById(id);
    if (g == NULL || !g->active) {
        printf("Guest not found or not checked in.\n");
        return;
    }

    r = findRoom(g->roomNumber);

    /* calculate the bill */
    roomCharge = r->price * g->nights;
    if (g->nights >= 5)
        discount = roomCharge * DISCOUNT_RATE;
    tax   = (roomCharge - discount + g->services) * TAX_RATE;
    total = roomCharge - discount + g->services + tax;

    printf("\n------------- BILL -------------\n");
    printf("Guest        : %s\n", g->name);
    printf("Room         : %d (%s)\n", r->number, roomTypeName(r->type));
    printf("Nights       : %d\n", g->nights);
    printf("Room charge  : %.2f Birr\n", roomCharge);
    printf("Services     : %.2f Birr\n", g->services);
    printf("Discount     : -%.2f Birr\n", discount);
    printf("Tax (10%%)    : %.2f Birr\n", tax);
    printf("TOTAL        : %.2f Birr\n", total);
    printf("--------------------------------\n");

    writeReceipt(g, roomCharge, discount, tax, total);

    /* free the room */
    r->status  = FREE;
    r->guestId = 0;
    g->active  = 0;
    totalIncome += total;

    saveData();
    printf("Check-out completed. Thank you!\n");
}


/* ======================================================================
   CHAPTER 10: SEARCH AND REPORTS (ADDITIONAL TOPIC)
   ====================================================================== */

/* Search guests by part of the name (case-insensitive) */
void searchGuest(void)
{
    char key[NAME_LEN], lowKey[NAME_LEN], lowName[NAME_LEN];
    int i, found = 0;

    printf("\nSearch name: ");
    readLine(key, NAME_LEN);
    toLowerStr(lowKey, key);

    for (i = 0; i < guestCount; i++) {
        toLowerStr(lowName, guests[i].name);
        if (strstr(lowName, lowKey) != NULL) {
            printf("ID %d | %s | %s | Room %d | %s\n",
                   guests[i].id, guests[i].name, guests[i].phone,
                   guests[i].roomNumber,
                   guests[i].active ? "Staying" : "Not staying");
            found++;
        }
    }
    if (!found) printf("No guest found.\n");
}

/* Compare function used by sorting (works on pointers) */
int compareByName(const Guest *a, const Guest *b)
{
    return strcmp(a->name, b->name);
}

/* List guests sorted by name using an array of POINTERS (bubble sort) */
void listGuestsSorted(void)
{
    Guest *ptr[MAX_GUESTS], *tmp;
    int i, j;

    for (i = 0; i < guestCount; i++) ptr[i] = &guests[i];

    for (i = 0; i < guestCount - 1; i++) {
        for (j = 0; j < guestCount - i - 1; j++) {
            if (compareByName(ptr[j], ptr[j + 1]) > 0) {
                tmp = ptr[j]; ptr[j] = ptr[j + 1]; ptr[j + 1] = tmp;
            }
        }
    }

    printf("\n%-4s %-25s %-15s %-6s\n", "ID", "Name", "Phone", "Room");
    printf("---------------------------------------------------\n");
    for (i = 0; i < guestCount; i++) {
        printf("%-4d %-25s %-15s %-6d\n", ptr[i]->id, ptr[i]->name,
               ptr[i]->phone, ptr[i]->roomNumber);
    }
    if (guestCount == 0) printf("No guests registered.\n");
}

/* Guesthouse statistics */
void showStatistics(void)
{
    int i, occupied = 0, singles = 0, doubles = 0, families = 0;

    for (i = 0; i < TOTAL_ROOMS; i++) {
        if (rooms[i].status == OCCUPIED) {
            occupied++;
            if (rooms[i].type == 1) singles++;
            else if (rooms[i].type == 2) doubles++;
            else families++;
        }
    }
    printf("\n=== GUESTHOUSE STATISTICS ===\n");
    printf("Total rooms     : %d\n", TOTAL_ROOMS);
    printf("Occupied rooms  : %d (Single %d, Double %d, Family %d)\n",
           occupied, singles, doubles, families);
    printf("Free rooms      : %d\n", TOTAL_ROOMS - occupied);
    printf("Occupancy rate  : %.1f%%\n", occupied * 100.0 / TOTAL_ROOMS);
    printf("Registered guests: %d\n", guestCount);
    printf("Total income    : %.2f Birr\n", totalIncome);
}


/* ======================================================================
   CHAPTER 11: ADMIN LOGIN (ADDITIONAL TOPIC)
   ====================================================================== */

int adminLogin(void)
{
    char pass[30];
    int tries;
    for (tries = 0; tries < 3; tries++) {
        printf("Admin password: ");
        readLine(pass, sizeof(pass));
        if (strcmp(pass, ADMIN_PASS) == 0) return 1;
        printf("Wrong password.\n");
    }
    return 0;
}

/* Reset all data (admin only) */
void resetSystem(void)
{
    char sure[10];
    printf("This deletes ALL data. Type YES to confirm: ");
    readLine(sure, sizeof(sure));
    if (strcmp(sure, "YES") == 0) {
        guestCount = 0;
        totalIncome = 0;
        initRooms();
        remove(RECEIPT_FILE);
        saveData();
        printf("System reset.\n");
    } else {
        printf("Cancelled.\n");
    }
}


/* ======================================================================
   CHAPTER 12: MAIN MENU
   ====================================================================== */

void adminMenu(void)
{
    int c;
    if (!adminLogin()) { printf("Access denied.\n"); return; }
    do {
        printf("\n--- ADMIN MENU ---\n");
        printf("1. Statistics\n2. View receipts\n3. Reset system\n0. Back\n");
        printf("Choice: ");
        c = readInt();
        switch (c) {
            case 1: showStatistics(); break;
            case 2: viewReceipts();   break;
            case 3: resetSystem();    break;
        }
    } while (c != 0);
}

int main(void)
{
    int choice;

    initRooms();       /* create 100 rooms first                    */
    loadData();        /* then overwrite with saved data if exists  */

    do {
        printf("\n==========================================\n");
        printf("        GUESTHOUSE MANAGEMENT SYSTEM\n");
        printf("==========================================\n");
        printf(" 1. Register guest\n");
        printf(" 2. Check-in\n");
        printf(" 3. Add extra service\n");
        printf(" 4. Check-out\n");
        printf(" 5. Show all rooms (100)\n");
        printf(" 6. Show free rooms\n");
        printf(" 7. Search guest\n");
        printf(" 8. List guests (sorted by name)\n");
        printf(" 9. Admin menu\n");
        printf(" 0. Exit\n");
        printf("Choice: ");
        choice = readInt();

        switch (choice) {
            case 1: registerGuest();      break;
            case 2: checkIn();            break;
            case 3: addService();         break;
            case 4: checkOut();           break;
            case 5: displayAllRooms();    break;
            case 6: displayFreeRooms(0);  break;
            case 7: searchGuest();        break;
            case 8: listGuestsSorted();   break;
            case 9: adminMenu();          break;
            case 0: saveData(); printf("Goodbye!\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);

    return 0;
}
