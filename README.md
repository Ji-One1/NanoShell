# NanoShell (mysh)

NanoShell (`mysh`) is a small, educational UNIX-like shell written in C for an operating-systems course. It’s compact on purpose — meant to teach parsing, simple builtins, basic job control (PCBs), a ready-queue scheduler, and a tiny paged frame-store for loading script files.

If you want a quick mental model: the shell loads script files into a frame store (pages of 3 lines), creates PCBs for those scripts, and runs them with simple scheduling policies (FCFS, SJF, RR, RR30, AGING).

Quick facts
- Language: C (POSIX APIs)
- Location: `project/src/`
- Build: `make` (produces `mysh`)
- Macros: `framesize`, `varmemsize` (passed to `make`)

Build
1. cd into the source folder:
   ```
   cd project/src
   ```
2. Build:
   ```
   make
   ```
3. Optional: smaller memory for testing:
   ```
   make framesize=300 varmemsize=50
   ```

Run
- Interactive:
  ```
  ./mysh
  ```
  You’ll see: `Frame Store Size = <FRAMESIZE>; Variable Store Size = <VARMEMSIZE>` and a `$` prompt (only in a TTY).
- Batch:
  ```
  ./mysh < script.txt
  ```
  Use `source filename` inside the shell to enqueue a script as a job.

Key commands
- `help` — show builtins
- `quit` — exit
- `set VAR VALUE` / `print VAR` — simple shell variables
- `echo STR` or `echo $VAR`
- `my_ls`, `my_mkdir NAME`, `my_touch FILE`, `my_cd DIR`
- `run cmd [args...]` — fork + exec (parent waits)
- `exec prog1 prog2 ... POLICY [#]` — load scripts as PCBs and run under POLICY; append `#` for background mode

Scheduling & memory (short)
- Ready queue with `enqueue`/`dequeue` and SJF sorting.
- Policies: `FCFS`, `SJF`, `RR` (2 lines quantum), `RR30`, `AGING`.
- Frame store: `FRAMESIZE` lines, pages of 3 lines each. Pages load on demand; when full, an LRU-style victim is chosen and its contents are printed on eviction. Page faults print `Page fault!`.

Testing
- A minimal `test.sh` exists in `project/src/` — use it as a starting point.
- Run scripts with `source` or `exec` to exercise scheduling and paging.
