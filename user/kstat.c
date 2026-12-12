// kstat: print the kernel's extra-credit counters and build options.
#include "kernel/types.h"
#include "kernel/kstat.h"
#include "user/user.h"

static char *policy[] = {"round robin (default)", "FCFS", "priority"};

int
main(void)
{
  struct kstat st;
  if (kstat(&st) < 0) {
    printf("kstat failed\n");
    exit(1);
  }
  printf("scheduler          : %s\n", policy[st.sched_policy]);
  printf("copy-on-write fork : %s\n", st.cow_enabled ? "on" : "off");
  printf("demand paging      : %s\n", st.demand_enabled ? "on" : "off");
  printf("large files        : %s\n", st.bigfile_enabled ? "on" : "off");
  printf("free pages         : %ld (%ld KB)\n", st.freepages, st.freepages * 4);
  printf("max file size      : %ld blocks (%ld KB)\n", st.maxfile, st.maxfile);
  printf("fork pages copied  : %ld\n", st.fork_pages_copied);
  printf("fork pages shared  : %ld\n", st.fork_pages_shared);
  printf("COW faults/copies  : %ld / %ld\n", st.cow_faults, st.cow_copies);
  printf("exec pages loaded  : %ld\n", st.exec_pages_loaded);
  printf("demand page faults : %ld\n", st.demand_faults);
  exit(0);
}
