#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_BOOKS 200
#define MAX_CUSTOMERS 200
#define BOOK_FILE "books.txt"
#define CUSTOMER_FILE "customers.txt"

typedef struct {
    int id;
    char name[128];
    char author[128];
    float price;
    int qty;
} Book;

typedef struct {
    int id;
    char name[128];
    char phone[32];   // must be exactly 10 digits
    int locked;       // 0 = active, 1 = locked
    int borrowed;     // total borrowed books
} Customer;

/* ---------- Utilities ---------- */
void trimNewline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = '\0';
}
void replaceChar(char *s, char from, char to) {
    for (; *s; ++s) if (*s == from) *s = to;
}
int hasDigit(const char *s) {
    if (!s) return 0;
    while (*s) if (isdigit((unsigned char)*s++)) return 1;
    return 0;
}
int isAllDigits(const char *s) {
    if (!s || *s == '\0') return 0;
    while (*s) if (!isdigit((unsigned char)*s++)) return 0;
    return 1;
}
void toLowerCopy(const char *src, char *dst, size_t dstSize) {
    if (!src || !dst || dstSize==0) return;
    size_t i;
    for (i=0; i+1<dstSize && src[i]; ++i) dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}
int containsSubstringCaseInsensitive(const char *text, const char *sub) {
    if (!text || !sub) return 0;
    char a[512], b[512];
    toLowerCopy(text, a, sizeof(a));
    toLowerCopy(sub, b, sizeof(b));
    return strstr(a,b) != NULL;
}

/* read a line from stdin and sanitize '|' char */
void readLine(const char *prompt, char *out, size_t outSize) {
    char buf[512];
    printf("%s", prompt);
    if (!fgets(buf, sizeof(buf), stdin)) {
        clearerr(stdin);
        buf[0] = '\0';
    }
    trimNewline(buf);
    replaceChar(buf, '|', ' '); // sanitize
    if (outSize>0) {
        strncpy(out, buf, outSize-1);
        out[outSize-1] = '\0';
    }
}

int readIntRange(const char *prompt, int min, int max) {
    char buf[256]; long val; char *endptr;
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (buf[0]=='\0') { printf("Input cannot be empty. Try again.\n"); continue; }
        val = strtol(buf, &endptr, 10);
        if (*endptr != '\0') { printf("Invalid integer. Try again.\n"); continue; }
        if (val < min || val > max) { printf("Enter number between %d and %d.\n", min, max); continue; }
        return (int)val;
    }
}
float readPositiveFloat(const char *prompt) {
    char buf[256]; char *endptr; double v;
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (buf[0]=='\0') { printf("Input cannot be empty.\n"); continue; }
        v = strtod(buf, &endptr);
        if (*endptr != '\0') { printf("Invalid number. Try again.\n"); continue; }
        if (!(v > 0.0)) { printf("Enter number > 0.\n"); continue; }
        return (float)v;
    }
}
void readStringNoDigits(const char *prompt, char *out, size_t outSize) {
    char buf[256];
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (buf[0]=='\0') { printf("Cannot be empty.\n"); continue; }
        if (hasDigit(buf)) { printf("Cannot contain digits.\n"); continue; }
        strncpy(out, buf, outSize-1); out[outSize-1]='\0';
        return;
    }
}
void readPhoneExact10(const char *prompt, char *out, size_t outSize) {
    char buf[256];
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        size_t L = strlen(buf);
        if (L != 10 || !isAllDigits(buf)) {
            printf("Phone must be exactly 10 digits. Try again.\n");
            continue;
        }
        strncpy(out, buf, outSize-1); out[outSize-1] = '\0';
        return;
    }
}
int readYesNo(const char *prompt) {
    char buf[32];
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (buf[0]=='y' || buf[0]=='Y') return 1;
        if (buf[0]=='n' || buf[0]=='N') return 0;
        printf("Enter y or n.\n");
    }
}

/* ---------- Persistence (text files) ---------- */
void saveBooks(Book books[], int bookCount) {
    FILE *f = fopen(BOOK_FILE, "w");
    if (!f) { perror("saveBooks fopen"); return; }
    for (int i=0;i<bookCount;i++) {
        fprintf(f, "%d|%s|%s|%.2f|%d\n",
                books[i].id, books[i].name, books[i].author, books[i].price, books[i].qty);
    }
    fclose(f);
}
void loadBooks(Book books[], int *bookCount) {
    *bookCount = 0;
    FILE *f = fopen(BOOK_FILE, "r");
    if (!f) return;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        trimNewline(line);
        if (line[0]=='\0') continue;
        char *saveptr = NULL;
        char *tok = strtok_r(line, "|", &saveptr);
        if (!tok) continue;
        Book b; memset(&b,0,sizeof(b));
        b.id = (int)strtol(tok, NULL, 10);

        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; strncpy(b.name, tok, sizeof(b.name)-1);
        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; strncpy(b.author, tok, sizeof(b.author)-1);
        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; b.price = (float)strtod(tok,NULL);
        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; b.qty = (int)strtol(tok,NULL,10);

        books[(*bookCount)++] = b;
        if (*bookCount >= MAX_BOOKS) break;
    }
    fclose(f);
}
void saveCustomers(Customer customers[], int customerCount) {
    FILE *f = fopen(CUSTOMER_FILE, "w");
    if (!f) { perror("saveCustomers fopen"); return; }
    for (int i=0;i<customerCount;i++) {
        fprintf(f, "%d|%s|%s|%d|%d\n",
                customers[i].id, customers[i].name, customers[i].phone,
                customers[i].locked, customers[i].borrowed);
    }
    fclose(f);
}
void loadCustomers(Customer customers[], int *customerCount) {
    *customerCount = 0;
    FILE *f = fopen(CUSTOMER_FILE, "r");
    if (!f) return;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        trimNewline(line);
        if (line[0]=='\0') continue;
        char *saveptr = NULL;
        char *tok = strtok_r(line, "|", &saveptr);
        if (!tok) continue;
        Customer c; memset(&c,0,sizeof(c));
        c.id = (int)strtol(tok, NULL, 10);

        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; strncpy(c.name, tok, sizeof(c.name)-1);
        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; strncpy(c.phone, tok, sizeof(c.phone)-1);
        tok = strtok_r(NULL, "|", &saveptr); if (!tok) continue; c.locked = (int)strtol(tok,NULL,10);
        tok = strtok_r(NULL, "|", &saveptr); if (!tok) c.borrowed = 0; else c.borrowed = (int)strtol(tok,NULL,10);

        customers[(*customerCount)++] = c;
        if (*customerCount >= MAX_CUSTOMERS) break;
    }
    fclose(f);
}

/* ---------- Helpers ---------- */
int getNextBookId(Book books[], int bookCount, int *nextBookId) {
    for (int id=1; id<*nextBookId; ++id) {
        int used=0;
        for (int i=0;i<bookCount;i++) if (books[i].id==id){ used=1; break; }
        if (!used) return id;
    }
    return (*nextBookId)++;
}
int getNextCustomerId(Customer customers[], int customerCount, int *nextCustomerId) {
    for (int id=1; id<*nextCustomerId; ++id) {
        int used=0;
        for (int i=0;i<customerCount;i++) if (customers[i].id==id){ used=1; break; }
        if (!used) return id;
    }
    return (*nextCustomerId)++;
}
int findBookIndexById(Book books[], int bookCount, int id) {
    for (int i=0;i<bookCount;i++) if (books[i].id==id) return i;
    return -1;
}
int findCustomerIndexById(Customer customers[], int customerCount, int id) {
    for (int i=0;i<customerCount;i++) if (customers[i].id==id) return i;
    return -1;
}
int isDuplicateBookName(Book books[], int bookCount, const char *name, int skip) {
    for (int i=0;i<bookCount;i++) if (i!=skip && strcmp(books[i].name,name)==0) return 1;
    return 0;
}
int isDuplicateBookPrice(Book books[], int bookCount, float price, int skip) {
    for (int i=0;i<bookCount;i++) if (i!=skip && books[i].price==price) return 1;
    return 0;
}
int isDuplicateCustomerPhone(Customer customers[], int customerCount, const char *phone, int skip) {
    for (int i=0;i<customerCount;i++) if (i!=skip && strcmp(customers[i].phone, phone)==0) return 1;
    return 0;
}

/* ---------- Book functions ---------- */
void displayBooks(Book books[], int bookCount) {
    if (bookCount==0){ printf("No books.\n"); return; }
    printf("\n+----+------------------------------+------------------+----------+-----+\n");
    printf("| ID | Name                         | Author           | Price    | Qty |\n");
    printf("+----+------------------------------+------------------+----------+-----+\n");
    for (int i=0;i<bookCount;i++) {
        printf("|%-3d | %-28s | %-16s | %-8.2f | %-3d |\n",
               books[i].id, books[i].name, books[i].author, books[i].price, books[i].qty);
    }
    printf("+----+------------------------------+------------------+----------+-----+\n");
}
void addBook(Book books[], int *bookCount, int *nextBookId) {
    if (*bookCount >= MAX_BOOKS) { printf("Book list full.\n"); return; }
    Book b; memset(&b,0,sizeof(b));
    b.id = getNextBookId(books, *bookCount, nextBookId);
    readStringNoDigits("Enter book name: ", b.name, sizeof(b.name));
    while (isDuplicateBookName(books, *bookCount, b.name, -1)) { printf("Name exists. "); readStringNoDigits("Enter book name: ", b.name, sizeof(b.name)); }
    readStringNoDigits("Enter author: ", b.author, sizeof(b.author));
    while (1) { b.price = readPositiveFloat("Enter price: "); if (!isDuplicateBookPrice(books, *bookCount, b.price, -1)) break; printf("Price exists.\n"); }
    b.qty = readIntRange("Enter quantity: ", 0, 1000000);
    books[(*bookCount)++] = b;
    saveBooks(books, *bookCount);
    printf("Book added. ID=%d\n", b.id);
}
void updateBook(Book books[], int bookCount) {
    if (bookCount==0) { printf("No books.\n"); return; }
    int id = readIntRange("Enter book ID to update: ", 1, 2147483647);
    int idx = findBookIndexById(books, bookCount, id);
    if (idx==-1) { printf("Not found.\n"); return; }
    Book *p = &books[idx];
    printf("Updating book (current name: %s)\n", p->name);
    readStringNoDigits("New name: ", p->name, sizeof(p->name));
    readStringNoDigits("New author: ", p->author, sizeof(p->author));
    while (1) { p->price = readPositiveFloat("New price: "); if (!isDuplicateBookPrice(books, bookCount, p->price, idx)) break; printf("Price exists.\n"); }
    p->qty = readIntRange("New quantity: ", 0, 1000000);
    saveBooks(books, bookCount);
    printf("Book updated.\n");
}
void deleteBook(Book books[], int *bookCount) {
    if (*bookCount==0) { printf("No books.\n"); return; }
    int id = readIntRange("Enter book ID to delete: ", 1, 2147483647);
    int idx = findBookIndexById(books, *bookCount, id);
    if (idx==-1) { printf("Not found.\n"); return; }
    if (readYesNo("Delete this book? (y/n): ")) {
        for (int i=idx;i<*bookCount-1;i++) books[i]=books[i+1];
        (*bookCount)--;
        saveBooks(books, *bookCount);
        printf("Deleted.\n");
    } else printf("Cancelled.\n");
}
void searchBook(Book books[], int bookCount) {
    if (bookCount==0) { printf("No books.\n"); return; }
    char kw[256];
    readLine("Enter part of book name or author: ", kw, sizeof(kw));
    trimNewline(kw);
    if (kw[0]=='\0') { printf("Keyword empty.\n"); return; }
    int found=0;
    printf("\n+----+------------------------------+------------------+----------+-----+\n");
    for (int i=0;i<bookCount;i++) {
        if (containsSubstringCaseInsensitive(books[i].name, kw) || containsSubstringCaseInsensitive(books[i].author, kw)) {
            printf("|%-3d | %-28s | %-16s | %-8.2f | %-3d |\n",
                   books[i].id, books[i].name, books[i].author, books[i].price, books[i].qty);
            found=1;
        }
    }
    printf("+----+------------------------------+------------------+----------+-----+\n");
    if (!found) printf("No matching books.\n");
}

/* ---------- Customer functions ---------- */
void displayCustomers(Customer customers[], int customerCount) {
    if (customerCount==0){ printf("No customers.\n"); return; }
    printf("\n+----+------------------------+---------------+--------+----------+\n");
    printf("| ID | Name                   | Phone         | Status | Borrowed |\n");
    printf("+----+------------------------+---------------+--------+----------+\n");
    for (int i=0;i<customerCount;i++) {
        printf("|%-3d | %-22s | %-13s | %-6s | %-8d |\n",
               customers[i].id, customers[i].name, customers[i].phone,
               customers[i].locked ? "Locked" : "Active", customers[i].borrowed);
    }
    printf("+----+------------------------+---------------+--------+----------+\n");
}
void addCustomer(Customer customers[], int *customerCount, int *nextCustomerId) {
    if (*customerCount >= MAX_CUSTOMERS) { printf("Full.\n"); return; }
    Customer c; memset(&c,0,sizeof(c));
    c.id = getNextCustomerId(customers, *customerCount, nextCustomerId);
    readStringNoDigits("Enter name: ", c.name, sizeof(c.name));
    readPhoneExact10("Enter phone (10 digits): ", c.phone, sizeof(c.phone));
    if (isDuplicateCustomerPhone(customers, *customerCount, c.phone, -1)) { printf("Phone already exists.\n"); return; }
    c.locked = 0;
    c.borrowed = 0;
    customers[(*customerCount)++] = c;
    saveCustomers(customers, *customerCount);
    printf("Customer added. ID=%d\n", c.id);
}
void updateCustomer(Customer customers[], int customerCount) {
    if (customerCount==0) { printf("No customers.\n"); return; }
    int id = readIntRange("Enter customer ID to update: ", 1, 2147483647);
    int idx = findCustomerIndexById(customers, customerCount, id);
    if (idx==-1) { printf("Not found.\n"); return; }
    Customer *p = &customers[idx];
    printf("Updating customer (current name: %s)\n", p->name);
    readStringNoDigits("New name: ", p->name, sizeof(p->name));
    readPhoneExact10("New phone (10 digits): ", p->phone, sizeof(p->phone));
    if (isDuplicateCustomerPhone(customers, customerCount, p->phone, idx)) { printf("Phone already used by another.\n"); return; }
    saveCustomers(customers, customerCount);
    printf("Customer updated.\n");
}
void lockCustomer(Customer customers[], int customerCount) {
    if (customerCount==0) { printf("No customers.\n"); return; }
    int id = readIntRange("Enter customer ID to lock: ", 1, 2147483647);
    int idx = findCustomerIndexById(customers, customerCount, id);
    if (idx==-1) { printf("Customer not found.\n"); return; }
    if (customers[idx].locked) { printf("Customer already locked.\n"); return; }
    customers[idx].locked = 1;
    saveCustomers(customers, customerCount);
    printf("Customer ID %d locked.\n", customers[idx].id);
}
void unlockCustomer(Customer customers[], int customerCount) {
    if (customerCount==0) { printf("No customers.\n"); return; }
    int id = readIntRange("Enter customer ID to unlock: ", 1, 2147483647);
    int idx = findCustomerIndexById(customers, customerCount, id);
    if (idx==-1) { printf("Customer not found.\n"); return; }
    if (!customers[idx].locked) { printf("Customer is not locked.\n"); return; }
    customers[idx].locked = 0;
    saveCustomers(customers, customerCount);
    printf("Customer ID %d unlocked.\n", customers[idx].id);
}
void searchCustomer(Customer customers[], int customerCount) {
    if (customerCount==0) { printf("No customers.\n"); return; }
    char kw[256];
    readLine("Enter part of customer name: ", kw, sizeof(kw));
    if (kw[0]=='\0') { printf("Keyword empty.\n"); return; }
    int found=0;
    printf("\n+----+------------------------+---------------+--------+----------+\n");
    for (int i=0;i<customerCount;i++) {
        if (containsSubstringCaseInsensitive(customers[i].name, kw)) {
            printf("|%-3d | %-22s | %-13s | %-6s | %-8d |\n",
                   customers[i].id, customers[i].name, customers[i].phone,
                   customers[i].locked ? "Locked":"Active", customers[i].borrowed);
            found=1;
        }
    }
    printf("+----+------------------------+---------------+--------+----------+\n");
    if (!found) printf("No matching customers.\n");
}

/* ---------- Borrow/Return ---------- */
void borrowBook(Book books[], int bookCount, Customer customers[], int customerCount) {
    if (bookCount==0 || customerCount==0) { printf("No books or customers.\n"); return; }
    int cid = readIntRange("Customer ID: ", 1, 2147483647);
    int cidx = findCustomerIndexById(customers, customerCount, cid);
    if (cidx==-1) { printf("Customer not found.\n"); return; }
    if (customers[cidx].locked) { printf("Customer is locked. Cannot borrow.\n"); return; }

    int bid = readIntRange("Book ID: ", 1, 2147483647);
    int bidx = findBookIndexById(books, bookCount, bid);
    if (bidx==-1) { printf("Book not found.\n"); return; }
    if (books[bidx].qty <= 0) { printf("No stock available.\n"); return; }

    int q = readIntRange("Quantity to borrow: ", 1, books[bidx].qty);
    books[bidx].qty -= q;
    customers[cidx].borrowed += q;
    saveBooks(books, bookCount);
    saveCustomers(customers, customerCount);
    printf("Borrow successful: %s borrowed %d of %s\n", customers[cidx].name, q, books[bidx].name);
}
void returnBook(Book books[], int bookCount, Customer customers[], int customerCount) {
    if (bookCount==0 || customerCount==0) { printf("No books or customers.\n"); return; }
    int cid = readIntRange("Customer ID: ", 1, 2147483647);
    int cidx = findCustomerIndexById(customers, customerCount, cid);
    if (cidx==-1) { printf("Customer not found.\n"); return; }
    if (customers[cidx].borrowed == 0) { printf("This customer has not borrowed any books.\n"); return; }

    int bid = readIntRange("Book ID to return into stock: ", 1, 2147483647);
    int bidx = findBookIndexById(books, bookCount, bid);
    if (bidx==-1) { printf("Book not found.\n"); return; }

    int q = readIntRange("Quantity to return: ", 1, customers[cidx].borrowed);
    books[bidx].qty += q;
    customers[cidx].borrowed -= q;
    saveBooks(books, bookCount);
    saveCustomers(customers, customerCount);
    printf("Return successful: %s returned %d of %s\n", customers[cidx].name, q, books[bidx].name);
}

/* ---------- Menus ---------- */
void printMenu(const char *title, const char *options[], int n) {
    int width = 50;
    printf("\n+--------------------------------------------------+\n");
    int pad = (width - (int)strlen(title)) / 2;
    if (pad < 0) pad = 0;
    printf("|%*s%s%*s|\n", pad, "", title, width-pad-(int)strlen(title), "");
    printf("+--------------------------------------------------+\n");
    for (int i=0;i<n;i++) printf("| %d. %-44s |\n", i+1, options[i]);
    printf("+--------------------------------------------------+\n");
}

void bookMenu(Book books[], int *bookCount, int *nextBookId, Customer customers[], int customerCount) {
    const char *ops[] = {"Add Book", "Update Book", "Delete Book", "Search Book", "Display Books", "Back"};
    while (1) {
        printMenu("Book Management", ops, 6);
        int c = readIntRange("Choose: ", 1, 6);
        switch (c) {
            case 1: addBook(books, bookCount, nextBookId); break;
            case 2: updateBook(books, *bookCount); break;
            case 3: deleteBook(books, bookCount); break;
            case 4: searchBook(books, *bookCount); break;
            case 5: displayBooks(books, *bookCount); break;
            case 6: return;
        }
    }
}

void customerMenu(Customer customers[], int *customerCount, int *nextCustomerId, Book books[], int bookCount) {
    const char *ops[] = {"Add Customer", "Update Customer", "Lock Customer", "Unlock Customer", "Search Customer", "Display Customers", "Back"};
    while (1) {
        printMenu("Customer Management", ops, 7);
        int c = readIntRange("Choose: ", 1, 7);
        switch (c) {
            case 1: addCustomer(customers, customerCount, nextCustomerId); break;
            case 2: updateCustomer(customers, *customerCount); break;
            case 3: lockCustomer(customers, *customerCount); break;
            case 4: unlockCustomer(customers, *customerCount); break;
            case 5: searchCustomer(customers, *customerCount); break;
            case 6: displayCustomers(customers, *customerCount); break;
            case 7: return;
        }
    }
}

/* ---------- Main ---------- */
int main(void) {
    static Book books[MAX_BOOKS];
    static Customer customers[MAX_CUSTOMERS];
    int bookCount = 0, customerCount = 0;
    int nextBookId = 1, nextCustomerId = 1;

    loadBooks(books, &bookCount);
    loadCustomers(customers, &customerCount);

    // compute next ids based on loaded data
    for (int i=0;i<bookCount;i++) if (books[i].id >= nextBookId) nextBookId = books[i].id + 1;
    for (int i=0;i<customerCount;i++) if (customers[i].id >= nextCustomerId) nextCustomerId = customers[i].id + 1;

    const char *ops[] = {"Book Management", "Customer Management", "Borrow Book", "Return Book", "Exit"};
    while (1) {
        printMenu("Library Management System", ops, 5);
        int c = readIntRange("Choose: ", 1, 5);
        switch (c) {
            case 1: bookMenu(books, &bookCount, &nextBookId, customers, customerCount); break;
            case 2: customerMenu(customers, &customerCount, &nextCustomerId, books, bookCount); break;
            case 3: borrowBook(books, bookCount, customers, customerCount); break;
            case 4: returnBook(books, bookCount, customers, customerCount); break;
            case 5: printf("Bye!\n"); return 0;
        }
    }
    return 0;
}
