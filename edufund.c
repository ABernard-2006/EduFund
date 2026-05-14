/*
 * EduFund - College Student Allowance Tracker
 * A lightweight, terminal-based cash allowance management tool
 * for college students.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ─────────────────────────────────────────
   CONSTANTS & CONFIG
   ───────────────────────────────────────── */
#define MAX_TRANSACTIONS 500
#define FILE_NAME        "edufund_records.txt"
#define LIMITS_FILE      "edufund_limits.txt"

/* Transaction types */
#define TYPE_INCOME  1
#define TYPE_EXPENSE 2

/* Categories */
#define CAT_ALLOWANCE  "Allowance"
#define CAT_ACADEMIC   "Academic"
#define CAT_FOOD       "Food"
#define CAT_TRANSPORT  "Transport"
#define CAT_LEISURE    "Leisure"
#define CAT_OTHER      "Other"

/* ─────────────────────────────────────────
   DATA STRUCTURES
   ───────────────────────────────────────── */
struct Transaction {
    int   transactionID;
    char  date[50];
    char  description[50];
    char  category[20];
    float amount;
    int   type; /* 1 = income, 2 = expense */
};

struct Limits {
    float academic;
    float food;
    float transport;
    float leisure;
    float other;
};

/* ─────────────────────────────────────────
   GLOBALS
   ───────────────────────────────────────── */
struct Transaction transactions[MAX_TRANSACTIONS];
int   transactionCount = 0;
struct Limits spendingLimits = {0, 0, 0, 0, 0};

/* ─────────────────────────────────────────
   UTILITY FUNCTIONS
   ───────────────────────────────────────── */
void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pressEnterToContinue(void) {
    printf("\n  Press ENTER to continue...");
    getchar();
    getchar();
}

void printSeparator(char c, int len) {
    for (int i = 0; i < len; i++) putchar(c);
    putchar('\n');
}

void printHeader(const char *title) {
    clearScreen();
    printSeparator('=', 56);
    printf("  EduFund | %s\n", title);
    printSeparator('=', 56);
}

void getCurrentDate(char *buffer) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buffer, 50, "%Y-%m-%d", tm_info);
}

int getNextID(void) {
    int maxID = 0;
    for (int i = 0; i < transactionCount; i++)
        if (transactions[i].transactionID > maxID)
            maxID = transactions[i].transactionID;
    return maxID + 1;
}

/* Validate category string */
int isValidCategory(const char *cat) {
    return (strcmp(cat, CAT_ACADEMIC)  == 0 ||
            strcmp(cat, CAT_FOOD)      == 0 ||
            strcmp(cat, CAT_TRANSPORT) == 0 ||
            strcmp(cat, CAT_LEISURE)   == 0 ||
            strcmp(cat, CAT_OTHER)     == 0);
}

/* ─────────────────────────────────────────
   FILE I/O
   ───────────────────────────────────────── */
void loadTransactions(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    if (!fp) return;

    transactionCount = 0;
    while (transactionCount < MAX_TRANSACTIONS &&
           fscanf(fp, "%d|%49[^|]|%49[^|]|%19[^|]|%f|%d\n",
                  &transactions[transactionCount].transactionID,
                  transactions[transactionCount].date,
                  transactions[transactionCount].description,
                  transactions[transactionCount].category,
                  &transactions[transactionCount].amount,
                  &transactions[transactionCount].type) == 6) {
        transactionCount++;
    }
    fclose(fp);
}

void saveTransactions(void) {
    FILE *fp = fopen(FILE_NAME, "w");
    if (!fp) {
        printf("  [ERROR] Could not save to file.\n");
        return;
    }
    for (int i = 0; i < transactionCount; i++) {
        fprintf(fp, "%d|%s|%s|%s|%.2f|%d\n",
                transactions[i].transactionID,
                transactions[i].date,
                transactions[i].description,
                transactions[i].category,
                transactions[i].amount,
                transactions[i].type);
    }
    fclose(fp);
    printf("  [OK] Data saved to %s\n", FILE_NAME);
}

void loadLimits(void) {
    FILE *fp = fopen(LIMITS_FILE, "r");
    if (!fp) return;
    fscanf(fp, "%f|%f|%f|%f|%f",
           &spendingLimits.academic,
           &spendingLimits.food,
           &spendingLimits.transport,
           &spendingLimits.leisure,
           &spendingLimits.other);
    fclose(fp);
}

void saveLimits(void) {
    FILE *fp = fopen(LIMITS_FILE, "w");
    if (!fp) return;
    fprintf(fp, "%.2f|%.2f|%.2f|%.2f|%.2f",
            spendingLimits.academic,
            spendingLimits.food,
            spendingLimits.transport,
            spendingLimits.leisure,
            spendingLimits.other);
    fclose(fp);
}

/* ─────────────────────────────────────────
   BALANCE & SUMMARY HELPERS
   ───────────────────────────────────────── */
float getTotalIncome(void) {
    float total = 0;
    for (int i = 0; i < transactionCount; i++)
        if (transactions[i].type == TYPE_INCOME)
            total += transactions[i].amount;
    return total;
}

float getTotalExpenses(void) {
    float total = 0;
    for (int i = 0; i < transactionCount; i++)
        if (transactions[i].type == TYPE_EXPENSE)
            total += transactions[i].amount;
    return total;
}

float getBalance(void) {
    return getTotalIncome() - getTotalExpenses();
}

float getCategoryTotal(const char *category) {
    float total = 0;
    for (int i = 0; i < transactionCount; i++)
        if (transactions[i].type == TYPE_EXPENSE &&
            strcmp(transactions[i].category, category) == 0)
            total += transactions[i].amount;
    return total;
}

float getLimitForCategory(const char *cat) {
    if (strcmp(cat, CAT_ACADEMIC)  == 0) return spendingLimits.academic;
    if (strcmp(cat, CAT_FOOD)      == 0) return spendingLimits.food;
    if (strcmp(cat, CAT_TRANSPORT) == 0) return spendingLimits.transport;
    if (strcmp(cat, CAT_LEISURE)   == 0) return spendingLimits.leisure;
    if (strcmp(cat, CAT_OTHER)     == 0) return spendingLimits.other;
    return 0;
}

void checkLimitWarning(const char *category, float addedAmount) {
    float limit = getLimitForCategory(category);
    if (limit <= 0) return;
    float total = getCategoryTotal(category);
    if (total > limit) {
        printf("\n  [!] WARNING: %s spending (PHP %.2f) has EXCEEDED your\n"
               "      limit of PHP %.2f by PHP %.2f!\n",
               category, total, limit, total - limit);
    } else if (total >= limit * 0.8f) {
        printf("\n  [!] ALERT: %s spending is at %.0f%% of your limit (PHP %.2f / PHP %.2f).\n",
               category, (total / limit) * 100, total, limit);
    }
    (void)addedAmount;
}

/* ─────────────────────────────────────────
   FEATURE 1 — ADD ALLOWANCE
   ───────────────────────────────────────── */
void addAllowance(void) {
    printHeader("Add Allowance");

    if (transactionCount >= MAX_TRANSACTIONS) {
        printf("  [ERROR] Transaction limit reached.\n");
        pressEnterToContinue();
        return;
    }

    struct Transaction t;
    t.transactionID = getNextID();
    t.type = TYPE_INCOME;
    strcpy(t.category, CAT_ALLOWANCE);

    printf("  Date (YYYY-MM-DD) [leave blank for today]: ");
    fgets(t.date, sizeof(t.date), stdin);
    t.date[strcspn(t.date, "\n")] = '\0';
    if (strlen(t.date) == 0) getCurrentDate(t.date);

    printf("  Description (e.g., Weekly allowance from Mom): ");
    fgets(t.description, sizeof(t.description), stdin);
    t.description[strcspn(t.description, "\n")] = '\0';
    if (strlen(t.description) == 0) strcpy(t.description, "Allowance");

    printf("  Amount (PHP): ");
    scanf("%f", &t.amount);

    if (t.amount <= 0) {
        printf("  [ERROR] Amount must be positive.\n");
        pressEnterToContinue();
        return;
    }

    transactions[transactionCount++] = t;
    printf("\n  [OK] Allowance of PHP %.2f added. New balance: PHP %.2f\n",
           t.amount, getBalance());
    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   FEATURE 2 — ADD EXPENSE
   ───────────────────────────────────────── */
void addExpense(void) {
    printHeader("Add New Expense");

    if (transactionCount >= MAX_TRANSACTIONS) {
        printf("  [ERROR] Transaction limit reached.\n");
        pressEnterToContinue();
        return;
    }

    struct Transaction t;
    t.transactionID = getNextID();
    t.type = TYPE_EXPENSE;

    printf("  Date (YYYY-MM-DD) [leave blank for today]: ");
    fgets(t.date, sizeof(t.date), stdin);
    t.date[strcspn(t.date, "\n")] = '\0';
    if (strlen(t.date) == 0) getCurrentDate(t.date);

    printf("  Description: ");
    fgets(t.description, sizeof(t.description), stdin);
    t.description[strcspn(t.description, "\n")] = '\0';
    if (strlen(t.description) == 0) strcpy(t.description, "Expense");

    printf("\n  Categories:\n");
    printf("    1. Academic   (printing, materials)\n");
    printf("    2. Food       (meals, snacks)\n");
    printf("    3. Transport  (fare, gas)\n");
    printf("    4. Leisure    (entertainment, hobbies)\n");
    printf("    5. Other\n");
    printf("  Choice: ");

    int catChoice;
    scanf("%d", &catChoice);

    switch (catChoice) {
        case 1: strcpy(t.category, CAT_ACADEMIC);  break;
        case 2: strcpy(t.category, CAT_FOOD);      break;
        case 3: strcpy(t.category, CAT_TRANSPORT); break;
        case 4: strcpy(t.category, CAT_LEISURE);   break;
        case 5: strcpy(t.category, CAT_OTHER);     break;
        default:
            printf("  [ERROR] Invalid category.\n");
            pressEnterToContinue();
            return;
    }

    printf("  Amount (PHP): ");
    scanf("%f", &t.amount);

    if (t.amount <= 0) {
        printf("  [ERROR] Amount must be positive.\n");
        pressEnterToContinue();
        return;
    }

    float balance = getBalance();
    if (t.amount > balance) {
        printf("\n  [!] WARNING: This expense (PHP %.2f) exceeds your\n"
               "      current balance of PHP %.2f!\n", t.amount, balance);
        printf("  Continue anyway? (y/n): ");
        char confirm;
        scanf(" %c", &confirm);
        if (confirm != 'y' && confirm != 'Y') {
            printf("  Cancelled.\n");
            pressEnterToContinue();
            return;
        }
    }

    transactions[transactionCount++] = t;
    checkLimitWarning(t.category, t.amount);
    printf("\n  [OK] Expense of PHP %.2f (%-10s) logged. Remaining balance: PHP %.2f\n",
           t.amount, t.category, getBalance());
    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   FEATURE 3 — VIEW ALL TRANSACTIONS
   ───────────────────────────────────────── */
void printTransactionRow(struct Transaction *t) {
    const char *typeStr = (t->type == TYPE_INCOME) ? "IN " : "OUT";
    printf("  %-4d | %-10s | %-3s | %-12s | %-25s | PHP %8.2f\n",
           t->transactionID, t->date, typeStr,
           t->category, t->description, t->amount);
}

/* Sort options: 0=by date, 1=by amount desc */
void sortTransactions(struct Transaction *arr, int n, int mode) {
    /* Bubble sort (small dataset, acceptable) */
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            int swap = 0;
            if (mode == 0) swap = (strcmp(arr[j].date, arr[j+1].date) > 0);
            else           swap = (arr[j].amount < arr[j+1].amount);
            if (swap) {
                struct Transaction tmp = arr[j];
                arr[j] = arr[j+1];
                arr[j+1] = tmp;
            }
        }
    }
}

void viewAllTransactions(void) {
    printHeader("All Transactions");

    if (transactionCount == 0) {
        printf("  No transactions recorded yet.\n");
        pressEnterToContinue();
        return;
    }

    printf("  Sort by: 1. Date   2. Highest Amount   Choice: ");
    int sortChoice;
    scanf("%d", &sortChoice);

    /* Work on a copy so we don't disturb original order */
    struct Transaction copy[MAX_TRANSACTIONS];
    memcpy(copy, transactions, transactionCount * sizeof(struct Transaction));
    sortTransactions(copy, transactionCount, (sortChoice == 2) ? 1 : 0);

    printSeparator('-', 80);
    printf("  %-4s | %-10s | %-3s | %-12s | %-25s | %s\n",
           "ID", "Date", "I/O", "Category", "Description", "Amount");
    printSeparator('-', 80);
    for (int i = 0; i < transactionCount; i++)
        printTransactionRow(&copy[i]);
    printSeparator('-', 80);
    printf("  Total IN: PHP %.2f   |   Total OUT: PHP %.2f   |   Balance: PHP %.2f\n",
           getTotalIncome(), getTotalExpenses(), getBalance());
    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   FEATURE 4 — SEARCH / FILTER BY CATEGORY
   ───────────────────────────────────────── */
void searchByCategory(void) {
    printHeader("Search / Filter by Category");

    printf("  Categories:\n");
    printf("    1. Allowance\n    2. Academic\n    3. Food\n");
    printf("    4. Transport\n    5. Leisure\n    6. Other\n");
    printf("  Choice: ");

    int choice;
    scanf("%d", &choice);

    char target[20];
    switch (choice) {
        case 1: strcpy(target, CAT_ALLOWANCE);  break;
        case 2: strcpy(target, CAT_ACADEMIC);   break;
        case 3: strcpy(target, CAT_FOOD);       break;
        case 4: strcpy(target, CAT_TRANSPORT);  break;
        case 5: strcpy(target, CAT_LEISURE);    break;
        case 6: strcpy(target, CAT_OTHER);      break;
        default:
            printf("  [ERROR] Invalid choice.\n");
            pressEnterToContinue();
            return;
    }

    printSeparator('-', 80);
    printf("  %-4s | %-10s | %-3s | %-12s | %-25s | %s\n",
           "ID", "Date", "I/O", "Category", "Description", "Amount");
    printSeparator('-', 80);

    float total = 0;
    int found = 0;
    for (int i = 0; i < transactionCount; i++) {
        if (strcmp(transactions[i].category, target) == 0) {
            printTransactionRow(&transactions[i]);
            total += transactions[i].amount;
            found++;
        }
    }

    if (found == 0) {
        printf("  No records found for category: %s\n", target);
    } else {
        printSeparator('-', 80);
        printf("  %d record(s) found.  Total: PHP %.2f\n", found, total);
    }
    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   FEATURE 5 — DELETE A RECORD
   ───────────────────────────────────────── */
void deleteRecord(void) {
    printHeader("Delete a Record");

    if (transactionCount == 0) {
        printf("  No transactions to delete.\n");
        pressEnterToContinue();
        return;
    }

    printf("  Enter Transaction ID to delete: ");
    int id;
    scanf("%d", &id);

    int idx = -1;
    for (int i = 0; i < transactionCount; i++)
        if (transactions[i].transactionID == id) { idx = i; break; }

    if (idx == -1) {
        printf("  [ERROR] Transaction ID %d not found.\n", id);
        pressEnterToContinue();
        return;
    }

    printf("\n  Record to delete:\n  ");
    printTransactionRow(&transactions[idx]);
    printf("\n  Are you sure? (y/n): ");
    char confirm;
    scanf(" %c", &confirm);

    if (confirm == 'y' || confirm == 'Y') {
        for (int i = idx; i < transactionCount - 1; i++)
            transactions[i] = transactions[i + 1];
        transactionCount--;
        printf("  [OK] Record deleted.\n");
    } else {
        printf("  Cancelled.\n");
    }
    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   FEATURE 6 — WEEKLY SUMMARY & BALANCE
   ───────────────────────────────────────── */
void printCategoryBar(const char *cat, float spent, float limit, int barWidth) {
    float pct = (limit > 0) ? (spent / limit) : 0;
    int filled = (int)(pct * barWidth);
    if (filled > barWidth) filled = barWidth;

    printf("  %-10s PHP %8.2f", cat, spent);
    if (limit > 0) {
        printf(" / PHP %8.2f  [", limit);
        for (int i = 0; i < barWidth; i++)
            putchar(i < filled ? '#' : '-');
        printf("] %.0f%%", pct * 100);
        if (spent > limit) printf("  << OVER LIMIT!");
    } else {
        printf("  (no limit set)");
    }
    putchar('\n');
}

void viewWeeklySummary(void) {
    printHeader("Weekly Summary & Balance");

    float income   = getTotalIncome();
    float expenses = getTotalExpenses();
    float balance  = income - expenses;

    printf("\n  TOTAL ALLOWANCE RECEIVED : PHP %.2f\n", income);
    printf("  TOTAL EXPENSES           : PHP %.2f\n", expenses);
    printSeparator('-', 56);

    if (balance < 0)
        printf("  REMAINING BALANCE        : PHP %.2f  [!] DEFICIT\n", balance);
    else if (balance < income * 0.1f)
        printf("  REMAINING BALANCE        : PHP %.2f  [!] LOW BALANCE\n", balance);
    else
        printf("  REMAINING BALANCE        : PHP %.2f\n", balance);

    printSeparator('=', 56);
    printf("  SPENDING BY CATEGORY\n");
    printSeparator('-', 56);
    printCategoryBar(CAT_ACADEMIC,  getCategoryTotal(CAT_ACADEMIC),  spendingLimits.academic,  20);
    printCategoryBar(CAT_FOOD,      getCategoryTotal(CAT_FOOD),      spendingLimits.food,      20);
    printCategoryBar(CAT_TRANSPORT, getCategoryTotal(CAT_TRANSPORT), spendingLimits.transport, 20);
    printCategoryBar(CAT_LEISURE,   getCategoryTotal(CAT_LEISURE),   spendingLimits.leisure,   20);
    printCategoryBar(CAT_OTHER,     getCategoryTotal(CAT_OTHER),     spendingLimits.other,     20);
    printSeparator('=', 56);

    /* Spending tip */
    printf("\n  TIP: ");
    float leisurePct = (expenses > 0) ? (getCategoryTotal(CAT_LEISURE) / expenses * 100) : 0;
    if (leisurePct > 30)
        printf("Leisure spending is %.0f%% of total expenses. Consider cutting back!\n", leisurePct);
    else if (getCategoryTotal(CAT_ACADEMIC) == 0)
        printf("No academic expenses logged. Don't forget printing and project costs!\n");
    else
        printf("Great job tracking your spending!\n");

    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   BONUS — SET SPENDING LIMITS
   ───────────────────────────────────────── */
void setSpendingLimits(void) {
    printHeader("Set Category Spending Limits");
    printf("  Enter 0 to remove a limit.\n\n");

    printf("  Academic  limit (current: PHP %.2f): PHP ", spendingLimits.academic);
    scanf("%f", &spendingLimits.academic);

    printf("  Food      limit (current: PHP %.2f): PHP ", spendingLimits.food);
    scanf("%f", &spendingLimits.food);

    printf("  Transport limit (current: PHP %.2f): PHP ", spendingLimits.transport);
    scanf("%f", &spendingLimits.transport);

    printf("  Leisure   limit (current: PHP %.2f): PHP ", spendingLimits.leisure);
    scanf("%f", &spendingLimits.leisure);

    printf("  Other     limit (current: PHP %.2f): PHP ", spendingLimits.other);
    scanf("%f", &spendingLimits.other);

    saveLimits();
    printf("\n  [OK] Limits saved.\n");
    pressEnterToContinue();
}

/* ─────────────────────────────────────────
   MAIN MENU
   ───────────────────────────────────────── */
void displayMenu(void) {
    clearScreen();
    printSeparator('=', 56);
    printf("       EduFund — Student Allowance Tracker\n");
    printSeparator('=', 56);
    printf("  Balance: PHP %-10.2f  |  Records: %d\n",
           getBalance(), transactionCount);
    printSeparator('-', 56);
    printf("   1. Add Allowance\n");
    printf("   2. Add New Expense\n");
    printf("   3. View All Transactions\n");
    printf("   4. Search / Filter by Category\n");
    printf("   5. Delete a Record\n");
    printf("   6. View Weekly Summary & Balance\n");
    printf("   7. Set Spending Limits\n");
    printf("   8. Save and Exit\n");
    printSeparator('=', 56);
    printf("  Choice: ");
}

int main(void) {
    loadTransactions();
    loadLimits();

    int choice;
    do {
        displayMenu();
        scanf("%d", &choice);

        switch (choice) {
            case 1: addAllowance();      break;
            case 2: addExpense();        break;
            case 3: viewAllTransactions(); break;
            case 4: searchByCategory();  break;
            case 5: deleteRecord();      break;
            case 6: viewWeeklySummary(); break;
            case 7: setSpendingLimits(); break;
            case 8:
                saveTransactions();
                clearScreen();
                printSeparator('=', 56);
                printf("  Data saved. Goodbye, and spend wisely!\n");
                printSeparator('=', 56);
                break;
            default:
                printf("  [ERROR] Invalid option. Try again.\n");
                pressEnterToContinue();
        }
    } while (choice != 8);

    return 0;
}
