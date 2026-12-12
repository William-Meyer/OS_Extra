// bigfiletest: how large can a file get?
//
//   make clean; make qemu              (original: 12 direct + 1 indirect)
//   make clean; make qemu BIGFILE=1    (11 direct + 1 indirect + 1 doubly-indirect)
//   $ bigfiletest          (writes up to 6000 blocks = ~6 MB)
//   $ bigfiletest 70000    (tries to go past the new 65803-block limit)
#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/kstat.h"
#include "user/user.h"

#define BSIZE 1024

int
main(int argc, char *argv[])
{
  struct kstat ks;
  kstat(&ks);
  int target = argc > 1 ? atoi(argv[1]) : 6000;
  printf("bigfiletest: large files %s, MAXFILE = %ld blocks (%ld KB)\n",
         ks.bigfile_enabled ? "ON" : "OFF", ks.maxfile, ks.maxfile);
  printf("trying to write %d blocks (%d KB)\n", target, target);

  unlink("big.file");
  int fd = open("big.file", O_CREATE | O_WRONLY);
  if (fd < 0) {
    printf("open failed\n");
    exit(1);
  }
  static char buf[BSIZE];
  int t0 = uptime();
  int blocks = 0;
  while (blocks < target) {
    // stamp every block with its own number so we can verify it later
    ((int *)buf)[0] = blocks;
    ((int *)buf)[BSIZE / 4 - 1] = blocks ^ 0x5a5a;
    if (write(fd, buf, BSIZE) != BSIZE) {
      printf("write failed at block %d\n", blocks);
      break;
    }
    blocks++;
    if (blocks % 2000 == 0)
      printf("  %d blocks written\n", blocks);
  }
  close(fd);
  int t1 = uptime();

  struct stat st;
  stat("big.file", &st);
  printf("wrote %d blocks; file size = %ld bytes (%ld KB) in %d ticks\n",
         blocks, st.size, st.size / 1024, t1 - t0);

  // read everything back and check the stamps
  fd = open("big.file", O_RDONLY);
  int bad = 0;
  for (int i = 0; i < blocks; i++) {
    if (read(fd, buf, BSIZE) != BSIZE ||
        ((int *)buf)[0] != i || ((int *)buf)[BSIZE / 4 - 1] != (i ^ 0x5a5a)) {
      bad++;
    }
  }
  close(fd);
  printf("read back %d blocks: %s\n", blocks, bad ? "CORRUPTED" : "all correct");
  unlink("big.file");
  if (blocks < target)
    printf("bigfiletest: hit the maximum file size at %d blocks\n", blocks);
  else
    printf("bigfiletest: PASSED\n");
  exit(0);
}
