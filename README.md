# Ferrix (felixOS)

POSIX personality on the seL4 microkernel (x86_64 / pc99). A working userland
(dinit, BusyBox, Chimera coreutils, zsh) running as POSIX processes atop a
modified seL4 kernel, served by the burmalda POSIX personality server.

## Architecture

```
seL4 kernel (x86_64/pc99, modified)
  └─ rootserver = ferrix-init (PID 0; loads dinit as POSIX PID 1)
       ├─ burmalda (POSIX personality: serves UnknownSyscall faults)
       └─ POSIX processes (dinit, fsh, busybox/ash, chimera utils, zsh)
            each in its own VSpace (PML4 + ASID)
            syscalls via UnknownSyscall fault on shared endpoint
            badge == POSIX pid
```

### How syscalls work

Threads flagged with `seL4_TCBFlag_posixSyscalls` trap to the shared fault
endpoint with a badge equal to their POSIX pid. `burmalda` receives the
`seL4_Fault_UnknownSyscall` message, inspects the Linux x86_64 syscall number
in `MR0` (RAX), dispatches to the matching handler, and replies with the full
18-register set so the kernel copies it back into the faulting thread
(`FaultIP + 2` skips the `syscall` instruction). Unsupported syscalls return
`-ENOSYS`.

### Process model

* Each POSIX process owns a fresh `PML4` + `ASID` and a frame registry
  (`vaddr → {frame cap, alias cap}`).
* `fork` duplicates the parent VSpace page-by-page through scratch windows;
  the child TCB is created but not started until burmalda resumes it with the
  parent's registers (`rax = 0`).
* `execve` wipes the proc's frames, loads a static `ET_EXEC` ELF64 image
  (4 KiB pages, plus 2 MiB large pages for aligned segments ≥ 2 MiB), builds a
  Linux-style initial stack (`argc/argv/envp/auxv`), and restarts the TCB.
* `exit` marks the proc dead, delivers `SIGCHLD` to the parent, and wakes any
  blocked `wait4`/`waitid`. `reap` frees the proc's CNode slots so badges can
  be reused.
* Maximum 8 concurrent processes (`FERRIX_MAX_PROCS`), up to 2048 mapped pages
  per process (~8 MiB).

## Components

| Path | Description |
|------|-------------|
| `burmalda/` | POSIX personality server (static library linked into ferrix-init). ~60 syscall handlers, dynamic RAM-FS, pipes, signals, timers, VGA console output. |
| `ferrix-init/` | Root task / PID 0. ELF loader, process lifecycle hooks, VGA framebuffer mapping, serial IRQ4 → notification binding, `burmalda_run()` dispatch loop. |
| `dinit/` | Service manager (submodule: `davmac314/dinit`). Runs as POSIX PID 1, supervises `getty` → `fsh` and other services. |
| `musllibc/` | musl C library (submodule). Used for static, no-pie, `ET_EXEC` cross-compilation of userland binaries. |
| `sel4runtime/` | seL4 C runtime (submodule). Provides `_start`, `__sel4_start_main`, TLS setup. |
| `seL4_tools/` | seL4 build tools / cmake scaffolding (submodule). |
| `seL4/` | Modified seL4 microkernel (submodule). |
| `ferrixutils/` | Chimera Linux core userland (submodule). 136 statically built utilities (`grep`, `cat`, `ls`, `uname`, …). |
| `test-elf/` | Freestanding test ELFs: `fsh` (interactive shell), `halt`, `idle`, `hello`. |
| `tools/` | Cross-toolchain config, `mkcpio.py` RAM-FS generator, stub sysroot. |
| `ramfs-src/` / `rootfs/` | Seed content for the embedded newc-cpio RAM filesystem. |

## Implemented syscalls

`read`, `write`, `open`, `openat`, `close`, `stat`, `fstat`, `lstat`, `statx`,
`newfstatat`, `lseek`, `mmap`, `brk`, `mprotect`, `munmap`, `rt_sigaction`,
`rt_sigprocmask`, `rt_sigreturn`, `ioctl`, `writev`, `dup2`, `dup3`, `pipe`,
`pipe2`, `getdents64`, `poll`, `pselect6`, `clone`, `fork`, `execve`, `exit`,
`exit_group`, `wait4`, `waitid`, `kill`, `tkill`, `tgkill`, `uname`, `fcntl`,
`getcwd`, `chdir`, `fchdir`, `unlink`, `unlinkat`, `chmod`, `fchmod`, `umask`,
`getrlimit`, `prlimit64`, `getuid`, `geteuid`, `getgid`, `getegid`, `getpid`,
`getppid`, `getpgid`, `setpgid`, `setsid`, `arch_prctl`, `futex`, `set_tid_address`,
`timer_create`, `timer_settime`, `timer_delete`, `clock_gettime`, `nanosleep`,
`clock_nanosleep`, `setitimer`, `getrusage`, `times`, `sigaltstack`, `rt_sigsuspend`,
`madvise`, `flock`, `readlink`, `rename`, `renameat2`, `mkdir`, `mkdirat`, `rmdir`,
`sendfile`, `copy_file_range`, `access`, `connect`, `accept`, `bind`, `listen`,
`socket`, `reboot`, `prctl`, `gettid`, `sync`, `gettid`.

Missing or stubbed: `epoll*`, `sendmsg/recvmsg`, `mremap`, `sched_*`,
`sigaltstack` (ENOSYS), `mmap` with file-backed fd (ENOSYS), `O_TRUNC` (ignored),
`rename`/`link`/`symlink` on RAM-FS (ENOSYS except `renameat2`/`rename`),
`readlink` (only `/proc/self/exe` and `/proc/self/cwd`).



## RAM filesystem

A dynamic RAM-FS lives in burmalda (8 MiB pool, max 256 entries). Seeded from:
* compiled-in service files (`/etc/dinit.d/boot`, `getty`),
* embedded ELF blobs (`/sbin/dinit`, `/bin/fsh`, `/bin/busybox` + applets,
  `/sbin/halt`, `/sbin/idle`),
* `rootfs.cpio` (newc archive built from `ramfs-src/` by `tools/mkcpio.py`).

Supported: `openat(O_CREAT)`, `write` (buffer grows via pool), `read`, `unlink`
(tombstone — name cleared, pool memory not reclaimed), `getdents64` (512 B buffer,
single directory level), `fstat`/`stat`/`newfstatat`/`statx`/`lseek`. No
ownership/permission checks (mode is decorative).

## Signals

* `sigaction` stores handler/flags/restorer/mask (32-byte kernel layout).
* `sigprocmask` blocks/unblocks/sets the mask; pending unblocked signals are
  delivered at syscall boundaries.
* `sigreturn` restores the saved fault context.
* Fatal signals (`SIGTERM`, `SIGKILL`, etc. with default action) suspend the
  target TCB, mark it exited, deliver `SIGCHLD` to the parent, and wake blocked
  `wait4`.
* Limitations: delivery only at syscall boundaries (no asynchronous
  preemption), one nested signal context slot, `SA_RESTART`/`SA_NODEFER` ignored,
  no `sigaltstack`.

## Timers / clock

* `timer_create` / `timer_settime` / `timer_delete` (4 slots per proc,
  `SIGALRM` on expiry).
* `nanosleep` / `clock_nanosleep` defer the thread until TSC deadline.
* TSC is **not calibrated** (`_tsc_hz == 0`, 1 tick = 1 ns). Monotonic but not
  wall-time accurate; `CONFIG_IOPORT` is disabled so PIT calibration via port
  I/O would fault in userland.

## VGA console

`ferrix_vga_init` parses the framebuffer from the multiboot bootinfo (GRUB VBE
or multiboot2 fb header), maps it into the root task at `0x48000000` via device
untypeds (2 MiB large pages preferred, 4 KiB fallback), and hands it to
burmalda's ANSI-lite VGA renderer (`vgaconsole.c`): 8×16 glyphs,
`\n \r \b \t`, `ESC[2J/H/K`, `ESC[<n>A/B/C/D`, SGR colors. Output is mirrored
to serial (`seL4_DebugPutChar`). On QEMU `-kernel` (text mode) there is no
framebuffer; serial is the only console.

## Blocking console I/O

Serial COM1 (IRQ4) is routed through the IOAPIC to a seL4 notification bound to

## Build

Requirements (from `CONTEXT.md`):
* Cross-toolchain: `/home/enexis/tools/x86_64-linux-musl-cross/`
  plus wrappers `/home/enexis/tools/bin/x86_64-linux-musl-{gcc,g++,ar,ld,…}`.
* Meson (in `.venv`), `MAKE=/usr/bin/make`, `PATH` including `.venv/bin`.
* BusyBox: `tools/busybox-1.36.1-ferrix/` (static, no-pie, `ET_EXEC`).
* zsh 5.9 + ncurses 6.4 static (built separately in `/tmp/`).

```bash
cd /home/enexis/felixos
export PATH="/home/enexis/felixos/.venv/bin:$PATH"
cmake --build build/ferrix --target rootserver_image -j2
```

The top-level `CMakeLists.txt` declares `musllibc`, `sel4runtime`, `burmalda`,
and `ferrix-init` subdirectories and builds the `rootserver_image` (kernel +
rootserver + embedded images + cpio RAM-FS).

## Running in QEMU

```bash
cd build/ferrix
(sleep 15; printf 'sh\n'; sleep 12; printf 'uname -a\n'; sleep 8) | \
  timeout 50 ./simulate > /tmp/test.log 2>&1
```

`simulate` is generated by `GenerateSimulateScript()` from the top-level CMake.
Serial console is used for input/output.

### Verified working (QEMU)
* `fsh> uname -a` → `Linux ferrix 6.1.0-ferrix Ferrix`
* `fsh> cat /etc/dinit.d/boot` → service file contents
* `fsh> sh` → BusyBox `ash` prompt
* `fork` + `execve` of chimera/busybox binaries, `wait4` exit status
* `dinit` as PID 1 supervising `getty` → `fsh` with `restart: yes`
* VGA console output (GRUB/multiboot path)

## Known issues

* **zsh exec hangs**: zsh (1.6 MiB, static musl + ncurses) loads but no syscall
  follows `WriteRegisters(resume=true)`. Likely CNode/untyped exhaustion from
  many 4 KiB pages; large pages don't cover its 1.4 MiB `LOAD1`.
* **CNode 2^17 regression**: untypeds exhausted at boot; `KernelRootCNodeSizeBits=14`
  is the working value, but slots still run out under zsh load.
* **Memory not freed** on `exit`/`execve` (untyped pages cannot be returned);
  `munmap` is a no-op.
* **pselect6** returns immediately (busy loop); only `poll` blocks properly.
* **Signals** only delivered at syscall boundaries.
* First 2–3 piped UART bytes can be garbage (FIFO residue).

## Real hardware

See `hw-boot/` — GRUB multiboot USB image for real PCs (serial COM1 115200 8N1,
Nehalem+ CPU, ≥128 MiB RAM).

## Submodules

This repository uses git submodules for external dependencies:

| Path | Upstream |
|------|----------|
| `burmalda` | https://github.com/pindOS-Project/burmalda |
| `dinit` | https://github.com/davmac314/dinit |
| `ferrix-init` | https://github.com/pindOS-Project/ferrix-init |
| `seL4` | https://github.com/pindOS-Project/seL4 |
| `ferrixutils` | https://github.com/pindOS-Project/ferrixutils |
| `musllibc` | https://github.com/pindOS-Project/musllibc |
| `sel4runtime` | https://github.com/pindOS-Project/sel4runtime |
| `seL4_tools` | https://github.com/pindOS-Project/seL4_tools |

After cloning:

```bash
git submodule update --init --recursive
```

## License

BSD-2-Clause (project code). Submodules retain their own upstream licenses
(seL4 GPLv2, dinit Apache-2.0, musl MIT, seL4runtime CC-BY-SA-4.0, Chimera
userland BSD variants).

the root TCB. `read(0)` with no data returns `BURMALDA_NO_REPLY`; burmalda
saves the fault registers and waits. On the serial IRQ it completes the deferred
read via `TCB_WriteRegisters(resume=true)`. `poll` on fd 0 works the same way
(one-character pushback shared with `read`).
