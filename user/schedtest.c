// schedtest: compare CPU scheduling policies.
//
// Creates five CPU-bound processes that "arrive" in order P1..P5:
//   P1 is a long job (30 ticks of work), P2..P5 are short jobs.
// Each process is also given a priority (used only by SCHED=PRIORITY).
// The parent then collects per-process statistics with waitstat() and
// prints arrival, first-run, finish, turnaround and waiting times,
// all measured in timer ticks by the kernel.
//
// Run it with ONE CPU so the policies can be compared fairly:
//   make clean; make qemu CPUS=1 SCHED=RR        (original xv6)
//   make clean; make qemu CPUS=1 SCHED=FCFS
//   make clean; make qemu CPUS=1 SCHED=PRIORITY
//   $ schedtest
#include "kernel/types.h"
#include "kernel/kstat.h"
#include "user/user.h"

#define NJOB 5
static int burst[NJOB] = {30, 4, 8, 6, 2};    // CPU ticks of work
static int prio[NJOB] = {20, 5, 1, 15, 10};   // smaller = more important

static volatile uint64 sink;
static uint64 iters_per_tick;

// Busy loop for approximately `ticks` timer ticks of CPU time.
static void
spin(uint64 n)
{
  for (uint64 i = 0; i < n; i++)
    sink += i ^ (sink >> 3);
}

// Measure how many loop iterations fit in one tick on this machine
// (QEMU and real hardware differ a lot), so bursts are in ticks.
// Time one long, uninterrupted run (doubling its length until it takes
// at least 10 ticks): making a system call every few thousand
// iterations would slow the loop down and skew the measurement.
static void
calibrate(void)
{
  uint64 n = 100000;
  for (;;) {
    int t0 = uptime();
    while (uptime() == t0) // start right at a tick boundary
      ;
    t0 = uptime();
    spin(n);
    int dt = uptime() - t0;
    if (dt >= 10) {
      iters_per_tick = n / dt;
      return;
    }
    n *= 2;
  }
}

static void
pr2(int x10) // print a value that was multiplied by 10
{
  printf("%d.%d", x10 / 10, x10 % 10);
}

int
main(int argc, char *argv[])
{
  struct kstat ks;
  static char *policy[] = {"ROUND ROBIN", "FCFS", "PRIORITY"};
  kstat(&ks);
  printf("schedtest: scheduler = %s\n", policy[ks.sched_policy]);

  calibrate();
  printf("calibration: %ld loop iterations per tick\n", iters_per_tick);

  // Make the parent the most important process so that, under the
  // priority scheduler, it can create all children before they run.
  setpriority(getpid(), 0);

  int pids[NJOB];
  int start = uptime();
  for (int i = 0; i < NJOB; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      spin(burst[i] * iters_per_tick);
      exit(0);
    }
    pids[i] = pid;
    setpriority(pid, prio[i]);
  }

  struct pstat ps[NJOB];
  int order[NJOB];
  for (int n = 0; n < NJOB; n++) {
    struct pstat s;
    int pid = waitstat(0, &s);
    for (int i = 0; i < NJOB; i++)
      if (pids[i] == pid) {
        ps[i] = s;
        order[n] = i;
      }
  }

  printf("\njob burst prio  arrive  start  finish  turnaround  waiting  response\n");
  int tat = 0, wt = 0, rt = 0;
  for (int i = 0; i < NJOB; i++) {
    int t = ps[i].etime - ps[i].ctime;
    int w = t - ps[i].rtime;
    int r = ps[i].stime - ps[i].ctime;
    if (w < 0)
      w = 0;
    tat += t;
    wt += w;
    rt += r;
    printf("P%d   %d     %d     %d      %d      %d      %d          %d        %d\n",
           i + 1, burst[i], ps[i].priority, ps[i].ctime - start,
           ps[i].stime - start, ps[i].etime - start, t, w, r);
  }
  printf("completion order:");
  for (int n = 0; n < NJOB; n++)
    printf(" P%d", order[n] + 1);
  printf("\naverage turnaround = ");
  pr2(tat * 10 / NJOB);
  printf(" ticks, average waiting = ");
  pr2(wt * 10 / NJOB);
  printf(" ticks, average response = ");
  pr2(rt * 10 / NJOB);
  printf(" ticks\n");
  exit(0);
}
