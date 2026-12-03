/*
 * Minimal statically linked x86_64 "halt" binary for Ferrix.
 * Executed by dinit on shutdown: prints a line and exits.
 */

#define BURMALDA_SYS_write      1
#define BURMALDA_SYS_exit_group 231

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

void _start(void)
{
    static const char msg[] = "Ferrix: system halted\n";
    syscall3(BURMALDA_SYS_write, 1, (long)msg, sizeof(msg) - 1);
    syscall1(BURMALDA_SYS_exit_group, 0);
    for (;;) __asm__ volatile("pause");
}
