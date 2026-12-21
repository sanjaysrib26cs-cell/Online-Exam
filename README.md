# Online Exam System

A console-based multiple-choice exam system written in C.

## Features

**Admin**
- Password login
- Add, edit and delete questions
- View all results

**Student**
- Multiple-choice test in random question order
- Negative marking (+1 correct, -0.25 wrong)
- Score, percentage and pass/fail (pass mark: 50%)
- Search result by register number
- Leaderboard

## Requirements

A C compiler such as GCC (C99 or later).

## Build and run

```bash
gcc -std=c99 online_exam.c -o exam
./exam        # Windows: exam.exe
```

## Getting started

1. Choose **Admin Login** and enter `admin123`.
2. Add at least one question.
3. Go back and choose **Take Exam**.

## Data files

Created in the folder you run the program from.

| File | Contents |
|---|---|
| `questions.dat` | Question bank |
| `results.dat` | Student results |

`temp.dat` is used briefly while saving questions.

## Concepts used

Structures, arrays, strings, pointers, functions, file handling, `switch`, loops and sorting with `qsort`.

## Limitations

- The password is stored in the source code and is visible while typing.
- Data files are not encrypted.
- Maximum of 100 questions and 500 results.
- One attempt per register number.
- Data files may not work across different systems or compilers.
-
