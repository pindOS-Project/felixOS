/* Ferrix stub sys/stat.h wrapper: chains to the real one and adds
 * Linux-specific SEEK_HOLE/SEEK_DATA which musl's stdio/unistd lack. */
#ifndef _STUB_SYS_STAT_H
#define _STUB_SYS_STAT_H
#include_next <sys/stat.h>
#ifndef SEEK_HOLE
#define SEEK_HOLE 4
#endif
#ifndef SEEK_DATA
#define SEEK_DATA 3
#endif
#endif
