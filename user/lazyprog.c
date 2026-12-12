// lazyprog: a program with a large read-only table (~120 KB of .rodata)
// used by demandtest. It touches only the first N pages of the table
// and reports how much of itself the kernel actually loaded.
//   lazyprog N [q]
#include "kernel/types.h"
#include "kernel/kstat.h"
#include "user/user.h"

#define TABLE_PAGES 30
#define PGSIZE 4096

// Initialised (non-zero) const data lands in the read-only segment of
// the ELF file, so it is part of what exec() must load.
#define ROW(x) x, x + 1, x + 2, x + 3, x + 4, x + 5, x + 6, x + 7
#define ROW64(x) ROW(x), ROW(x + 8), ROW(x + 16), ROW(x + 24), ROW(x + 32), \
                 ROW(x + 40), ROW(x + 48), ROW(x + 56)
#define PAGE(x) ROW64(x), ROW64(x + 64), ROW64(x + 128), ROW64(x + 192), \
                ROW64(x + 256), ROW64(x + 320), ROW64(x + 384), ROW64(x + 448), \
                ROW64(x + 512), ROW64(x + 576), ROW64(x + 640), ROW64(x + 704), \
                ROW64(x + 768), ROW64(x + 832), ROW64(x + 896), ROW64(x + 960)
#define PAGE5(x) PAGE(x), PAGE(x + 1024), PAGE(x + 2048), PAGE(x + 3072), PAGE(x + 4096)

// 30 pages of uint32: 1024 entries per page
__attribute__((aligned(4096))) const uint table[TABLE_PAGES * 1024] = {
  PAGE5(1), PAGE5(5121), PAGE5(10241), PAGE5(15361), PAGE5(20481), PAGE5(25601)
};

int
main(int argc, char *argv[])
{
  struct kstat s0, s1;
  kstat(&s0);
  int n = argc > 1 ? atoi(argv[1]) : 0;
  if (n > TABLE_PAGES)
    n = TABLE_PAGES;
  uint64 sum = 0;
  for (int i = 0; i < n; i++)
    sum += table[i * 1024]; // one read per page
  kstat(&s1);
  if (argc > 2) // quiet mode (used for timing)
    exit(0);
  printf("lazyprog: touched %d/%d table pages (sum %ld), page faults "
         "while touching: %ld, free pages now %ld\n",
         n, TABLE_PAGES, sum, s1.demand_faults - s0.demand_faults,
         s1.freepages);
  exit(0);
}
