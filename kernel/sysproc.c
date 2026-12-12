#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "fs.h"
#include "kstat.h"

extern struct kstat kstats;

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// ---------------- extra-credit system calls ----------------

// int kstat(struct kstat *st): copy kernel counters to user space.
uint64
sys_kstat(void)
{
  uint64 addr;
  struct kstat st;
  argaddr(0, &addr);
  st = kstats;
#if defined(SCHED_FCFS)
  st.sched_policy = 1;
#elif defined(SCHED_PRIORITY)
  st.sched_policy = 2;
#else
  st.sched_policy = 0;
#endif
  st.cow_enabled = COW;
  st.demand_enabled = DEMAND;
  st.bigfile_enabled = BIGFILE;
  st.freepages = kfreepages();
  st.maxfile = MAXFILE;
  struct proc *p = myproc();
  if (copyout(p->pagetable, p->sz, addr, (char *)&st, sizeof(st)) < 0)
    return -1;
  return 0;
}

// int setpriority(int pid, int priority): returns old priority or -1.
uint64
sys_setpriority(void)
{
  int pid, prio;
  argint(0, &pid);
  argint(1, &prio);
  if (prio < 0 || prio > 100)
    return -1;
  return setpriority(pid, prio);
}

// int waitstat(int *status, struct pstat *ps): wait() + timing info.
uint64
sys_waitstat(void)
{
  uint64 st, ps;
  argaddr(0, &st);
  argaddr(1, &ps);
  return kwaitstat(st, ps);
}
