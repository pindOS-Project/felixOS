# Ferrix — контекст для ИИ-агента (продолжение разработки)

Проект: POSIX-персональность (burmalda) + пользовательское окружение
на seL4 microkernel (x86_64/pc99). Цель — работающий userland
(Chimera coreutils, busybox, zsh) поверх seL4 через syscall-персональность.

## Архитектура (кратко)

```
seL4 kernel (x86_64/pc99, модифицированный)
  └─ rootserver = ferrix-init (загружает dinit из RAM-FS через exec)
       ├─ burmalda (POSIX personality, обслуживает syscall-faults)
       └─ процессы (fsh, busybox, chimera utils, zsh)
            каждый в собственном VSpace (PML4+ASID)
            syscall'ы через UnknownSyscall fault на общий EP
            badge == POSIX pid
```

## Ключевые файлы

| Файл | Что | Размер |
|---|---|---|
| `burmalda/src/burmalda.c` | POSIX personality: ~60 syscalls, RAM-FS, pipes, сигналы, таймеры | 2490 строк |
| `burmalda/include/burmalda/protocol.h` | syscall номера, hook typedefs, errno | 292 |
| `ferrix-init/src/main.c` | root task: proc table, ferrix_exec/spawn/exit/reap/terminate hooks | 701 |
| `ferrix-init/src/elf_loader.c` | ELF loader: ET_EXEC, 4K + 2MiB large pages, fork copy | 762 |
| `ferrix-init/src/elf_loader.h` | ferrix_proc_t struct, API | |
| `ferrix-init/src/*_embed.S` | incbin: dinit, halt, idle, fsh, busybox, rootfs.cpio | |
| `test-elf/fsh.c` | интерактивный shell (freestanding, no libc) | 373 |
| `test-elf/{halt,idle}.c` | тестовые ELF для exec | |
| `tools/ferrix-cross.ini` | meson cross-file (musl static, no-pie) | |
| `tools/stub-sysroot/` | stub libacl, libxo, sys/queue.h, linux/statx.h, sys/stat.h wrapper | |
| `tools/mkcpio.py` | newc cpio generator из ramfs-src/ | |
| `tools/busybox-1.36.1-ferrix/` | busybox сборка (static, ET_EXEC, 165 КБ) | |
| `ramfs-src/` | содержимое RAM-FS: etc/dinit.d/{boot,getty}, bin/{busybox,chimera,zsh}, terminfo | 3.4 МБ cpio |
| `hw-boot/` | GRUB multiboot для реального ПК (serial console) | |
| `ferrixutils/` | Chimera Linux userland исходники (meson) | |
| `build-ferrix/` в ferrixutils | собрано 136 бинарников (static musl ET_EXEC) | |
| `ISSUES.md` | известные ограничения и баги | |

## Сборка и запуск

```bash
# Образ (kernel + rootserver = dinit + всё встроенное)
cd /home/enexis/felixos
export PATH="/home/enexis/felixos/.venv/bin:$PATH"
cmake --build build/ferrix --target rootserver_image -j2

# Запуск QEMU (serial console, stdin piped для тестов)
cd build/ferrix
(sleep 15; printf 'sh\n'; sleep 12; printf 'uname -a\n'; sleep 8) | \
  timeout 50 ./simulate > /tmp/test.log 2>&1
```

При добавлении файлов в `ramfs-src/`: `touch ferrix-init/src/rootfs_embed.S`
или `rm build/ferrix/ferrix-init/ramfs.cpio` перед пересборкой (incbin
не отслеживает изменения автоматически).

## Инструментарий

- Кросс-тулчейн: `/home/enexis/tools/x86_64-linux-musl-cross/` +
  wrapper'ы `/home/enexis/tools/bin/x86_64-linux-musl-{gcc,g++,ar,ld,...}`
  (bash `exec -a` фикс для ZCode sandbox argv0 mangling).
- Meson: `/home/enexis/felixos/.venv/bin/meson` (pip install meson).
- `MAKE=/usr/bin/make` обязателен (sandbox argv0 issue).
- busybox: `tools/busybox-1.36.1-ferrix/` (config в .config, static no-pie).
- zsh 5.9: `/tmp/zsh-5.9/` собран (static musl + ncurses 6.4 static,
  ET_EXEC, 1.6 МБ) — `/tmp/ncurses-6.4/` тоже там.

## CNode / память — ВАЖНО

`KernelRootCNodeSizeBits=14` (16384 слотов) — РАБОЧАЯ конфигурация.
2^17 — РЕГРЕССИЯ: untypeds исчерпаны на буте (причина не установлена).

Каждый 4K retype из большого untyped расходует промежуточные слоты.
Память процессов: `FERRIX_MAX_CHILD_FRAMES=2048` страниц (~8 МБ/процесс).
Память при exec/exit НЕ возвращается (untyped невозвратен из страниц).

Large pages (2 MiB) реализованы в elf_loader (`map_frame_fill_lp`,
LP_SIZE) — применяются к сегментам с p_vaddr и p_offset выровненными
на 2 МиБ и размером ≥ 2 МиБ (dinit покрывает ~2/3 сегментов, zsh — нет).

## Что работает (verified в QEMU)

```
fsh> uname -a          → Linux ferrix 6.1.0-ferrix Ferrix   (chimera uname)
fsh> cat /etc/dinit.d/boot  → type: internal / depends-on: getty
fsh> grep -F getty /etc/dinit.d/boot  → depends-on: getty
fsh> sh                → BusyBox v1.36.1 built-in shell (ash) → # prompt
```

dinit загружает getty-сервис → fsh, сервисы с restart: yes
перезапускаются через SIGCHLD + waitid. Blocking read(0) через
COM1 IRQ4 → IOAPIC → bound notification → deferred reply completion.
Shell echo/ls/grep/cat/uname — всё из chimera/busybox бинарников
через fork+execve.

## Сигналы

- sigaction (kernel-layout struct, 32 B), sigprocmask (block/unblock/
  setmask, доставляет pending unblocked на выходе), sigreturn (frame
  на стеке: siginfo 128B + ucontext 936B + restorer addr).
- Fatal kill (SIGTERM/KILL с DFL) → TCB_Suspend + mark exited +
  SIGCHLD родителю + wake blocking wait4.
- SIGCHLD при exit ребёнка → pending у родителя.
- Ограничение: доставка только в syscall-границах (не асинхронно).

## БЛОКЕР: zsh exec зависает

zsh собран (musl static + ncurses 6.4 static, ET_EXEC, 1.6 МБ) и
загружен в RAM-FS (`/bin/zsh`). Exec из fsh: WriteRegisters(resume=true)
возвращает err=0, но после этого — ни одного syscall от ребёнка,
290 секунд тишины. Для busybox (165 КБ, 40 страниц) exec мгновенный.

Гипотезы:
1. elf_load зависает на какой-то странице zsh — добавить print
   page_vaddr в цикл map_frame_fill и найти точную страницу.
2. Large-page registry (`_lp_registry`) может конфликтовать со
   scratch-маппингом при смешивании 4K/LP — zsh LOAD1 = 1.4 МиБ
   (не big), LOAD2 RW не выровнен — оба 4K. Проверить, что смешивание
   работает.
3. zsh может стартовать и висеть в ZLE/ncurses init (TERM env не
   установлен — envp=NULL в setup_initial_stack) — добавить print.
4. Реальное железо может быть быстрее (TCG vs KVM) — тест на ПК.

## Известные нерешённые проблемы

- cat (chimera) из ash-сессии — вывод терялся (решено для fsh-сессий
  через sendfile/copy_file_range — проверено в fsh-контексте)
- Первые 2-3 символа piped-ввода — мусор UART FIFO (интерактив не
  затрагивает)
- В логе шум "Insufficient memory" от перебора untypeds в
  ferrix_retype (benign, каждый неудачный → следующий)
- write(1) для RAM-FS файлов из read-only blob (ro=true) — EACCES
- Память процессов не возвращается при exit/exec (untyped невозвратен)
- CNode слоты: пул с реюзом (ferrix_free_slot) но untypeds — утечка

## VGA-консоль (реализовано)

ferrix-init/src/vga.c + burmalda/src/vgaconsole.c + vgafont.h:
framebuffer из bootinfo (VBE или multiboot2 FB chunk) мапится в root
vsace (0x48000000, device untypeds, 2MiB LP с elf_root_map_large_frame,
gap живыми untyped-caps), burmalda рендерит все console-пишеты (8x16
шрифт, ANSI-lite: \n\r\b\t, ESC[2J/H/K/A/B/C/D, SGR). GRUB: multiboot1
заголовок ядра запрашивает 1024x768x32 (KernelMultibootGFX* в
configs/Ferrix_x86_64*.cmake). QEMU e2e: интерактив fsh (uname, ls,
help) отрисован на VGA (screendump через QMP).

## Syscall покрытие (батч 2)

cwd/exe-трекинг в bproc (proc_abs_path резолвит относительные пути),
rename/mkdir/rmdir/chmod, readlink /proc/self/exe|cwd, TCSETS-персист,
deferred poll(2) на консоль (pushback-байт общий с read), PID reuse
(alloc_pid + reap в отложенном wait4). Проверено e2e в QEMU: pwd/mkdir/
uname/ls/cat/grep чисто, fork не исчерпывает таблицу процессов.

## Реальное железо

`hw-boot/` — GRUB multiboot USB образ (README внутри):
- `grub-install --boot-directory=/mnt/boot/grub --target=i386-pc /dev/sdX`
- Serial COM1 115200 8N1
- Требования: x86_64 CPU Nehalem+, ≥128 МБ RAM, COM-порт
- `hw-boot/boot/kernel/` — kernel + rootserver (копируются из
  build/ferrix/images/)

## Следующие шаги (приоритет)

1. **zsh exec hang** — трассировка per-page в elf_load
   (print page_vaddr в map_frame_fill), найти зависающую страницу.
2. **getcwd с кешем cwd** в bproc (chdir должен сохранять путь).
3. **readlink для /proc/self/exe** → реальный путь текущего бинарника.
4. **termios TCSETS с сохранением** — сохранить flag changes в bproc.
5. **Рекомендация**: сначала решить zsh hang, потом ncurses terminfo
   в cpio, затем zsh с ZLE как основной shell.
