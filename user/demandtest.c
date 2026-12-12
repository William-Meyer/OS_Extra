// demandtest: how much of a program does exec() really read from disk?
//
//   make clean; make qemu             (original: exec loads everything)
//   make clean; make qemu DEMAND=1    (demand paging)
//   $ demandtest
//
// It runs "lazyprog N" (a program with a 30-page read-only table) and,
// using the kernel's counters, reports how many pages were read at
// exec() time and how many were read later by page faults.
#include "kernel/types.h"
#include "kernel/kstat.h"
#include "user/user.h"

static void
run(char *n, char *quiet)
{
  char *argv[] = {"lazyprog", n, quiet, 0};
  int pid = fork();
  if (pid == 0) {
    exec("lazyprog", argv);
    printf("exec lazyprog failed\n");
    exit(1);
  }
  wait(0);
}

int
main(void)
{
  struct kstat a, b;
  kstat(&a);
  printf("demandtest: demand paging is %s\n", a.demand_enabled ? "ON" : "OFF");
  printf("free pages before: %ld\n\n", a.freepages);

  char *ns[] = {"0", "5", "30"};
  for (int i = 0; i < 3; i++) {
    kstat(&a);
    run(ns[i], 0);
    kstat(&b);
    printf("  -> pages read at exec: %ld, pages read by page faults: %ld, "
           "total read from disk: %ld\n\n",
           b.exec_pages_loaded - a.exec_pages_loaded,
           b.demand_faults - a.demand_faults,
           b.exec_pages_loaded - a.exec_pages_loaded + b.demand_faults -
             a.demand_faults);
  }

  // time 20 fork+exec of a program that touches none of its table
  int t0 = uptime();
  for (int i = 0; i < 20; i++)
    run("0", "q");
  int t1 = uptime();
  printf("20 x fork+exec(\"lazyprog 0\"): %d ticks\n", t1 - t0);
  t0 = uptime();
  for (int i = 0; i < 20; i++)
    run("30", "q");
  t1 = uptime();
  printf("20 x fork+exec(\"lazyprog 30\"): %d ticks\n", t1 - t0);
  exit(0);
}
