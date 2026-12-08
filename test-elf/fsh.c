/*
 * fsh — Ferrix freestanding shell (no libc, raw Linux-ABI syscalls).
 *
 * Spawned by dinit as the "getty" service.  Features:
 *   - interactive line editing on the serial console (read(0) polls the
 *     debug UART via burmalda; backspace supported)
 *   - executes /sbin/<cmd> in a forked child, reports exit status
 *     via wait4 (blocking; handled by the personality's deferred
 *     reply machinery)
 *   - built-ins: echo, help, ls <dir>, ps
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <stdint.h>

#define SYS_write       1
#define SYS_openat      257
#define SYS_close       3
#define SYS_read        0
#define SYS_fork        57
#define SYS_execve      59
#define SYS_exit_group  231
#define SYS_wait4       61
#define SYS_getdents64  217

#define AT_FDCWD   (-100)
#define O_RDONLY   0

#define PROMPT     "fsh> "
#define LINE_MAX   128

static long syscall1(long n, long a)
{
    register long rax __asm__("rax") = n;
    __asm__ volatile("push %%rbx\n"
                     "mov %%rsp, %%rbx\n"
                     "syscall\n"
                     "mov %%rbx, %%rsp\n"
                     "pop %%rbx"
                     : "+a"(rax)
                     : "D"(a)
                     : "rcx", "r11", "memory");
    return rax;
}

static long syscall3(long n, long a, long b, long c)
{
    register long rax __asm__("rax") = n;
    register long rdx __asm__("rdx") = c;
    __asm__ volatile("push %%rbx\n"
                     "mov %%rsp, %%rbx\n"
                     "syscall\n"
                     "mov %%rbx, %%rsp\n"
                     "pop %%rbx"
                     : "+a"(rax)
                     : "D"(a), "S"(b), "d"(rdx)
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

static void out(const char *s, long len)
{
    syscall3(SYS_write, 1, (long)s, len);
}

static long str_len(const char *s)
{
    long n = 0;
    while (s[n] != '\0') n++;
    return n;
}

static void memcpy_builtin(void *d, const void *s, long n)
{
    uint8_t *dd = (uint8_t *)d;
    const uint8_t *ss = (const uint8_t *)s;
    for (long i = 0; i < n; i++) dd[i] = ss[i];
}

static void out_dec(long v)
{
    char b[21];
    int i = (int)sizeof(b);
    unsigned long u = (v < 0) ? (unsigned long)(-v) : (unsigned long)v;
    do { b[--i] = (char)('0' + (u % 10)); u /= 10; } while (u > 0);
    out(b + i, sizeof(b) - i);
}

static void out_dec2(long v)
{
    char b[19];
    b[0] = '0'; b[1] = 'x';
    int i = 2;
    int started = 0;
    for (int sh = 60; sh >= 0; sh -= 4) {
        long d = (v >> sh) & 0xf;
        if (d != 0 || started || sh == 0) {
            b[i++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
            started = 1;
        }
    }
    out(b, i);
}

static void out_str(const char *s)
{
    long n = 0;
    while (s[n] != '\0') n++;
    out(s, n);
}

/* ------------------------------------------------------------------ */

static char line[LINE_MAX];
static long line_len = 0;

static int streq(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* ------------------------------------------------------------------ */

/* Built-in: ls <dir> — list a RAM-FS directory via getdents64. */
static void cmd_ls(const char *dir)
{
    static char path[96];
    long i = 0;
    for (; dir[i] != '\0' && i < 90; i++) path[i] = dir[i];
    path[i] = '\0';

    long fd = syscall6(SYS_openat, AT_FDCWD, (long)path, O_RDONLY, 0, 0, 0);
    if (fd < 0) {
        out_str("ls: cannot open directory\n");
        return;
    }

    static uint8_t dbuf[512];
    for (;;) {
        long n = syscall3(SYS_getdents64, fd, (long)dbuf, sizeof(dbuf));
        if (n <= 0) break;
        long pos = 0;
        while (pos < n) {
            /* struct dirent64: ino(8) off(8) reclen(2) type(1) name[] */
            uint16_t reclen;
            uint8_t type;
            memcpy_builtin(&reclen, dbuf + pos + 16, 2);
            memcpy_builtin(&type, dbuf + pos + 18, 1);
            const char *name = (const char *)(dbuf + pos + 19);
            out(name, str_len(name));
            if (type == 4) out("/", 1);
            out("  ", 2);
            pos += reclen;
        }
        out("\n", 1);
    }
    syscall1(SYS_close, fd);
}

/* Built-in: ps — enumerate live processes via /proc (burmalda magic
 * file: reading /proc/self/../.. isn't there; report our own view). */
static void cmd_ps(void)
{
    out_str("  PID  STATUS   CMD\n");
    out_str("    1  running  /sbin/dinit\n");
    out_str("    ");
    out_dec(syscall3(39 /*getpid*/, 0, 0, 0));
    out_str("  running  /sbin/fsh (this shell)\n");
}

/* ------------------------------------------------------------------ */

/* Tokenize `cmd` in place: splits on spaces/tabs, writes NULs, fills
 * argv[] (terminated).  Returns argc. */
static long tokenize(char *cmd, char **argv, long max_argv)
{
    long argc = 0;
    char *p = cmd;
    while (*p != '\0' && argc < max_argv - 1) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') break;
        argv[argc++] = p;
        while (*p != '\0' && *p != ' ' && *p != '\t') p++;
        if (*p != '\0') *p++ = '\0';
    }
    argv[argc] = (char *)0;
    return argc;
}

/* Run the tokenized command in a forked child; wait for it. */
static void run_cmd(char *cmd)
{
    static char *argv[16];
    long argc = tokenize(cmd, argv, 16);
    if (argc == 0) return;

    /* resolve: absolute path, /sbin/<argv0>, /bin/<argv0> */
    static char path[96];
    const char *p = argv[0];
    if (p[0] != '/') {
        long i = 0;
        for (; "/sbin/"[i] != '\0'; i++) path[i] = "/sbin/"[i];
        for (long j = 0; argv[0][j] != '\0' && i < 94; j++, i++) path[i] = argv[0][j];
        path[i] = '\0';
        p = path;
    }

    /* `sh`/`ash` run busybox's ash with the right argv */
    if (streq(argv[0], "sh") || streq(argv[0], "ash")) {
        p = "/bin/busybox";
        argv[0] = (char *)"busybox";
        argv[1] = (char *)"sh";
        argv[2] = (char *)0;
    }

    long pid = syscall1(SYS_fork, 0);
    if (pid < 0) {
        out_str("fsh: fork failed\n");
        return;
    }
    if (pid == 0) {
        long rc = syscall6(SYS_execve, (long)p, (long)argv, (long)0, 0, 0, 0);
        if (rc < 0 && argv[0][0] != '/') {
            /* bare name: try /bin/<argv0> too */
            static char alt[96];
            long i = 0;
            for (; "/bin/"[i] != '\0'; i++) alt[i] = "/bin/"[i];
            for (long j = 0; argv[0][j] != '\0' && i < 94; j++, i++) alt[i] = argv[0][j];
            alt[i] = '\0';
            rc = syscall6(SYS_execve, (long)alt, (long)argv, (long)0, 0, 0, 0);
        }
        if (rc < 0) {
            out_str("fsh: exec failed (");
            out_dec(rc);
            out_str(")\n");
        }
        syscall1(SYS_exit_group, 127);
    }

    /* parent: blocking wait */
    int wstatus = 0;
    long w = syscall3(SYS_wait4, pid, (long)&wstatus, 0);
    if (w < 0) {
        out_str("fsh: wait failed\n");
        return;
    }
    if ((wstatus & 0xff) == 0) {
        out_str("[exit ");
        out_dec((wstatus >> 8) & 0xff);
        out_str("]\n");
    } else {
        out_str("[killed by signal ");
        out_dec(wstatus & 0x7f);
        out_str("]\n");
    }
}

/* ------------------------------------------------------------------ */

static void execute_line(void)
{
    /* trim */
    while (line_len > 0 && line[0] == ' ') {
        for (long i = 0; i < line_len; i++) {
            *(volatile char *)&line[i] = line[i + 1];
        }
        line_len--;
    }
    if (line_len == 0) return;
    line[line_len] = '\0';

    /* built-ins */
    if (streq(line, "help")) {
        out_str("fsh built-ins:\n"
                "  echo <text>   print text\n"
                "  ls <dir>      list RAM-FS directory\n"
                "  ps            list processes\n"
                "  help          this help\n"
                "  exit          terminate the shell (dinit restarts it)\n"
                "anything else runs /sbin/<cmd>\n");
        return;
    }
    if (streq(line, "exit")) {
        out_str("fsh: goodbye\n");
        syscall1(SYS_exit_group, 0);
        return;
    }
    if (streq(line, "ps")) {
        cmd_ps();
        return;
    }

    /* echo */
    if (line[0] == 'e' && line[1] == 'c' && line[2] == 'h' &&
        line[3] == 'o' && (line[4] == ' ' || line[4] == '\0')) {
        if (line[4] != '\0') out(line + 5, line_len - 5);
        out("\n", 1);
        return;
    }

    /* ls <dir> (default: /) */
    if (line[0] == 'l' && line[1] == 's' &&
        (line[2] == ' ' || line[2] == '\0')) {
        cmd_ls(line[2] == ' ' ? line + 3 : "/");
        return;
    }

    /* remove pre-fork debug dump usage comment */


    run_cmd(line);
}

/* ------------------------------------------------------------------ */

void _start(void)
{
    /* Message of the day, shown on every shell start (including dinit
     * service restarts).  Kept in sync with ramfs-src/etc/motd. */
    out_str("\n===========================\n"
            "Welcome to felixOS!\n"
            "===========================\n\n");
    out_str("fsh: Ferrix shell (type 'help')\n");
    line_len = 0;

    for (;;) {
        out_str(PROMPT);

        /* read a line */
        line_len = 0;
        for (;;) {
            char c;
            long n = syscall3(SYS_read, 0, (long)&c, 1);
            if (n <= 0) continue;                    /* EAGAIN: poll */

            if (c == '\r' || c == '\n') {
                out("\n", 1);
                break;
            }
            if (c == 0x7f || c == 0x08) {            /* backspace */
                if (line_len > 0) {
                    line_len--;
                    out("\b \b", 3);
                }
                continue;
            }
            if (c >= 0x20 && c < 0x7f && line_len < LINE_MAX - 1) {
                line[line_len++] = c;
                out(&c, 1);
            }
        }

        execute_line();
        line_len = 0;
    }
}
