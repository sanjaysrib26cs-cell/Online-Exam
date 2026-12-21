#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define QFILE "questions.dat"
#define RFILE "results.dat"
#define TEMP  "temp.dat"
#define PASSWORD "admin123"
#define MAX_Q 100
#define MAX_R 500
#define NEGATIVE 0.25f
#define PASS_PERCENT 50.0f

struct Question {
    char text[200];
    char options[4][50];
    char answer;              /* 'A' to 'D' */
};

struct Result {
    int regNo;
    char name[50];
    float score;
    int total;
};

/* ---------- input ---------- */

void readLine(const char *prompt, char *buf, int size)
{
    int c;
    do {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buf, size, stdin) == NULL) {
            printf("\nInput closed. Exiting.\n");
            exit(0);
        }
        if (strchr(buf, '\n') == NULL)      /* discard extra characters */
            while ((c = getchar()) != '\n' && c != EOF)
                ;
        buf[strcspn(buf, "\n")] = '\0';
    } while (buf[0] == '\0');
}

int readInt(const char *prompt, int min, int max)
{
    char buf[32], extra;
    int n;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        if (sscanf(buf, "%d %c", &n, &extra) == 1 && n >= min && n <= max)
            return n;
        printf("Invalid input. Enter %d to %d.\n", min, max);
    }
}

char readOption(const char *prompt)
{
    char buf[8], c;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        c = (char)toupper((unsigned char)buf[0]);
        if (buf[1] == '\0' && c >= 'A' && c <= 'D')
            return c;
        printf("Enter A, B, C or D.\n");
    }
}

/* ---------- files ---------- */

int loadRecords(const char *file, void *arr, size_t size, int max)
{
    FILE *fp = fopen(file, "rb");
    int n;
    if (fp == NULL)
        return 0;
    n = (int)fread(arr, size, (size_t)max, fp);
    fclose(fp);
    return n;
}

int saveQuestions(const struct Question q[], int n)
{
    FILE *fp = fopen(TEMP, "wb");
    int ok;
    if (fp == NULL)
        return 0;
    ok = fwrite(q, sizeof q[0], (size_t)n, fp) == (size_t)n;
    if (fclose(fp) != 0)
        ok = 0;
    if (!ok)
        return 0;
    remove(QFILE);
    return rename(TEMP, QFILE) == 0;
}

int saveResult(const struct Result *r)
{
    FILE *fp = fopen(RFILE, "ab");
    int ok;
    if (fp == NULL)
        return 0;
    ok = fwrite(r, sizeof *r, 1, fp) == 1;
    if (fclose(fp) != 0)
        ok = 0;
    return ok;
}

int findResult(const struct Result r[], int n, int regNo)
{
    int i;
    for (i = 0; i < n; i++)
        if (r[i].regNo == regNo)
            return i;
    return -1;
}

/* ---------- admin ---------- */

void inputQuestion(struct Question *q)
{
    int i;
    char prompt[16];
    memset(q, 0, sizeof *q);
    readLine("Question: ", q->text, sizeof q->text);
    for (i = 0; i < 4; i++) {
        sprintf(prompt, "Option %c: ", 'A' + i);
        readLine(prompt, q->options[i], sizeof q->options[i]);
    }
    q->answer = readOption("Correct option: ");
}

void listQuestions(const struct Question q[], int n)
{
    int i;
    for (i = 0; i < n; i++)
        printf("%d. %s [%c]\n", i + 1, q[i].text, q[i].answer);
}

void adminMenu(void)
{
    static struct Question q[MAX_Q];
    static struct Result r[MAX_R];
    char pass[32];
    int ch, n, i, k;

    readLine("Enter password: ", pass, sizeof pass);
    if (strcmp(pass, PASSWORD) != 0) {
        printf("Wrong password!\n");
        return;
    }
    for (;;) {
        printf("\n1. Add Question\n2. Edit Question\n3. Delete Question\n"
               "4. View All Results\n5. Back\n");
        ch = readInt("Enter choice: ", 1, 5);
        if (ch == 5)
            return;
        if (ch == 4) {
            n = loadRecords(RFILE, r, sizeof r[0], MAX_R);
            if (n == 0)
                printf("No results yet.\n");
            for (i = 0; i < n; i++)
                printf("%d  %s  %.2f / %d\n",
                       r[i].regNo, r[i].name, r[i].score, r[i].total);
            continue;
        }
        n = loadRecords(QFILE, q, sizeof q[0], MAX_Q);
        if (ch == 1) {
            if (n == MAX_Q) {
                printf("Question bank is full.\n");
                continue;
            }
            inputQuestion(&q[n]);
            n++;
        } else {
            if (n == 0) {
                printf("No questions found.\n");
                continue;
            }
            listQuestions(q, n);
            k = readInt("Question number (0 to cancel): ", 0, n);
            if (k == 0)
                continue;
            if (ch == 2) {
                inputQuestion(&q[k - 1]);
            } else {
                for (i = k - 1; i < n - 1; i++)
                    q[i] = q[i + 1];
                n--;
            }
        }
        printf(saveQuestions(q, n) ? "Saved.\n" : "File error!\n");
    }
}

/* ---------- student ---------- */

void takeExam(void)
{
    static struct Question q[MAX_Q];
    static struct Result old[MAX_R];
    struct Question t;
    struct Result res;
    int n, count, i, j;
    char ans;
    float percent;

    n = loadRecords(QFILE, q, sizeof q[0], MAX_Q);
    if (n == 0) {
        printf("No questions. Ask the admin to add some.\n");
        return;
    }
    count = loadRecords(RFILE, old, sizeof old[0], MAX_R);
    if (count == MAX_R) {
        printf("Result file is full.\n");
        return;
    }

    memset(&res, 0, sizeof res);
    res.regNo = readInt("Register No: ", 1, 999999999);
    if (findResult(old, count, res.regNo) >= 0) {
        printf("This register number has already taken the exam.\n");
        return;
    }
    readLine("Name: ", res.name, sizeof res.name);

    for (i = n - 1; i > 0; i--) {           /* shuffle */
        j = rand() % (i + 1);
        t = q[i];
        q[i] = q[j];
        q[j] = t;
    }

    for (i = 0; i < n; i++) {
        printf("\nQ%d. %s\n", i + 1, q[i].text);
        for (j = 0; j < 4; j++)
            printf("%c) %s   ", 'A' + j, q[i].options[j]);
        printf("\n");
        ans = readOption("Your answer: ");
        if (ans == q[i].answer) {
            res.score += 1.0f;
            printf("Correct! (+1)\n");
        } else {
            res.score -= NEGATIVE;
            printf("Wrong! Answer: %c (-%.2f)\n", q[i].answer, NEGATIVE);
        }
    }
    res.total = n;
    percent = res.score * 100.0f / n;
    if (percent < 0)
        percent = 0;

    printf("\n------ RESULT ------\n");
    printf("Name    : %s\n", res.name);
    printf("Score   : %.2f / %d\n", res.score, n);
    printf("Percent : %.2f%%\n", percent);
    printf("Status  : %s\n", percent >= PASS_PERCENT ? "PASS" : "FAIL");

    if (!saveResult(&res))
        printf("Could not save the result!\n");
}

void searchResult(void)
{
    static struct Result r[MAX_R];
    int n = loadRecords(RFILE, r, sizeof r[0], MAX_R);
    int i = findResult(r, n, readInt("Register No: ", 1, 999999999));

    if (i < 0)
        printf("Result not found.\n");
    else
        printf("%s  %.2f / %d\n", r[i].name, r[i].score, r[i].total);
}

int compareResults(const void *a, const void *b)
{
    const struct Result *x = a, *y = b;
    float p = x->score / x->total, q = y->score / y->total;
    return (p < q) - (p > q);               /* highest first */
}

void showLeaderboard(void)
{
    static struct Result r[MAX_R];
    int i, n = loadRecords(RFILE, r, sizeof r[0], MAX_R);

    if (n == 0) {
        printf("No results yet.\n");
        return;
    }
    qsort(r, (size_t)n, sizeof r[0], compareResults);
    printf("\n%-6s%-11s%-20s%s\n", "Rank", "RegNo", "Name", "Score");
    for (i = 0; i < n; i++)
        printf("%-6d%-11d%-20.19s%.2f / %d\n",
               i + 1, r[i].regNo, r[i].name, r[i].score, r[i].total);
}

int main(void)
{
    srand((unsigned)time(NULL));
    for (;;) {
        printf("\n===== ONLINE EXAM SYSTEM =====\n"
               "1. Admin Login\n2. Take Exam\n3. Search Result\n"
               "4. Leaderboard\n5. Exit\n");
        switch (readInt("Enter choice: ", 1, 5)) {
        case 1: adminMenu();       break;
        case 2: takeExam();        break;
        case 3: searchResult();    break;
        case 4: showLeaderboard(); break;
        default: return 0;
        }
    }
}
