// Shared between kernel and user programs (extra-credit project).

// Kernel-wide counters returned by the kstat() system call.
struct kstat {
  int sched_policy;     // 0 = round robin, 1 = FCFS, 2 = priority
  int cow_enabled;      // 1 if built with COW=1
  int demand_enabled;   // 1 if built with DEMAND=1
  int bigfile_enabled;  // 1 if built with BIGFILE=1
  uint64 freepages;     // physical pages currently on the free list
  uint64 maxfile;       // largest file in blocks (MAXFILE)
  uint64 fork_pages_copied;  // pages physically copied by fork()
  uint64 fork_pages_shared;  // pages shared copy-on-write by fork()
  uint64 cow_faults;    // store page faults on COW pages
  uint64 cow_copies;    // ... that had to copy the page (refcount > 1)
  uint64 exec_pages_loaded;  // pages read from the ELF file at exec time
  uint64 demand_faults; // pages read from the ELF file by a page fault
};

// Per-process timing returned by waitstat(); all times are in timer ticks.
struct pstat {
  int pid;
  int priority;
  uint ctime; // tick when the process was created (arrival)
  uint stime; // tick when it first got the CPU
  uint etime; // tick when it exited
  uint rtime; // ticks spent RUNNING
};
