# HANDOFF: mymon (rebuilding xmon from scratch), resume at Stage 2d (counting threads)

Exported 2026-12-20, updated 2026-12-21 (moving to a different machine). Give this file to a new Claude session and say: "Read HANDOFF.md, then continue."

## 0. First actions for the new session
1. Read `~/mymon/PLAN.md` in full. It is the source of truth: teaching contract, project design (system + per-process modes), stage table, bugs found, deferred items, and the **Stage 2 brief** (line ~120).
2. Read `~/mymon/NOTES.md` (the user's own written understanding) and `~/mymon/CPUmonitor/cpustat.c` + `Makefile` (finished Stage 1 code).
3. Reference project (read-only, only after the user has tried): `~/xmon` (C, 5300 lines; Linux code in `src/linux/`, X11 in `src/x11/disp.c`). Do not modify it. Its git status shows unrelated uncommitted edits in `src/linux/bat.c` and `src/options.c`; leave them alone.
4. Follow the **teaching contract** in PLAN.md. Summary: the user is a C beginner who wants to write every line themselves. **Never paste solutions.** Give hints in increasing size, review with questions not fixes, prefer runnable experiments, check their arithmetic (bytes vs characters, elements vs bytes), end each stage with a short quiz. Give an answer only if they explicitly ask ("give me the answer"). Keep it fun, one visible goal per session.

## 1. Goal
A graphical system monitor like xmon (Linux + X11 only), written by the user, with an extra mode: `./mymon` shows a per-core CPU waterfall; `./mymon <pid>` shows one process's CPU with one column per thread. Both share window/plot/event loop; only the data source differs (hence the Stage 3 `init/update/get` interface).

## 2. Where we are
- Stage 0 (toolchain/Makefile): done.
- Stage 1 (read `/proc/stat`, per-core CPU %): done and signed off 2026-12-20. Code in `~/mymon/CPUmonitor/cpustat.c` (own git repo; commit `e9b5218`).
- **Stage 2 (other sources), programs live in `~/mymon/CPUmonitor/sources/`** (`memstat.c`, `loadstat.c`, `pidstat.c`; binaries are built into `CPUmonitor/`):
  - 2a mem: DONE. 2b load: DONE.
  - 2c battery: **SKIPPED on purpose** (no battery on the user's first machine, can't be tested). Do not offer it again.
  - **2d pid: IN PROGRESS** (see section 3).

## 3. Exact state of 2d (`sources/pidstat.c`)
Done and understood:
- `checkPID(char*)` validates argv[1] with `strtol`: `errno` check right after the call, `endptr == pidc` (no digits), `*endptr != '\0'` (trailing junk), `<= 0`, `> INT_MAX`. Tested against a table (1234, 1234abc, abc, "", 0, -5, overflow values): all behave. Decisions: leading whitespace accepted on purpose (`" 42"` is 42); a leading `+` is accepted too and is noted as a Stage 9 polish item in PLAN.md "Deferred items". `INT_MAX` is a loose bound (Linux `pid_max` is at most 4194304); the user wrote down why.
- Concepts the user has now learned (in this stage): after a successful `strtol`, `endptr` is NOT NULL, it points at the first unconverted character (the man page's "not NULL" is about the argument you pass); `strcmp`-style returns 0 on equal; comparing a `char` with a string literal is wrong (use `'\0'`); return codes (`$?`, 0 = success) and `stderr` vs `stdout`; `c++` vs `++c` makes no difference as a statement.
- `main` builds the path `/proc/<pid>/task` with `malloc` + three `memcpy`s (size arithmetic was checked and is right), calls `opendir`, loops `readdir`, prints `count`, then `closedir` and `free`.

**Current bug (the user is working on it right now):** the program prints `count: 3` for a single-threaded process. The loop counts every entry, including `.` and `..`. The user was asked to skip them, either by name or by accepting only names that are numbers (they already own a function for that), to print `ent->d_name` to see the entries (needs the return value of `readdir`, `struct dirent`, `man 3 readdir`), and to say which approach is more robust and why. Then compare the count with `ps -eo nlwp,pid,comm --sort=-nlwp | head` for one single-threaded and one multi-threaded PID. (Most processes are single-threaded; the user found none with several threads when checking by hand, so they must use the `nlwp` listing to find one.) Do not hand over the fix; use the hint ladder.

Things seen in the code but not yet raised with the user (raise them by question, after the count works):
- `pidfail:` prints `strerror(errno)`, but for most failures (`abc`, `0`, `-5`, trailing junk) `errno` is 0, so the message reads "Success". Only the overflow case sets `errno`. Ask them what each failure case would print and what a better message would be.
- A declaration (`char *s = ...`) right after the `pidfail:` label is not allowed before C23 (a label must be followed by a statement); check whether the compiler warns and ask why.
- `main` no longer shows the `argc < 2` check in the excerpt reviewed (it was there earlier); verify it is still there.
- `readdir` returns `NULL` both at the end and on error; `errno` is the only way to tell. Low priority.

Next steps in 2d, in order (from the PLAN.md brief):
1. (current) correct thread count from `/proc/<pid>/task`.
2. Parse one `/proc/<pid>/task/<tid>/stat` file: fields `utime` and `stime`, parsing from the LAST `)` (the command name may contain spaces and `)`).
3. List all tids and keep a table of per-thread counters; delta pattern from Stage 1, with a variable thread count.
4. Process exits mid-run: `fopen` fails, so exit cleanly with a clear message.
5. Test target that the user must supply: a spinner program (2 s busy, 2 s sleep) and a 4-thread version, cross-checked with `top -H -p <pid>`. (The user does not want extra scratch programs; the spinner is the one planned exception from PLAN.md, because they need a known right answer. Ask before suggesting more.)
- After 2d: Stage 2 quiz (3-5 questions, to write when we get there), then Stage 3 (data layer).

## 4. Small leftovers from Stage 1 (status unknown, ask the user which are done)
- `NOTES.md` answers (c) and (d) are wrong or outdated. Correct versions: (c) an open file belongs to the process until it exits; forgetting `fclose` in a loop leaks a file descriptor per iteration until `fopen` fails with `EMFILE` at the `ulimit -n` limit (often 1024, about 17 minutes at 1 Hz). (d) `fgets` never overflows: it reads at most size-1 chars, always writes `'\0'`, leaves the rest of a long line in the stream; `sscanf` only reads the buffer. The user should re-word these in their own words, not copy.
- Write the one-sentence reason for the `iowait` choice (not counted as idle, "for now") in `NOTES.md` and as a comment in `cpuUsage`.
- Review questions raised on `cpustat.c`, not yet answered by the user: after `goto cleanup` on a failed parse, `getStats` returns the partial `sptr` (not NULL), so what does the caller get and what is `*c`? Line 87 `if (!sptr) return NULL; return sptr;` is redundant. Line 124 prints `i-1` as core label instead of using the stored `core` field. Optional cleanups are listed in PLAN.md.

## 5. Conventions and facts to keep consistent
- Build flags: `-Wall -Wextra -g -fsanitize=address`; Makefile with `.PHONY`, `CC`, `CFLAGS`. Note: make does not rebuild when only the Makefile changes.
- Each stage is a fork of the chat. Update PLAN.md (status line at the top, stage table checkboxes, "Status and decisions so far") as stages finish.
- Environment: Linux, bash, X11 dev packages needed from Stage 4 (`libx11-dev`).
- Stage 3 design target: `init`/`update`/`get` interface with variable column count (thread count changes at runtime in process mode).
- Deferred: signal handling (SIGINT/SIGTERM, `sigaction`, `volatile sig_atomic_t`) lands in Stage 9; until then leak checks use finite loops.

## 6. Style the user responds to
- **No scratch programs.** The user does not want to write throwaway test programs during this project (decided 2026-12-20, they take too much time). Do not suggest "write a small program that calls X and prints Y". Give hints in words instead, point at man pages (`man 3 scanf`), or use experiments on the real file already being written (printf in it, a shell one-liner, gdb on the real program).
Short, concrete, predictions before running, questions instead of fixes, a visible goal each session. They answer in short bullet points and sometimes say "not sure", which is fine: respond with a smaller hint, not the answer.
