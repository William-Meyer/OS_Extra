// cowtest: measure what fork() costs, and check copy-on-write correctness.
//
//   make clean; make qemu            (original: fork copies every page)
//   make clean; make qemu COW=1      (copy-on-write fork)
//   $ cowtest
#include "kernel/types.h"
#include "kernel/kstat.h"
#include "user/user.h"

#define PAGES 1024           // 4 MB of heap
#define PGSIZE 4096

static uint64
freepages(void)
{
  struct kstat st;
  kstat(&st);
  return st.freepages;
}

int
main(void)
{
  struct kstat a, b;
  kstat(&a);
  printf("cowtest: copy-on-write fork is %s\n", a.cow_enabled ? "ON" : "OFF");

  // 1. Give the parent a large, fully touched heap.
  char *mem = sbrk(PAGES * PGSIZE);
  if (mem == SBRK_ERROR) {
    printf("sbrk failed\n");
    exit(1);
  }
  for (int i = 0; i < PAGES; i++)
    mem[i * PGSIZE] = 'P'; // parent's data
  printf("parent heap: %d pages, all written\n", PAGES);

  // 2. Memory consumed by a single fork().
  int pfd[2], cfd[2];
  pipe(pfd);
  pipe(cfd);
  uint64 before = freepages();
  int pid = fork();
  if (pid == 0) {
    char c;
    read(pfd[0], &c, 1); // wait until the parent has measured
    // child writes to 10% of the pages
    uint64 f0 = freepages();
    for (int i = 0; i < PAGES / 10; i++)
      mem[i * PGSIZE] = 'C';
    uint64 f1 = freepages();
    printf("child wrote %d pages -> %ld more pages used\n", PAGES / 10,
           f0 - f1);
    // child must still see the parent's data on pages it did not write
    int bad = 0;
    for (int i = PAGES / 10; i < PAGES; i++)
      if (mem[i * PGSIZE] != 'P')
        bad++;
    write(cfd[1], "x", 1);
    exit(bad ? 1 : 0);
  }
  uint64 after = freepages();
  printf("fork() used %ld physical pages (%ld KB)\n", before - after,
         (before - after) * 4);
  write(pfd[1], "x", 1);
  char c;
  read(cfd[0], &c, 1);
  // parent writes too: its pages must be unaffected by the child
  int bad = 0;
  for (int i = 0; i < PAGES; i++)
    if (mem[i * PGSIZE] != 'P')
      bad++;
  int st;
  wait(&st);
  printf("isolation check: parent %s, child %s\n", bad ? "FAILED" : "ok",
         st ? "FAILED" : "ok");

  // 3. Time 20 fork()+exit() pairs - the fork-then-exec pattern
  //    the shell uses for every command.
  int t0 = uptime();
  for (int i = 0; i < 20; i++) {
    int p = fork();
    if (p == 0)
      exit(0);
    wait(0);
  }
  int t1 = uptime();
  printf("20 x fork()+exit() of a %d-page process: %d ticks\n", PAGES,
         t1 - t0);

  kstat(&b);
  printf("kernel counters during this test:\n");
  printf("  pages copied by fork : %ld\n",
         b.fork_pages_copied - a.fork_pages_copied);
  printf("  pages shared by fork : %ld\n",
         b.fork_pages_shared - a.fork_pages_shared);
  printf("  COW page faults      : %ld\n", b.cow_faults - a.cow_faults);
  printf("  COW pages copied     : %ld\n", b.cow_copies - a.cow_copies);
  printf("cowtest: %s\n", (bad || st) ? "FAILED" : "PASSED");
  exit(0);
}
