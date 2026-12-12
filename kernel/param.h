#define NPROC       64                // maximum number of processes
#define NCPU        8                 // maximum number of CPUs
#define NOFILE      16                // open files per process
#define NFILE       100               // open files per system
#define NINODE      50                // maximum number of active i-nodes
#define NDEV        10                // maximum major device number
#define ROOTDEV     1                 // device number of file system root disk
#define MAXARG      32                // max exec arguments
#define MAXOPBLOCKS 10                // max # of blocks any FS op writes
#define LOGBLOCKS   (MAXOPBLOCKS * 3) // max data blocks in on-disk log
#define NBUF        (MAXOPBLOCKS * 3) // size of disk block cache
#if BIGFILE
#define FSSIZE      100000            // big enough for a 64 MB file
#else
// (original xv6: 2000) - raised so that bigfiletest on the original
// kernel is limited by MAXFILE, not by running out of disk space.
#define FSSIZE      10000             // size of file system in blocks
#endif
#define MAXPATH     128               // maximum file path name
#define USERSTACK   1                 // user stack pages
#define DEFAULT_PRIORITY 10           // PRIORITY scheduler: smaller = more important
