#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define MAX_SESSIONS 50
#define SUBJECT_LEN  35
#define DATE_LEN     11  // "DD/MM/YYYY" + '\0'
#define LINE_BUF     256
#define FILENAME     "revision_sessions.csv"
#define USE_COLOR    1   // set 0 to disable terminal colors

/* Simple terminal color helpers */
#if USE_COLOR
  #define COL_RESET  "\x1b[0m"
  #define COL_TITLE  "\x1b[1;36m"
  #define COL_OK     "\x1b[1;32m"
  #define COL_WARN   "\x1b[1;33m"
  #define COL_ERR    "\x1b[1;31m"
  #define COL_PROMPT "\x1b[1;34m"
#else
  #define COL_RESET  ""
  #define COL_TITLE  ""
  #define COL_OK     ""
  #define COL_WARN   ""
  #define COL_ERR    ""
  #define COL_PROMPT ""
#endif

typedef struct session {
    char sub[SUBJECT_LEN];
    char date[DATE_LEN]; // "DD/MM/YYYY"
    int duration;       // minutes
    int priority;       // 0..10 (10 = least important in your original, but we treat 10 = urgent by prompt; we'll define 10 = most urgent)
} session;

session s[MAX_SESSIONS];
int count = 0;

/* ---------- Input helpers ---------- */

/* Read a line from stdin into buf (maxlen includes trailing null). Removes newline. */
void read_line(char *buf, int maxlen) {
    if (fgets(buf, maxlen, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t ln = strlen(buf);
    if (ln && buf[ln-1] == '\n') buf[ln-1] = '\0';
}

/* Read an integer within [minv, maxv] with prompt. Keeps asking until valid. */
int read_int_range(const char *prompt, int minv, int maxv) {
    char buf[LINE_BUF];
    int val;
    while (1) {
        printf("%s%s%s", COL_PROMPT, prompt, COL_RESET);
        read_line(buf, sizeof(buf));
        if (sscanf(buf, "%d", &val) == 1) {
            if (val >= minv && val <= maxv) return val;
            printf("%sPlease enter a number between %d and %d.%s\n", COL_WARN, minv, maxv, COL_RESET);
        } else {
            printf("%sInvalid input. Please enter a number.%s\n", COL_WARN, COL_RESET);
        }
    }
}

/* ---------- Date validation ---------- */

/* Check leap year */
bool is_leap(int y) {
    return (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}

/* Validate "DD/MM/YYYY" format and reasonable ranges */
bool validate_date(const char *date) {
    if (strlen(date) != 10) return false;
    if (!isdigit(date[0]) || !isdigit(date[1]) || date[2] != '/' ||
        !isdigit(date[3]) || !isdigit(date[4]) || date[5] != '/' ||
        !isdigit(date[6]) || !isdigit(date[7]) || !isdigit(date[8]) || !isdigit(date[9]))
        return false;

    int d = (date[0]-'0')*10 + (date[1]-'0');
    int m = (date[3]-'0')*10 + (date[4]-'0');
    int y = (date[6]-'0')*1000 + (date[7]-'0')*100 + (date[8]-'0')*10 + (date[9]-'0');

    if (y < 1900 || y > 2099) return false; // reasonable year range
    if (m < 1 || m > 12) return false;
    int mdays = 31;
    if (m == 2) mdays = is_leap(y) ? 29 : 28;
    else if (m==4 || m==6 || m==9 || m==11) mdays = 30;

    if (d < 1 || d > mdays) return false;
    return true;
}

/* ---------- Functionality ---------- */

void AddSession() {
    if (count >= MAX_SESSIONS) {
        printf("%sMaximum number of sessions reached.%s\n", COL_ERR, COL_RESET);
        return;
    }

    printf("%sEnter Subject:%s ", COL_PROMPT, COL_RESET);
    read_line(s[count].sub, SUBJECT_LEN);
    while (strlen(s[count].sub) == 0) {
        printf("%sSubject cannot be empty. Enter Subject:%s ", COL_WARN, COL_RESET);
        read_line(s[count].sub, SUBJECT_LEN);
    }

    /* Date with validation */
    char datebuf[DATE_LEN];
    while (1) {
        printf("%sEnter Date (DD/MM/YYYY):%s ", COL_PROMPT, COL_RESET);
        read_line(datebuf, DATE_LEN);
        if (validate_date(datebuf)) {
            strcpy(s[count].date, datebuf);
            break;
        } else {
            printf("%sInvalid date format or out-of-range. Example: 05/11/2025%s\n", COL_WARN, COL_RESET);
        }
    }

    s[count].duration = read_int_range("Enter duration (in minutes, 1-1440): ", 1, 1440);

    /* Priority: 0..10 (we treat 10 as most urgent to match sorting choice later) */
    s[count].priority = read_int_range("Enter priority (0 = least important, 10 = most urgent): ", 0, 10);

    count++;
    printf("%sSession has been added successfully.%s\n", COL_OK, COL_RESET);
}

/* Bubble sort by priority descending (higher priority first) */
void sortbyPriority() {
    if (count <= 1) return;
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (s[j].priority < s[j+1].priority) {
                session tmp = s[j];
                s[j] = s[j+1];
                s[j+1] = tmp;
            }
        }
    }
    printf("%sSessions sorted by priority (highest first).%s\n", COL_OK, COL_RESET);
}

void DisplaySessions() {
    if (count == 0) {
        printf("%sNo sessions to display.%s\n", COL_WARN, COL_RESET);
        return;
    }

    char choice[LINE_BUF];
    printf("%sSort by priority before displaying? (y/n):%s ", COL_PROMPT, COL_RESET);
    read_line(choice, sizeof(choice));
    if (choice[0] == 'y' || choice[0] == 'Y') sortbyPriority();

    printf("\n%s--- Revision Schedule --- %s\n", COL_TITLE, COL_RESET);
    double totalHours = 0.0;
    for (int i = 0; i < count; i++) {
        totalHours += s[i].duration / 60.0;
        printf("%sSession %d:%s\n", COL_PROMPT, i+1, COL_RESET);
        printf("  Subject : %s\n", s[i].sub);
        printf("  Date    : %s\n", s[i].date);
        printf("  Duration: %d minute(s)\n", s[i].duration);
        printf("  Priority: %d\n\n", s[i].priority);
    }
    printf("%sTotal planned sessions: %d%s\n", COL_TITLE, count, COL_RESET);
    printf("%sTotal study time: %.2f hour(s)%s\n", COL_TITLE, totalHours, COL_RESET);
}

void modifySession() {
    if (count == 0) {
        printf("%sNo sessions to modify.%s\n", COL_WARN, COL_RESET);
        return;
    }
    int idx = read_int_range("Enter the session number to modify: ", 1, count) - 1;

    printf("%sCurrent subject: %s%s\n", COL_PROMPT, s[idx].sub, COL_RESET);
    printf("%sEnter new Subject (leave empty to keep current):%s ", COL_PROMPT, COL_RESET);
    char temp[SUBJECT_LEN];
    read_line(temp, SUBJECT_LEN);
    if (strlen(temp) != 0) strncpy(s[idx].sub, temp, SUBJECT_LEN);

    printf("%sCurrent date: %s%s\n", COL_PROMPT, s[idx].date, COL_RESET);
    while (1) {
        printf("%sEnter new Date (DD/MM/YYYY) (leave empty to keep current):%s ", COL_PROMPT, COL_RESET);
        char buf[DATE_LEN];
        read_line(buf, DATE_LEN);
        if (strlen(buf) == 0) break;
        if (validate_date(buf)) { strcpy(s[idx].date, buf); break; }
        printf("%sInvalid date.%s\n", COL_WARN, COL_RESET);
    }

    printf("%sCurrent duration: %d minute(s)%s\n", COL_PROMPT, s[idx].duration, COL_RESET);
    printf("%sEnter new duration (1-1440) (leave empty to keep current):%s ", COL_PROMPT, COL_RESET);
    char dtmp[LINE_BUF];
    read_line(dtmp, sizeof(dtmp));
    if (strlen(dtmp) != 0) {
        int dv;
        if (sscanf(dtmp, "%d", &dv) == 1 && dv >= 1 && dv <= 1440) s[idx].duration = dv;
        else printf("%sInvalid duration — keeping old value.%s\n", COL_WARN, COL_RESET);
    }

    printf("%sCurrent priority: %d%s\n", COL_PROMPT, s[idx].priority, COL_RESET);
    printf("%sEnter new priority (0-10) (leave empty to keep current):%s ", COL_PROMPT, COL_RESET);
    char ptmp[LINE_BUF];
    read_line(ptmp, sizeof(ptmp));
    if (strlen(ptmp) != 0) {
        int pv;
        if (sscanf(ptmp, "%d", &pv) == 1 && pv >= 0 && pv <= 10) s[idx].priority = pv;
        else printf("%sInvalid priority — keeping old value.%s\n", COL_WARN, COL_RESET);
    }

    printf("%sSession modified successfully.%s\n", COL_OK, COL_RESET);
}

void deleteSession() {
    if (count == 0) {
        printf("%sNo sessions to delete.%s\n", COL_WARN, COL_RESET);
        return;
    }
    int idx = read_int_range("Enter the session number to delete: ", 1, count) - 1;

    printf("\n%sYou are about to delete:%s\n", COL_WARN, COL_RESET);
    printf("  Subject : %s\n", s[idx].sub);
    printf("  Date    : %s\n", s[idx].date);
    printf("  Duration: %d minute(s)\n", s[idx].duration);
    printf("  Priority: %d\n\n", s[idx].priority);

    char buf[LINE_BUF];
    printf("%sAre you sure? (y/n):%s ", COL_PROMPT, COL_RESET);
    read_line(buf, sizeof(buf));
    if (buf[0] == 'y' || buf[0] == 'Y') {
        for (int j = idx; j < count - 1; j++) s[j] = s[j+1];
        count--;
        printf("%sSession deleted.%s\n", COL_OK, COL_RESET);
    } else {
        printf("%sDeletion cancelled.%s\n", COL_WARN, COL_RESET);
    }
}

void searchSession() {
    if (count == 0) {
        printf("%sNo sessions to search.%s\n", COL_WARN, COL_RESET);
        return;
    }
    printf("%sSearch by:%s\n1. Subject\n2. Date\n", COL_PROMPT, COL_RESET);
    int choice = read_int_range("Enter choice (1-2): ", 1, 2);
    char keyword[LINE_BUF];
    bool found = false;

    if (choice == 1) {
        printf("%sEnter subject to search:%s ", COL_PROMPT, COL_RESET);
        read_line(keyword, sizeof(keyword));
        for (int i = 0; i < count; i++) {
            if (strcasecmp(s[i].sub, keyword) == 0) {
                printf("\n%sFound in session %d:%s\n", COL_OK, i+1, COL_RESET);
                printf("  Subject : %s\n  Date    : %s\n  Duration: %d\n  Priority: %d\n",
                       s[i].sub, s[i].date, s[i].duration, s[i].priority);
                found = true;
            }
        }
    } else {
        printf("%sEnter date to search (DD/MM/YYYY):%s ", COL_PROMPT, COL_RESET);
        read_line(keyword, sizeof(keyword));
        for (int i = 0; i < count; i++) {
            if (strcmp(s[i].date, keyword) == 0) {
                printf("\n%sFound in session %d:%s\n", COL_OK, i+1, COL_RESET);
                printf("  Subject : %s\n  Date    : %s\n  Duration: %d\n  Priority: %d\n",
                       s[i].sub, s[i].date, s[i].duration, s[i].priority);
                found = true;
            }
        }
    }
    if (!found) printf("%sNo matching sessions found.%s\n", COL_WARN, COL_RESET);
}

/* Save CSV: subject,date,duration,priority */
void savetoFile() {
    FILE *fp = fopen(FILENAME, "w");
    if (!fp) {
        printf("%sError opening file for writing.%s\n", COL_ERR, COL_RESET);
        return;
    }
    for (int i = 0; i < count; i++) {
        /* Escape commas in subject by replacing with ';' for simplicity */
        char safe_sub[SUBJECT_LEN];
        strncpy(safe_sub, s[i].sub, SUBJECT_LEN);
        for (int j = 0; safe_sub[j]; j++) if (safe_sub[j] == ',') safe_sub[j] = ';';
        fprintf(fp, "%s,%s,%d,%d\n", safe_sub, s[i].date, s[i].duration, s[i].priority);
    }
    fclose(fp);
    printf("%sSessions saved to %s%s\n", COL_OK, FILENAME, COL_RESET);
}

void LoadfromFile() {
    FILE *fp = fopen(FILENAME, "r");
    if (!fp) {
        printf("%sNo saved sessions file found (or cannot open %s).%s\n", COL_WARN, FILENAME, COL_RESET);
        return;
    }

    count = 0;
    char line[LINE_BUF];

    while (fgets(line, sizeof(line), fp) && count < MAX_SESSIONS) {
        line[strcspn(line, "\n")] = '\0';
        /* Expect: subject,date,duration,priority */
        char subj[SUBJECT_LEN];
        char date[DATE_LEN];
        int dur, pri;

        /* sscanf with scansets: subject up to comma, date up to comma */
        if (sscanf(line, "%34[^,],%10[^,],%d,%d", subj, date, &dur, &pri) == 4) {
            strncpy(s[count].sub, subj, SUBJECT_LEN);
            strncpy(s[count].date, date, DATE_LEN);
            s[count].duration = dur;
            s[count].priority = pri;
            count++;
        }
    }
    fclose(fp);
    if (count == 0) printf("%sFile opened, but no valid sessions found or file empty.%s\n", COL_WARN, COL_RESET);
    else printf("%s%d session(s) loaded from %s.%s\n", COL_OK, count, FILENAME, COL_RESET);
}

/* ---------- Main ---------- */

int main(void) {
    int option;

    printf("\n%s*************************************************%s\n", COL_TITLE, COL_RESET);
    printf("%s*  REVISION SCHEDULE MANAGER                    *%s\n", COL_TITLE, COL_RESET);
    printf("%s*  Your Study Planning Companion                *%s\n", COL_TITLE, COL_RESET);
    printf("%s*************************************************%s\n\n", COL_TITLE, COL_RESET);

    printf("%sLoading your sessions (if any)...%s\n", COL_PROMPT, COL_RESET);
    LoadfromFile();

    while (1) {
        printf("\n\n%s=== MAIN MENU ===%s\n", COL_TITLE, COL_RESET);
        printf("1. Add a session\n");
        printf("2. Display all sessions\n");
        printf("3. Modify a session\n");
        printf("4. Delete a session\n");
        printf("5. Search by Subject or Date\n");
        printf("6. Save sessions to file\n");
        printf("7. Load sessions from file\n");
        printf("8. Exit\n\n");

        option = read_int_range("Enter your option (1-8): ", 1, 8);

        switch (option) {
            case 1: AddSession(); break;
            case 2: DisplaySessions(); break;
            case 3: modifySession(); break;
            case 4: deleteSession(); break;
            case 5: searchSession(); break;
            case 6: savetoFile(); break;
            case 7: LoadfromFile(); break;
            case 8:
                printf("\n%s*  Thank you for using this planner!  *%s\n", COL_OK, COL_RESET);
                return 0;
            default:
                printf("%sInvalid choice.%s\n", COL_WARN, COL_RESET);
        }
    }

    return 0;
}
