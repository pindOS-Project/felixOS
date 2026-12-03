# ISSUES — Ferrix POSIX personality (burmalda + ferrix-init)

Состояние: dinit работает как сервис-менеджер на seL4/Ferrix (загрузка
сервис-файлов из RAM-ФС, зависимости, fork/execve сервисов, SIGCHLD,
reap, restart-таймеры, живой event loop). Ниже — известные ограничения
и незакрытые подсистемы.

## Ограничения сигналов

- **Доставка только в syscall-границах.** Сигнал подменяет контекст
  потока в точке UnknownSyscall-fault (см. `burmalda_deliver_signal` в
  `burmalda/src/burmalda.c`). Compute-bound поток, не делающий syscalls,
  недоставабелен. Для однопоточного dinit достаточно (он всегда
  возвращается в pselect6), но это не прерывание по-настоящему.
- **Один вложенный уровень signal-контекста** (`in_signal`, один слот
  `saved_mrs`). Вложенный сигнал во время handler'а перезапишет
  сохранённый контекст. musl/dinit неNested в текущих сценариях, но
  семантика Linux не полная.
- **Нет генерации исключений как сигналов**: SIGSEGV/SIGFPE/SIGILL от
  VMFault/UserException не маппятся (burmalda их только логирует как
  unexpected fault). Наследующий шаг: конвертация VMFault → SIGSEGV.
- **Sigaction-флаги игнорируются**: SA_RESTART, SA_NODEFER, SA_NOCLDWAIT
  и т.д. сохраняются, но не влияют на поведение. SA_SIGINFO всегда
  предполагается.
- **Sigaltstack не поддержан** (syscall 132 — ENOSYS): handler всегда
  выполняется на текущем стеке ребёнка.
- **Ре-селекция сигнала нет**: если handler установили на SIG_DFL между
  pending и доставкой — pending всё равно уйдёт в новый handler
  (проверка `handler <= 1` только на момент доставки).

## Ограничения времени/таймеров

- **TSC не откалиброван** (`_tsc_hz == 0`, 1 тик = 1 нс). PIT-калибровка
  требует port I/O, а ядро собрано без `CONFIG_IOPORT` — `in/outb` из
  userland даёт GPF (проверено: user exception 0xd на `in (%dx),%al`).
  Варианты решения: пересборка ядра с IOPort + bootinfo IOPort-caps,
  либо калибровка по известной частоте QEMU.
- Как следствие: **тайм-ауты dinit в wall-time неточны** (масштаб
  времени ~2–3× от реального в TCG; монотонность соблюдена).
- **it_interval не реализован** (периодические таймеры не перезаводятся
  автоматически; dasynq перезаводит сам через TIMER_ABSTIME — пока
  хватает).
- `timer_t` — индексы в таблице burmalda (не kernel timer id);
  `timer_getoverrun` (231→232) — ENOSYS.

## Ограничения планирования/event loop

- **pselect6 не блокирует**: возвращает готовность немедленно (busy
  loop). Корректно по семантике "ничего не готово", но CPU крутится
  впустую. Для реальной блокировки нужен pending-wakeup механизм
  (например, notification на EP).
- fd-готовность считается **только для pipe** (ramfs-файлы и console
  всегда "не готовы" на чтение — ramfs-файлы читаются мгновенно через
  read() без блокировки, так что приемлемо).
- **Приоритеты не используются**: все процессы — priority 0, seL4
  round-robin.

## Ограничения памяти/ресурсов

- **Реестр кадров одного процесса: 1400 страниц** (~5.6 МБ private
  памяти). Массив `ferrix_proc_t.reg` = 1400 × 24 байта × 8 процессов.
  dinit влезает, но большие сервисы упрутся.
- **munmap — no-op**: память возвращается только при смерти/execve
  процесса. Долгоживущие процессы с частыми mmap могут исчерпать окно
  `0x20000000–0x30000000` (256 МБ, страницы — untypeds).
- **brk/mmap окна общие для всех процессов по одному диапазону на
  процесс** — коллизий нет, но нет и ASLR/защиты.
- **CNode-пул**: 4096 слотов; каждый кадр стоит 2 слота (frame+alias).
  Пул с реюзом реализован (`ferrix_free_slot`), но пейджинг-структуры
  (PT/PD/PDPT) при execve/exit освобождаются только через unmap кадров,
  сами PT-объекты утекают (не критично до сотен restart'ов).

## Ограничения ФС (минимальный RAM-ФС реализован)

Динамический RAM-ФС в burmalda (`ramfs_init`, пул 256 КБ из bss — musl
malloc в root-задаче недоступен: mallocng требует mmap, которого в seL4
нет). Поддержано: `openat` c `O_CREAT` (в т.ч. относительные пути через
dirfd), `write` (аппенд с ростом буфера через пул), `read`, `unlink`
(томбстон), `getdents64`, `fstat/newfstatat`, `lseek`. Проверено e2e
self-test'ом сервиса (`ramfs: selftest PASS`).

Оставшиеся ограничения:

- **Пул без деаллокации**: удаление файла томбстоном не возвращает
  память (256 КБ достаточно для текущих сценариев; большие записи
  упрутся в ENOSPC).
- **Нет прав/владельцев**: mode в fstat фиктивный, права не проверяются.
- **O_TRUNC не реализован** (игнорируется), `rename/link/symlink` —
  ENOSYS; `readlink` — ENOSYS.
- **getdents64 ограничен 512-байтовым буфером** на вызов; один уровень
  вложенности на scan (нужен двухуровневый для глубоких директорий).
- **Девайсы упрощены**: write в /dev/console зеркалится в serial,
  write в /dev/null отбрасывается, read из них — пусто; это не
  настоящие chardev.
- Сидированные blob'и (`/sbin/dinit`, halt, idle) — read-only
  (указывают в rodata образа root-задачи).

## Ограничения процессов

- **Один поток на процесс** (нет clone с CLONE_THREAD, нет TLS-нового
  потока; `arch_prctl` только ARCH_SET_FS на весь процесс).
- **kill → pending, не немедленное прекращение**: SIGKILL не убивает
  compute-bound ребёнка мгновенно (доставка при следующем syscall);
  сигнал смерти ребёнка дожидается его собственного exit.
- **Таблица процессов 8 записей**; badge == POSIX pid, назначается
  последовательно (1..N), после исчерпания — fork возвращает ENOMEM.
- **Zombie-состояние**: если родитель умер раньше ребёнка, ребёнок-
  сирота не переподчиняется (ppid остаётся на умершего; waitid P_ALL
  сработает только для живых родителей).
- **execve только статических ET_EXEC** (без PT_INTERP/PT_DYNAMIC),
  бинарники — из встроенных blob'ов; RAM-ФС не может добавить новые.

## Статус: BusyBox + Chimera userland работают

Chimera Linux coreutils (grep/cat/uname/ls/df/du/wc/head/sed/...)
собраны из исходников (meson cross-build, 136 бинарников), ключевые
загружены через cpio-ramfs и работают из shell:

    fsh> uname -r
    6.1.0-ferrix
    fsh> cat /etc/dinit.d/boot
    type: internal
    depends-on: getty
    fsh> grep -F getty /etc/dinit.d/boot
    depends-on: getty

Stub-sysroot: tools/stub-sysroot (libacl, libxo, sys/queue.h,
linux/statx.h, sys/stat.h wrapper), cross-file tools/ferrix-cross.ini.
Патчи ferrixutils: statx-includes, libmp/bc/stdbuf disabled,
xo_finish/flush void-семантика.

## Shell (fsh)

BusyBox 1.36.1 (musl, static, ET_EXEC, ~165 КБ) собран, загружен через
cpio-ramfs и запускается: banner ash, prompt `#`, `echo`/`ls` работают
через fork+execve applet-алиасов (/bin/<applet> → busybox blob),
blocking read через serial-IRQ notification доставляет ввод по байтам.

## Shell (fsh)

- `/sbin/fsh` — freestanding интерактивный shell (raw syscalls, no libc):
  line-editing (backspace), built-ins `echo/ls/ps/help/exit`, запуск
  `/sbin/<cmd>` через fork+execve с блокирующим wait4 и печатью статуса.
- Держится как dinit-сервис `getty` (restart: yes): `exit` перезапускает.
- **Консольный ввод**: read(0) — неблокирующий poll debug-UART через
  kernel syscall `SysDebugTryGetChar` (новый, см. seL4/src/api/syscall.c,
  kernel/plat io.c; включён через syscall.xml). Блокирующего чтения нет —
  shell busy-poll'ит.
- **При piped-тестировании в начале сессии UART FIFO содержит 2–3
  мусорных байта** — первые символы первой команды теряются (фильтр
  не-printable в fsh их отбрасывает). При живом интерактивном вводе
  не воспроизводится.
- Signal delivery to shell-процессов работает (SIGCHLD → wait4 wake
  проверен в цикле fork/exec/exit/restart).

## zsh: работает

zsh 5.9 собран (musl static + ncurses 6.4, ET_EXEC, 1.6 МБ) и загружен
в RAM-FS через cpio вместе с terminfo. Запускается из fsh (`zsh`), ZLE
активен (промпт `# ferrix#`), команды выполняются через fork+execve
chimera-бинарников.

Причина прежнего зависания: elf_load не записывал out->entry —
res.entry содержал мусор стека, процесс стартовал на невалидном
адресе. Исправлено.

## VGA-консоль (работает)

- **VGA framebuffer консоль реализована и проверена в QEMU** (GRUB ISO
  multiboot1 + VBE 1024x768x32). Путь: GRUB VBE → ядро (VBE bootinfo
  chunk) → ferrix-init/src/vga.c (мап из device untyped) → burmalda
  vgaconsole (рендер 8x16, ANSI-lite) — зеркалит все console-пишеты
  (fd 1/2 и логи burmalda) во фреймбуфер; serial остаётся как есть.
- В QEMU через `-kernel` framebuffer нет (QEMU multiboot loader не
  ставит VBE режим) — только GRUB/ISO, что совпадает с hw-boot путём.
- grуб.cfg: multiboot1 + заголовок ядра запрашивает 1024x768x32;
  gfxterm-путь не понадобился.
- Нюанс device untyped: gap до fb съедается живыми untyped-caps
  (deleting сбрасывает free offset — см. vga.c).
- LP-мап требует отсутствия PT (DeleteFirst) — elf_root_map_large_frame.
- Косметика: ранние UART-байты дают "?" на строке 2; ширина строки
  лога burmalda обрезается по границе вывода.

## Новые syscalls (батч 2, проверено в QEMU)

- Реализованы: getcwd/chdir/fchdir (cwd-трекинг в bproc, наследуется
  fork'ом, сбрасывается exec'ом), rename/renameat2, mkdir/mkdirat,
  rmdir, chmod/fchmod (mode сохраняется в rfile, stat/statx отдают),
  readlink (/proc/self/exe → реальный путь бинарника, /proc/self/cwd),
  TCSETS персистентность. Относительные пути резолвятся через cwd
  (включая AT_FDCWD) в openat/stat/newfstatat/unlink/readlink.
- **PID reuse**: ferrix-init выдаёт минимальный свободный badge; burmalda
  сбрасывает bproc при reap (в т.ч. в отложенном пути wait4, который
  раньше не вызывал reap → слоты утекали, "proc table full" после ~6
  fork'ов). Теперь fork работает неограниченно долго.
- **Deferred poll(2) на stdin**: ash-совместимость — poll блокируется
  до прихода байта по serial-IRQ; односимвольный pushback общий с read.
- Статус busybox ash: стартует, команды fork+exec выполняются; cd/pwd
  работают через cwd-трекинг. Осталось: ash-промпт (writev) не виден,
  mkdir из ash — капризничает (needs ash integration pass: termios
  echo, job control отсутствуют).

## Прочее

zsh 5.9 собран (musl static + static ncurses 6.4, ET_EXEC, 1.6 МБ,
без PT_INTERP), загружен в RAM-FS через cpio вместе с terminfo
(xterm/linux). Однако exec zsh из fsh виснет: untypeds исчерпаны
("Insufficient memory 1*4096, 0 available" для всех записей).

Причины и решения (следующая сессия):
1. **CNode 2^17 (KernelRootCNodeSizeBits=17) — РЕГРЕССИЯ**: untypeds
   исчерпаны прямо на буте (все untypedList "0 available" при первом
   4K retype). Откат на 2^14 восстанавливает базовую работу, но слоты
   снова заканчиваются при zsh (каждый 4K retype из большого untyped
   создаёт промежуточные untypeds → CNode-слоты).
2. **Large pages (2 MiB) реализованы** в elf_loader (LP_SIZE,
   map_frame_fill_lp) — срабатывают для 2 MiB-выровненных сегментов ≥
   2 MiB (dinit: ~2 из 3 сегментов). Для zsh LOAD1 = 1.4 МБ < 2 MiB —
   не покрывается.
3. Нужен правильный подход: (а) CNode 2^17 + дебаг boot-time
   untyped-распределения; (б) libzsh — zsh как библиотека в root task
   без fork+exec (самый надёжный путь, но не POSIX).

## Прочее

- **KernelSkimWindow=OFF** (для захвата user RSP на syscall-входе,
  см. `seL4/src/arch/x86/64/traps.S`): ядро без KPTI-защиты (research
  build; Meltdown-уязвимость задокументирована предупреждением ядра).
- `CONFIG_IOPORT` отключён: userland не может делать port I/O
  (калибровка TSC через PIT невозможна).
- Per-syscall trace (`burmalda_report_syscall_context`) удалён. На serial
  остаются только event-логи (cpio/exit/kill) и `unhandled syscall nr=…`
  для действительно неподдержанных номеров — это диагностика, не trace.
- **Мусор в логе ядра**: `Insufficient memory` при переборе untypeds в
  `ferrix_retype` — benign (перебирает до подходящего), но засоряет
  serial.
- `epoll*`, `sendmsg/recvmsg`, `mremap`, `readlink`, `rename`,
  `fchown/stat*` расширенные, `sched_*`, `nanosleep` (musl использует
  clock_nanosleep → 230? — проверяется по мере запросов) и ~250 прочих
  номеров — ENOSYS.

## Новые подсистемы (эта итерация)

- **cpio-ramfs**: newc-архив из ramfs-src/ собирается tools/mkcpio.py,
  вшивается в образ, парсится burmalda → файлы пула (8 МБ), service
  файлы редактируемые. CNode расширен до 2^14 слотов (KernelRootCNodeSizeBits=14).
- **Blocking read**: read(0) без данных → deferred NO_REPLY; COM1 IRQ4
  через seL4_IRQControl_GetIOAPIC(0, pin4, edge/active-high) + bound
  notification на TCB burmalda; IRQ → Ack + посимвольное завершение
  отложенных read через WriteRegisters-resume.
- **termios/winsize**: ioctl TCGETS (каноничный терминиос), TCSETS игнорируется,
  TIOCGWINSZ 25x80; isatty(console) = true.
- **nanosleep/clock_nanosleep**: deferred таймер (один спящий), resume по экспирации.
- **poll**: readiness для pipe fds (консоль через EAGAIN-path).
- **Сисколлы добавлены**: poll(7), stat(4), geteuid/getegid, nanosleep(35),
  clock_nanosleep(230), getpgid(121) (dinit запрашивает pgid перед kill_pg;
  каждый процесс считается лидером своей группы). Итого ~56 syscall
  реализовано.

## Что проверено и работает (статус)

- Загрузка dinit (статический musl+libstdc++ ET_EXEC) в собственный
  VSpace, полный musl-стартап (TLS через ARCH_SET_FS, brk/mmap heap).
- RAM-ФС (динамический): boot-сервис `type: internal`, depends-on →
  getty `type: process, command: /bin/fsh`; e2e self-test
  create/write/read/unlink проходит в каждом жизненном цикле.
- fork (копия VSpace через alias-cap'ы) → execve (свежий PML4) →
  работа сервиса → exit → SIGCHLD → dasynq waitid-реап → restart
  по таймеру → повторный fork. ≥5 жизненных циклов без деградации.
- pselect6 с реальной pipe-готовностью (dasynq interrupt-канал
  функционален).
- **Интерактивный shell**: сессия `help` / `ls /sbin` / `echo` /
  fork+exec сервисов с печатанием exit-статуса — чисто в QEMU
  (ввод через debug UART).
- **Финальная верификация после getpgid**: fsh → `ash` (баннер
  BusyBox 1.36.1), `/bin/uname` → `Linux ferrix 6.1.0-ferrix Ferrix`,
  `/bin/cat /etc/dinit.d/boot` → `type: internal`. В логе QEMU нет
  `unhandled syscall`/ENOSYS и нет per-syscall trace.
