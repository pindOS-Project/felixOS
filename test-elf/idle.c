/*
 * Minimal "idle" service process for Ferrix: spins for ~1-2 seconds
 * (uncalibrated), then exits — lets dinit demonstrate SIGCHLD-driven
 * service restart.
 */

#define BURMALDA_SYS_exit_group 231

static long syscall1(long number, long arg0)
{
    register long rax __asm__("rax") = number;
    __asm__ volatile("push %%rbx\n"
                     "mov %%rsp, %%rbx\n"
                     "syscall\n"
                     "mov %%rbx, %%rsp\n"
                     "pop %%rbx"
                     : "+a"(rax)
                     : "D"(arg0)
                     : "rcx", "r11", "memory");
    return rax;
}

#define SYS_openat 257
#define SYS_close  3
#define SYS_unlink 87
#define AT_FDCWD   (-100)
#define O_CREAT    0x40
#define O_WRONLY   1
#define O_RDONLY   0

static long syscall3(long number, long arg0, long arg1, long arg2)
{
    register long rax __asm__("rax") = number;
    register long rdx __asm__("rdx") = arg2;
    __asm__ volatile("push %%rbx\n"
                     "mov %%rsp, %%rbx\n"
                     "syscall\n"
                     "mov %%rbx, %%rsp\n"
                     "pop %%rbx"
                     : "+a"(rax)
                     : "D"(arg0), "S"(arg1), "d"(rdx)
                     : "rcx", "r11", "memory");
    return rax;
}

static long syscall6(long n, long a, long b, long c, long d, long e, long f)
{
    register long rax __asm__("rax") = n;
    register long r10 __asm__("r10") = d;
    register long r8 __asm__("r8") = e;
    register long r9 __asm__("r9") = f;
    __asm__ volatile("push %%rbx\n"
                     "mov %%rsp, %%rbx\n"
                     "syscall\n"
                     "mov %%rbx, %%rsp\n"
                     "pop %%rbx"
                     : "+a"(rax)
                     : "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
                     : "rcx", "r11", "memory");
    return rax;
}

static void ramfs_selftest(void)
{
    static const char path[] = "/tmp/ramfs-test";
    static const char wmsg[] = "ramfs write works";
    char rbuf[32];

    long fd = syscall6(SYS_openat, AT_FDCWD, (long)path,
                       O_CREAT | O_WRONLY, 0644, 0, 0);
    if (fd < 0) {
        syscall3(1, 1, (long)"ramfs: openat O_CREAT FAIL\n", 25);
        return;
    }
    syscall3(1, fd, (long)wmsg, sizeof(wmsg) - 1);
    syscall1(SYS_close, fd);

    fd = syscall6(SYS_openat, AT_FDCWD, (long)path, O_RDONLY, 0, 0, 0);
    if (fd < 0) {
        syscall3(1, 1, (long)"ramfs: reopen FAIL\n", 19);
        return;
    }
    long n = syscall3(0, fd, (long)rbuf, sizeof(wmsg) - 1);
    syscall1(SYS_close, fd);

    int ok = (n == (long)(sizeof(wmsg) - 1));
    for (long i = 0; ok && i < n; i++) ok = (rbuf[i] == wmsg[i]);
    syscall1(SYS_unlink, (long)path);

    if (ok) {
        syscall3(1, 1, (long)"ramfs: selftest PASS\n", 21);
    } else {
        syscall3(1, 1, (long)"ramfs: selftest FAIL\n", 21);
    }
}

void _start(void)
{
    ramfs_selftest();

    static const char msg[] = "idle: one life lived, exiting\n";
    /* write(1, msg, len) via inline syscall with rbx-saved rsp */
    register long rax __asm__("rax") = 1;
    register long rdx __asm__("rdx") = (long)(sizeof(msg) - 1);
    __asm__ volatile("push %%rbx\n"
                     "mov %%rsp, %%rbx\n"
                     "syscall\n"
                     "mov %%rbx, %%rsp\n"
                     "pop %%rbx"
                     : "+a"(rax)
                     : "D"(1), "S"((long)msg), "d"(rdx)
                     : "rcx", "r11", "memory");

    for (volatile unsigned long i = 0; i < 4000000UL; i++) {
        __asm__ volatile("pause");
    }
    syscall1(BURMALDA_SYS_exit_group, 0);
    for (;;) __asm__ volatile("pause");
}
