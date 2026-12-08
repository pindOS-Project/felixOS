# ISSUES — Ferrix POSIX personality (burmalda + ferrix-init)

Состояние на 2026-12-04: dinit работает как сервис-менеджер на seL4/Ferrix
(загрузка сервис-файлов из RAM-ФС, зависимости, fork/execve, SIGCHLD, reap,
restart-таймеры, живой event loop). Загрузка работает и на BIOS/CSM, и на
UEFI; есть VGA-консоль и ввод с PS/2 **и** USB-клавиатуры.

Ниже — актуальные ограничения и незакрытые подсистемы. Устаревшие пункты
из предыдущих ревизий вынесены в раздел «Закрыто».

---

## ОТКРЫТО: xHCI не работает на реальном железе

**Статус: не закрыто.** В QEMU (`qemu-xhci` + `usb-kbd`, BIOS и UEFI)
клавиатура работает полностью. На целевой машине — нет. Причина не
подтверждена: последний отчёт («оно не работает») пришёл без лога, а
именно лог и есть единственный источник данных.

**Железо**

| | |
|---|---|
| Плата / чипсет | Intel B560 |
| CPU | i5-11400F |
| xHCI | `8086:43ed`, PCI `0:20.0`, BAR0 `0x4012100000` |
| Прошивка | UEFI + CSM, Secure Boot выключен |
| Клавиатура | Aula F75, `258A:010C`, USB 2.0 Full-speed |
| PS/2 | нет порта |
| COM | нет вывода (диагностика дублируется на VGA) |
| Видео | NVIDIA GTX 950 |

**Что видно в логах с железа (по возрастанию глубины)**

1. `xhci: enable slot failed cc=4294967295` — `cc` = `-1`, то есть таймаут
   ожидания Command Completion Event, а не код ошибки от контроллера.
2. `xhci: crcr readback mismatch, got 0x0000000000000000 want 0x0000000000231001`
   — CRCR читается нулём сразу после записи.
3. `xhci: no working operational register layout` — после перебора
   раскладок.
4. Probe показал: `[0x30]` (DCBAAP) и `[0x38]` (CONFIG) **принимают**
   запись и читаются обратно корректно (`0x30` маскирует младшие 6 бит,
   `0x38` — биты 7:0), `0x10/0x20/0x28` читаются нулём (это reserved —
   правильно). Не работает **только** `0x18` (CRCR).
5. Capability-регистры читаются нормально: `caplen=128`, `[0]=0x12000080`
   (xHCI 1.20), `[4]=0x16000840` (64 слота, 22 порта).

**Найденные и исправленные причины (по журналу)**

- Раскладка операционных регистров: `0x18/0x30/0x38`. Проверено по
  `struct xhci_op_regs` в Linux `drivers/usb/host/xhci.h` и подтверждено
  probe-ом. Промежуточная «правка» на `0x10/0x18/0x20` была регрессией:
  она записывала DCBAA в CRCR.
- Раскладка Event TRB (CC в `dword3[31:24]` для 1.0 против `dword2` для
  0.95) — определяется bootstrap-ом по No-Op на слоте 0.
- Slot Type в Enable Slot — `dword3[4:0]`, не `dword1[15:8]`.
- Port Status Change Event не подтверждались → очередь событий забивалась
  одинаковыми событиями, и все завершения останавливались.
- Link TRB командного кольца без cycle-бита → кольцо ломалось на первом
  обороте.
- Scratchpad-буферы не выделялись вообще: `Max Scratchpad Buffers` лежит в
  HCSPARAMS2 (`0x08`, биты 25:21 и 31:27). При N > 0 контроллер берёт
  адрес массива из DCBAA[0] и без него не завершает ни одной команды.
- `probe_op_space()` писал маркеры в DCBAAP/CONFIG и обнулял их, то есть
  ломал состояние, которое диагностировал.

**Почему лог выглядел невозможным — рабочая версия**

В сборке, перебиравшей фантомную раскладку `0x10/0x18/0x20`, значение
DCBAA попало в `0x18`, то есть в CRCR. Контроллер стартовал с мусорным
указателем на командное кольцо, словил **Host System Error** и после этого
молча игнорирует любую запись в CRCR — при том что DCBAAP и CONFIG
продолжают принимать запись. Это объясняет пункт 2 и пункт 4 выше без
предположений об экзотическом поведении железа. Проверяемо: строка
`xhci: hc before ... hse=1` в свежем логе.

**Что делать дальше**

1. Прошить `ferrix-hw.iso` и снять лог с VGA. Смотреть три строки:
   `hcs2=... scratchpads=N`, `crcr try ... STUCK|dropped`,
   `hc running ... crr=?`.
2. Если `crcr try` даёт `STUCK` и `crr=1` — кольцо живо, проблема дальше
   по перечислению, регистры больше не при чём.
3. Если `dropped` трижды подряд — CRCR недоступен, и вопрос переходит к
   прошивке: попробовать выключить **Legacy USB Support** и **CSM**
   (грузиться в чистом UEFI). При включённом legacy-режиме прошивка держит
   xHCI под SMI и может оставлять часть операционных регистров
   незаписываемыми.
4. Драйвер умеет восстанавливаться: при неудаче программирования CRCR
   делается полный `HCRST` и повтор.

**Ограничение по времени**: вся инициализация USB ограничена 12 с
(`_usb_deadline`), чтобы неудача не мешала старту userspace. Если
контроллер не отвечает, загрузка продолжается без клавиатуры и печатает
`xhci: ===== USB init FAILED, booting without keyboard =====`.

---

## Закрыто с прошлой ревизии

| Было | Стало |
|---|---|
| `KernelRootCNodeSizeBits=17` — «регрессия, untypeds исчерпаны на буте» | Не подтвердилось. При 2^17 на буте `empty slots 0x1eabe` (~125 тыс.), `Insufficient memory` в логах нет. |
| CNode-пул 4096 слотов | `2^17`. |
| Реестр кадров процесса 1400 | `FERRIX_MAX_CHILD_FRAMES = 2048`. |
| RAM-ФС пул 256 КБ | `RAMFS_POOL_SIZE = 8 * 1024 * 1024`. |
| `rename` — ENOSYS | Реализованы `rename` / `renameat2`. |
| `sigaltstack` (132) — ENOSYS | Stub возвращает 0 (функционально по-прежнему пустой — см. ниже). |
| «Блокирующего чтения нет, shell busy-poll'ит» | Устарело: deferred read через `BURMALDA_NO_REPLY` + IRQ-уведомление работает. |
| «Мусор `Insufficient memory` в serial» | В текущих логах 0 вхождений. |
| «Ранние UART-байты дают `?` на строке 2» | Исправлено: NUL пропускается в `vgaconsole.c`. |
| VGA только через multiboot1/VBE | Работает и UEFI → multiboot2 → GOP 1024×768×32. |
| zsh падает от нехватки untypeds | Причина устранена, но zsh всё равно не стартует (см. «zsh» ниже). |

---

## Ограничения сигналов

- **Доставка только в syscall-границах.** Сигнал подменяет контекст потока
  в точке UnknownSyscall-fault (`burmalda_deliver_signal`). Compute-bound
  поток, не делающий syscalls, недоставабелен. Для однопоточного dinit
  достаточно, но это не прерывание по-настоящему.
- Вложенные signal-контексты: стек из 4 кадров (`sig_frames`) вместо
  одного `saved_mrs`; `rt_sigreturn` снимает верхний кадр.
- VMFault теперь вызывает `SIGSEGV` через `burmalda_raise_signal` (раньше
  только логировался). UserException/SIGFPE/SIGILL ещё не маппятся.
- Учитываются `SA_NODEFER`, `SA_ONSTACK`, `SA_RESETHAND`; `sa_mask`
  объединяется с маской во время handler'а. SA_SIGINFO по-прежнему
  предполагается всегда.
- `sigaltstack` реализован: читает/возвращает `ss_sp`, `ss_size`, `ss_flags`;
  при `SA_ONSTACK` handler получает стек на вершине altstack.
- Pending-сигнал перевыбирается в момент доставки: SIG_DFL/SIG_IGN больше
  не уходят в старый handler.
- Осталось: доставка только на syscall-границах;compute-bound поток
  не прерывается. SA_NOCLDWAIT не влияет на wait4.

## Ограничения времени/таймеров

- **TSC калибруется ядром и пробрасывается в burmalda** (см. шаг 1).
  Раньше `_tsc_hz == 0` и 1 тик = 1 нс. Ядро
  само считает частоту в `tsc_init()` (PIT-fallback, для Rocket Lake именно
  он) и кладёт её в bootinfo, но `burmalda_set_tsc_hz()` **не вызывается
  нигде** — данных до пользователя не доходит.
- Port I/O из userland теперь возможен через `seL4_X86_IOPortControl_Issue`
  (используется PCI/xHCI-драйвером), так что прежняя формулировка про
  «CONFIG_IOPORT и GPF на `in`» устарела. Осталось пробросить частоту.
- Как следствие: **тайм-ауты dinit в wall-time неточны** (TCG: масштаб ~2–3×;
  монотонность соблюдена).
- **it_interval не реализован** (периодические таймеры не перезаводятся;
  dasynq перезаводит сам через TIMER_ABSTIME).
- `timer_t` — индексы в таблице burmalda; `timer_getoverrun` — ENOSYS.

## Ограничения планирования/event loop

- **pselect6 не блокирует**: возвращает готовность немедленно (busy loop).
  Попытка defer-логики показала, что у burmalda нет timer-уведомления на
  `Recv`, поэтому вызов с timeout никогда не просыпался (`sleep 1/2`
  зависал); defer отключён, чтобы не ломать `sleep`. Требуется отдельный
  timer IRQ/notification.
  Семантически «ничего не готово» корректно, но CPU крутится впустую.
- fd-готовность считается **только для pipe**; ramfs-файлы и console всегда
  «не готовы» на чтение (ramfs читается мгновенно, так что приемлемо).
- **Приоритеты не используются**: все процессы priority 0, seL4 round-robin.

## Ограничения памяти/ресурсов

- **Реестр кадров процесса: 2048 страниц** (~8 МБ private памяти на процесс,
  `ferrix_proc_t.reg`). Большие сервисы всё равно упрутся.
- **munmap реально освобождает страницы** (`elf_unmap_pages` снимает
  mapping, освобождает garbage frame/alias и убирает записи из registry).
  Раньше был no-op: память
  возвращается только при смерти/execve. Долгоживущие процессы с частыми
  mmap могут исчерпать окно `0x20000000–0x30000000` (256 МБ).
- **brk/mmap — один диапазон на процесс**, без ASLR/защиты.
- Пейджинг-структуры (PT/PD/PDPT) при execve/exit освобождаются только
  через unmap кадров; сами PT-объекты утекают (не критично до сотен restart).

## Ограничения ФС

Динамический RAM-ФС в burmalda: пул **8 МБ в bss** (musl malloc в root-задаче
недоступен: mallocng требует mmap). Поддержаны `openat` с `O_CREAT`,
относительные пути через dirfd, `write` (аппенд), `read`, `unlink`
(томбстон), `getdents64`, `fstat/newfstatat`, `lseek`, `rename/renameat2`,
`mkdir/rmdir`, `chmod`, `readlink` для `/proc/self/{exe,cwd}`.

- **Пул без деаллокации**: `unlink` — томбстон, память не возвращается.
- **Нет прав/владельцев**: mode в fstat фиктивный, права не проверяются.
- **O_TRUNC игнорируется**; `link`/`symlink` — ENOSYS.
- **getdents64 ограничен 512-байтовым буфером** на вызов; один уровень
  вложенности на scan.
- **Девайсы упрощены**: `/dev/console` зеркалится в serial, `/dev/null`
  отбрасывает запись; это не настоящие chardev.
- Сидированные blob'и (`/sbin/dinit`, halt, idle) — read-only.

## Ограничения процессов

- **Один поток на процесс** (нет `CLONE_THREAD`; `arch_prctl` только
  `ARCH_SET_FS` на весь процесс).
- **kill → pending**, не немедленное прекращение; SIGKILL не убивает
  compute-bound ребёнка до следующего syscall.
- **Таблица процессов: 8 записей**; PID переиспользуются (минимальный
  свободный badge), reap сбрасывает запись — утечки слотов больше нет.
- **Сироты не переподчиняются**: если родитель умер, ppid остаётся на нём;
  `waitid P_ALL` сработает только для живых родителей.
- **execve только статических ET_EXEC** без PT_INTERP/PT_DYNAMIC.

## Загрузка и консоль

### BIOS/CSM и UEFI

Гибридный ISO (`tools/mkiso.sh`, `grub-mkrescue`) содержит оба El Torito
образа. `hw-boot/boot/grub/grub.cfg` — единственный источник правды,
ветвится по `$grub_platform`:

- **BIOS**: только `insmod vbe` + multiboot1. `insmod all_video` здесь
  **нельзя** — он тянет `video_bochs`, который ставит режим мимо VBE и
  оставляет `vbe_mode` пустым, из-за чего ядро не получает framebuffer.
- **UEFI**: `insmod all_video` (efi_gop) + multiboot2. В заголовке ядра
  добавлен тег type 5 с запросом 1024×768×32 — без него GRUB в EFI
  завершается `no suitable video mode found`.

Проверено в QEMU: BIOS → `Got VBE info in multiboot`, UEFI → `Got
framebuffer info in multiboot2 ... 1024x768@32 type=1`. Оба пути доходят
до `vga: console ready 1024x768x32`.

- **KernelSkimWindow=OFF** осознанно: патч `traps.S` снимает user RSP только
  в non-SKIM режиме. Иначе root-таск вешается на первом же DebugPutChar.
  Ядро без KPTI (Meltdown-уязвимость документирована предупреждением).
- **KernelIOMMU=OFF**: с `CONFIG_IOMMU=1` и DMAR от прошивки seL4 включает
  VT-d, и DMA xHCI блокируется без IOSpace-прав. Когда будут настроены
  IOASID/IOPT настроены: `ferrix-init/src/iommu.c` создаёт IOSpace из
  `seL4_CapIOSpace` (cap data domainID=1 + BDF), строит нужное число
  уровней IOPT адаптивно и identity-map'ит каждую DMA-страницу xHCI
  отдельным frame-cap'ом. `KernelIOMMU=ON` для железных сборок; QEMU
  без VT-d работает через stub-режим. Проверено: `patches/test_iommu.sh`
  с `-device intel-iommu` — IOSpace создан, DMA замаплен, USB-ввод
  `uname -a` работает.
- Per-syscall trace удалён; остаются только event-логи и
  `unhandled syscall nr=…`.

### Клавиатура

- **PS/2**: i8042 в ядре (`io.c`), `SysDebugTryGetScancode`, декодер
  set 1 в burmalda с FIFO и стрелками; IRQ1 через IOAPIC.
- **USB (xHCI + HID boot)**: `ferrix-init/src/{devmap,pci,xhci}.c`.
  PCI через `seL4_X86_IOPortControl_Issue`, BAR0 в MMIO-окно, DMA-страницы
  с paddr через `seL4_X86_Page_GetAddress`, DCBAA/кольца/ERST, полный цикл
  перечисления до HID boot keyboard. `burmalda` получает символы через
  слабый хук `ferrix_usb_trygetchar()` в `console_char_avail()`.
  MSI/MSI-X привязан к общему notification burmalda: `GetMSI` → IRQ index 0
  (вектор 0x30), `IMAN.IE=1`, IRQ handler ack в обоих циклах приёма. QEMU
  xHCI имеет только MSI-X (cap 0x11, таблица в BAR0@0x3000), legacy MSI
  тоже поддерживается. Триггер IRQ подтверждён временным маркером в
  burmalda (3 прерывания за тест), после проверки маркер убран.
  Перечисление перебирает **все** root-порты: устройство без HID boot
  keyboard (мышь, флешка) на первом порту больше не скрывает клавиатуру
  на следующем (`patches/test_usb_multi.py`: мышь на port=1, клавиатура
  на port=2 → `echo ok` выполняется). Также перебираются все найденные
  xHCI-контроллеры, а не только первый. Диагностика xHCI дублируется на
  VGA-консоль, потому что на целевом ПК нет COM-порта.
  На реальном железе (8086:43ed, BAR0 `0x4012100000`) все MMIO-регистры
  читались как `0xffffffff` и HCSPARAMS1/HCCPARAMS1 были фиктивными.
  Причина: `ferrix_devmap()` мапил device-MMIO write-back; в QEMU это
  незаметно, но на Intel cache attributes respectятся. Теперь MMIO мапится
  с `seL4_X86_Uncacheable`, а PCI COMMAND получает Memory Space + Bus Master
  и сбрасывает Interrupt Disable перед включением MSI/MSI-X. Hex-диагностика
  тоже продублирована на VGA.
  По образцу Linux `xhci-pci.c` / `hcd-pci.c` / `xhci.c` и seL4 microkit
  xHCI driver (`sel4-cap/sel4-xhci`, NetBSD-derived, arm64) добавлено:
  перевод функции в D0 через PMCSR, отказ от reset если `USBSTS == ~0`,
  ожидание `HCH` перед reset, 1 мс задержка после `HCRST` для Intel,
  таймауты на TSC вместо коротких spin-циклов, 500 мс на port reset.
  Final root cause was reproduced in VirtualBox: the framebuffer and xHCI
  BAR0 live in the same device untyped. VGA mapped its pages directly and
  did not advance the shared devmap cursor, so xHCI BAR0 `0xe1010000` was
  mapped to physical `0xe2010000` and every MMIO read returned `0xffffffff`.
  Fixed by routing VGA through `ferrix_devmap()` and making `skip_gap()`
  alignment-aware (never choose a chunk larger than the remaining gap).
  Also fixed 32-bit BAR sizing: the old code wrote the next BAR too, so
  VirtualBox's 8086:1e31 reported size=0.
  Добавлен режим сборки `./tools/build.sh --vbox`: PCID off, huge pages off,
  XSAVE 832 bytes, IOMMU off. Проверено в VirtualBox 7.2: xHCI 8086:1e31
  инициализируется, `echo k` и `uname -a` выполняются через USB-клавиатуру.
  На реальном железе IOMMU afterwards works (levels=4, all IOPT err=0).
  Next failure was `Enable Slot` timeout on a SuperSpeed port (speed=4):
  xHCI requires dword1[15:8] Slot Type = 1 for USB3.  QEMU/VirtualBox
  keyboards were USB2 so slot type 0 worked there.  Fixed by deriving the
  slot type from the reset port speed.  Even with that fix the Intel port
  reported `PORTSC=0x20280` right after PRC (CCS=0, PED=0): the SuperSpeed
  link was still retraining.  `port_reset()` now waits up to 1 s for
  CCS+PED before returning, so Enable Slot is not issued to a disconnected
  port.
  Следующий тест на железе дал тот же лог: `speed=4 portsc=0x20280`, затем
  `enable slot failed cc=4294967295` (наш `-1` = таймаут). `PORTSC=0x20280`
  означает `CSC=1`, `PP=1`, `PLS=Disabled`, `CCS=0/PED=0` — порт был
  подключён только мимолётно во время reset. Дополнительно:
  - Старые циклы ожидания (`400000 × pause`) на TCG хватали событие, но
    на реальном xHC после port reset Enable Slot может занимать сотни мс.
    `cmd_run()` / `xfer_wait_ep()` теперь ждут **2 с по TSC** из bootinfo.
  - `port_reset()` переписан по образцу Linux: сначала аккуратно
    гасятся RW1CS-биты и снимается PR, затем PR выставляется заново,
    ждём снятия PR/PRC (1.5 с), потом CCS+PED **и** `PLS=U0` для USB3
    (2 с). Скорость берётся из финального PORTSC, а не из раннего PRC.
  - Slot Type описывает **устройство**, а не root-порт: USB2-клавиатура
    за SuperSpeed-хабом всё равно требует type 0. Теперь пробуется
    `speed >= 4 ? 1 : 0`, а при отказе/таймауте — второй вариант.
  - Найден и исправлен переполнение: `ep0_mps_for()` возвращал `uint8_t`,
    поэтому 512 (SuperSpeed EP0 MPS) превращалось в 0; `_ep0_mps` и
    функция теперь `uint16_t`.
  - При таймауте команды в лог пишутся `USBSTS/USBCMD/CRCR/ERSTSZ/ERDP/
    IMAN` и первые 8 TRB event ring — чтобы следующий железный тест
    сразу показал, дошла ли команда до контроллера.
  Регрессия в QEMU (`test_usb.sh`, BIOS): `uname -a`, `echo Hello`,
  `echo 123!`, shift — всё проходит.
  Следующий железный тест подтвердил диагноз:
  `before reset portsc=0x12b1` (speed=4, PR уже поднят), `reset done
  portsc=0x201203 speed=4` (CCS+PED, PRC), затем `ready portsc=0x20280`
  (`CSC=1`, `PLS=Disabled`, CCS=0/PED=0). То есть SS-линк на порту 19
  сразу после reset ушёл в Disabled — типичный USB2-девайс на
  SuperSpeed-компаньоне. Настоящая клавиатура появляется на спаренном
  USB2-порту позже. Добавлено:
  - полная карта всех PORTSC в лог на первом проходе;
  - 4 прохода по всем портам с паузой 500 мс между ними, причём в
    каждом проходе сначала опрашиваются USB2/неизвестные порты (speed<4),
    потом SuperSpeed;
  - если для SS-порта линк ушёл в `PLS=Disabled`, ждать U0 не 2 с, а
    50 мс, и сразу переходить к поиску USB2-компаньона.
  Третий тест показал, что компаньон действительно появляется: порт 3
  (`0x206e1`, speed=1, `PLS=Polling`) через 500 мс после неудачного reset
  порта 19. После reset порта 3 было `0x200e03 speed=3` (CCS+PED, U0),
  но затем порт снова ушёл в `0x6e1 speed=1 PLS=Polling` и PED=0.
  **Настоящая причина найдена**: `PED` (bit 1 PORTSC) — RW1CS, запись
  `1` в него **выключает** порт (см. `XHCI_PORT_RW1CS` в Linux
  `xhci-hub.c`). Наш `port_ack_changes()` после подтверждения PRC
  писал весь прочитанный PORTSC обратно, то есть с `PED=1`, и сам
  сбрасывал только что включённый порт. Теперь запись строится по
  маскам Linux: сохраняем RO (`CCS`, speed, `PP`, link state) и RWS,
  пишем 1 только в биты изменений 17..23, а `PED`/`PR` пишем как 0
  (для RW1CS/RW1S запись 0 ни на что не влияет). Дополнительно:
  до 3 попыток reset на порт по образцу `hub_port_reset()`, таймауты
  1 с/1.5 с, логирование первых 12 выборок PORTSC.
  После ретеста на железе пользователь сообщил, что `fsh` по-прежнему
  не появляется, а в лог постоянно сыплются xHCI-повторы. Причина —
  слишком долгая инициализация: 4 прохода × 3 attempts × таймауты
  удерживали `ferrix-init` в USB-драйвере, и userspace не стартовал.
  Добавлен **жёсткий лимит 12 с на весь USB bring-up** (`_usb_deadline`),
  общий для `cmd_run`/`xfer_wait_ep`/`port_reset` и цикла сканирования;
  по истечении печатается `init deadline reached, starting without USB`
  и управление уходит в burmalda (PS/2 остаётся запасным вводом).
  В начало лога добавлен тег сборки `xhci: built <date> <time>`, чтобы
  по логу можно было проверить, что загружен именно свежий ISO.
  Дополнительный аудит драйвера нашёл ещё несколько проблем:
  - **утечка слотов**: при падении `enumerate_port()` после Enable Slot
    слот не освобождался; несколько неудачных портов исчерпывали все 64
    слота. Теперь на `fail:` отправляется Disable Slot;
  - **PR мог ещё быть 1 при защёлкнувшемся PRC** — добавлено ожидание
    снятия PR (200 мс) перед ожиданием PED;
  - **HID-клавиатура с `bInterfaceProtocol=0`** (частый случай у gaming-
    клавиатур до SET_PROTOCOL) не находилась. Теперь сначала ищется
    protocol 1, затем fallback на protocol 0; consumer-control interface
    с protocol 0 при наличии нормальной клавиатуры не выбирается;
  - **один неудачный control transfer** (NAK при старте устройства)
    убивал весь порт. `get_descriptor()` повторяет запрос до 3 раз;
  - в лог добавлены `bcdUSB`, device class, `cfg total/ifaces` и список
    интерфейсов (cls/sub/proto) — по следующему железному логу будет
    видно, на каком именно дескрипторе всё останавливается;
  - **скорость после reset нестабильна**: Aula F75 на порту 3 сначала
    показывает `speed=3` (High), затем откатывается на `speed=1` (Full).
    Драйвер возвращался на первом `PED=1`, брал speed=3 и MPS=64, после
    чего Address Device падал, слот отключался и клавиатура гасла.
    Теперь после появления PED ждём 100 мс, перечитываем PORTSC и
    используем **финальную** скорость; если порт «прыгнул» — попытка
    reset повторяется.
  - **глобальный дедлайн 12 с мог обрывать уже начатое перечисление**:
    после успешного reset порта все `cmd_run`/`xfer_wait_ep` мгновенно
    упирались в истёкший `_usb_deadline`. Теперь готовый порт продлевает
    дедлайн на 15 с, чтобы descriptor/HID-этапы всегда успевали.
  - **неправильный первый GET_DESCRIPTOR**: драйвер сразу читал 18 байт
    device descriptor, хотя EP0 ещё настроен на MPS=8 (bMaxPacketSize0
    неизвестен). Для Full-speed устройства с MPS 16/32/64 это переполняет
    пакет и transfer падает — устройство так и не получает адрес.
    Теперь сначала читаются 8 байт, из них берётся bMaxPacketSize0,
    при необходимости делается Evaluate Context, и только потом
    читается полный дескриптор. `VirtualBox list usbhost` подтвердил:
    `258A:010C Gaming Keyboard`, USB version/speed **2/Full** — то есть
    Aula F75 действительно Full-speed, и этот путь для неё критичен.
  Регрессии: `test_usb.sh` (BIOS) и `test_usb_multi.py` (мышь на port=1,
  клавиатура на port=2) — обе PASS.
  Осталось: внешние хабы, hotplug, только boot-protocol раскладка US.

**ROOT CAUSE (железо): раскладка регистров xHCI как у QEMU.** Драйвер
писал `CRCR/DCBAAP/CONFIG` по смещениям `0x18/0x30/0x38`. Это раскладка
черновика 0.95, которую реализует QEMU; в спецификации 1.0 и на всех
реальных контроллерах Intel/AMD они лежат по `0x10/0x18/0x20`. На железе
из этого следовало: `wr64(DCBAAP)` попадал в `CRCR`, `wr64(CRCR)` -- в
`DCBAAP`, `wr32(CONFIG)` -- в reserved. Итог: `MaxSlotsEn = 0`, командное
кольцо не запрограммировано (`crcr=0x8` -- только бит CRR, указатель 0),
контроллер читал TRB с физического адреса 0, отдавал Command Completion с
CC=0 (Invalid) и останавливался (`usbsts=0x15` -> HCH=1, `usbcmd=0x4` ->
RS=0). Поэтому `Enable Slot` не завершался никогда, сколько бы портов и
пассов ни перебиралось.

Исправлено: раскладка больше не угадывается по одному регистру. Драйвер
пробует её целиком -- `try_layout(1.0)`, затем `try_layout(0.95)` -- и
принимает ту, после которой чтение `CRCR` возвращает наше командное
кольцо (с поллингом до ~5 мс, потому что одиночное чтение может обогнать
posted write). Если не подошла ни одна, печатается `probe_op_space()`:
дамп `0x10/0x18/0x20/0x28/0x30/0x38` до и после записи маркера, то есть
видно, какие смещения вообще доступны на запись.

**ИСПРАВЛЕНИЕ: раскладка 0x18/0x30/0x38 была верной изначально.**
`struct xhci_op_regs` из `drivers/usb/host/xhci.h` (Linux) расставляет
регистры так: `0x00 USBCMD`, `0x04 USBSTS`, `0x08 PAGESIZE`,
`0x14 DNCTRL`, `0x18 CRCR`, `0x30 DCBAAP`, `0x38 CONFIG`, `0x400 PORTSC`.
64-битные регистры стоят на 8-байтных границах, отсюда дыры `0x0C..0x13`
и `0x20..0x2F`. То есть QEMU реализует именно спецификацию, а
"спецификационные" `0x10/0x18/0x20`, которые я туда вписал, были
ошибочны -- это была регрессия, а не фикс. Фантомные кандидаты раскладки
убраны, осталась одна правильная.

**Почему не принимается `CRCR`.** Спецификация 5.4.5: `CRCR` нельзя
изменять, пока командное кольцо запущено (`CRR=1`). Прошивка может
оставить кольцо запущенным, и тогда все наши записи молча отбрасываются
-- ровно то, что видно на B560: `DCBAAP` и `CONFIG` пишутся, а `CRCR`
читается так, будто ничего не было. Добавлен `stop_command_ring()`:
если `CRR=1`, пишем `CS` (Command Stop, бит 1) с сохранением указателя,
ждём сброса `CRR`, и только потом ставим свой указатель с `RCS=1`.

Заодно: `Link TRB` командного кольца теперь инициализируется с битом
цикла (`_cmd_cycle=1`), иначе кольцо ломается на первом же обороте;
`dump_op_map()` и `crcr_report()` печатают состояние до и после
программирования, с расшифровкой `RCS/CS/CA/CRR/ptr`.

**Что показал `probe_op_space()` на 8086:43ed.** Запись маркера:
`0x30` читается как `0x5a5a0000` (маскируются младшие 6 бит) -- это
`DCBAAP`; `0x38` читается как `0x38` (сохраняются только биты 7:0) --
это `CONFIG`; `0x10/0x18/0x20/0x28` читаются нулём, записи отбрасываются.
Дамп до записи подтверждает: `[0x30]=dcbaa`, `[0x38]=0x40` (наш
`MaxSlotsEn`). То есть на этом контроллере `DCBAAP`/`CONFIG` стоят по
`0x30/0x38`, а не по спецификационным `0x18/0x20`. Неизвестным остаётся
только `CRCR`: его чтение даёт 0 и по `0x10`, и по `0x18`.

Вывод: на этом чипе чтение регистра ничего не доказывает. Проверка
раскладки теперь запускает реальную команду `No-Op` и требует
`CC=success`. Перебираются три кандидата: `0x10/0x18/0x20`,
`0x18/0x30/0x38`, `0x10/0x30/0x38`. Та же самая No-Op определяет и
раскладку событий (CC=1 в `dword3` -- 1.0, CC=1 в `dword2` -- 0.95),
потому что `cmd_run` не может прочитать CC до того, как это известно
(именно поэтому первая попытка дала `noop=0` при успешной команде).
`cmd_run` разделён на `cmd_wait_event` (возвращает сырое событие) и
тонкую обёртку, декодирующую CC.

**Второй кандидат в корень: 64-битные записи.** `wr64()` писал регистр
двумя 32-битными записями (lo, потом hi). По спецификации это законно, но
часть контроллеров защёлкивает половины независимо, и вторая запись
обнуляет первую -- регистр остаётся нулём. Ровно это и наблюдалось на
железе: `wr64(CRCR, ring|1)` -> чтение даёт `0x0`. Теперь `wr64` делает
одну 64-битную запись (все 64-битные регистры xHCI выровнены на 8),
`rd64` -- одно 64-битное чтение.

**Там же: раскладка полей event TRB.** По спецификации 1.0 completion
code лежит в `dword3[31:24]`, slot id -- в `dword3[23:16]`; в черновике
0.95 (QEMU) CC лежит в `dword2[31:24]`, а slot id -- в `dword3[31:24]`.
Старый код всегда читал CC из `dword2`, где QEMU выдаёт константу
`0x01000000`, то есть **любая команда считалась успешной** независимо от
реального результата, а slot id читался как CC (работало только потому,
что первый слот и есть 1). Теперь раскладка определяется bootstrap-ом:
No-Op всегда завершается на слоте 0 с CC=success, поэтому при `cc != 1`
драйвер переключает раскладку и повторяет; в лог печатается
`xhci: event layout ...`.

**Там же: Slot Type в Enable Slot.** Тип слота (`dword3[4:0]`) писался в
`dword1[15:8]`, то есть в reserved-биты -- строгий контроллер отвечает на
такой TRB `Invalid`. Перенесено в `dword3`.

**Там же: Port Status Change Event не подтверждались.** Событие
переставляется контроллером, пока не сброшены change-биты порта. В логе с
железа их накопилось 6 одинаковых для порта 1. Добавлен `ack_port_event()`
(порт из `dword2[31:24]`), вызывается при дренаже и в обоих циклах
ожидания.

**Там же: probe_op_space() ломал то, что диагностировал.** Диагностика
писала маркеры `0x5a5a00xx` прямо в DCBAAP и CONFIG и обнуляла их после
проверки. В результате контроллер оставался с нулевым DCBAA и нулевым
MaxSlotsEn, и следующая попытка падала уже по другой причине. Хуже того,
в сборке, перебиравшей «фантомную» раскладку `0x10/0x18/0x20`, значение
DCBAA попало в CRCR (`0x18`) — контроллер запустился с мусорным указателем
на командное кольцо, словил Host System Error и с тех пор молча игнорировал
**любую** запись в CRCR. Отсюда и «crcr readback=0x0» в логе с железа при
живых DCBAAP/CONFIG. Диагностика переписана в read-only дамп `0x00..0x3C`.

**Там же: scratchpad-буферы не выделялись вообще.** HCSPARAMS2 (cap offset
`0x08`) в битах 25:21 и 31:27 даёт Max Scratchpad Buffers (сверено с
`HCS_MAX_SP_HI`/`HCS_MAX_SP_LO` в Linux `drivers/usb/host/xhci-caps.h`).
Если контроллер заявляет N > 0, он берёт адрес массива из **DCBAA[0]** и без
него не завершает ни одну команду — все команды просто уходят в таймаут без
объяснений. Драйвер это поле не читал. Теперь читает, выделяет массив +
N страниц и кладёт адрес в DCBAA[0]; в лог печатается
`xhci: hcs2=... scratchpads=N`.

**Там же: CRCR программируется с проверкой и восстановлением.** Вместо
одной записи и сравнения readback — три попытки (один 64-битный store с
RCS, пара 32-битных store, снова 64-битный), перед каждой сбрасывается
залипший HSE (RW1C), после каждой печатается `crcr try ... STUCK/dropped`.
Если не встало ни разу — полный `HCRST` и повтор, потому что после Host
System Error CRCR не пишется до сброса. Плюс `hc_state()` в четырёх точках
(`before` / `programmed` / `running` / `run failed`) с расшифровкой
`hch/hse/cnr/crr`, и проверка «контроллер умер» в цикле сканирования
портов, чтобы вердикт был `controller died during scan`, а не ложное
`no HID boot keyboard on any port`.

Проверено в QEMU (`qemu-xhci` + `usb-kbd`, BIOS и UEFI):
`uname -a` → `Linux ferrix 6.1.0-ferrix Ferrix`, `echo Hello`, `echo 123!`.
PS/2 при отсутствии USB-контроллера работает без регрессии.

### VGA

Путь: GRUB (VBE или GOP) → ядро (bootinfo chunk) → `ferrix-init/src/vga.c`
(мап из device untyped) → `burmalda/src/vgaconsole.c` (8×16, ANSI-lite).
Device-MMIO теперь идёт через общий `devmap.c` с курсором на untyped,
поэтому VGA и xHCI не перетирают смещения друг друга.

**Скролл (исправлено).** `vga_scroll()` сдвигал фреймбуфер на `rows - 1`
строк вместо одной: нижняя строка копировалась в начало экрана, остальное
оставалось на месте. Симптом на железе — «сверху подсказка fsh, посередине
старый лог xhci, внизу промпт». Теперь `memmove` ровно на одну текстовую
строку (`pitch_words * 16`) плюс заливка последней строки фоном.
Проверка: `patches/test_scroll.sh` — 44 команды `echo N` (~94 строки при
экране 48 строк), screendump 1024×768 показывает непрерывную возрастающую
последовательность, верхняя видимая строка — вывод `echo 21`, промпт внизу.

---

## Статус userspace

### BusyBox + Chimera

Chimera Linux coreutils (grep/cat/uname/ls/df/du/wc/head/sed/...) собраны
из исходников (meson cross-build, 136 бинарников), загружены через
cpio-ramfs и работают:

    fsh> uname -r
    6.1.0-ferrix
    fsh> cat /etc/dinit.d/boot
    type: internal
    depends-on: getty
    fsh> grep -F getty /etc/dinit.d/boot
    depends-on: getty

Stub-sysroot: `tools/stub-sysroot`, cross-file `tools/ferrix-cross.ini`.

### Shell (fsh)

- `/sbin/fsh` — freestanding interactive shell (raw syscalls, no libc):
  line-editing, built-ins `echo/ls/ps/help/exit`, запуск через fork+execve.
  При старте печатает MOTD (`===========================` /
  `Welcome to felixOS!` / `===========================`); тот же текст
  лежит в `/etc/motd` в RAM-ФС. Сборка `test-elf/fsh.elf` пересобирает
  `fsh_embed.S` через `OBJECT_DEPENDS` (иначе incbin оставался старым).
- Держится как dinit-сервис `getty` (`restart: yes`).
- BusyBox `ash` стартует, `echo`/`ls` работают через applet-алиасы.
  **Осталось**: ash-промпт (`writev`) не виден, `mkdir` из ash капризничает;
  нет termios echo и job control.
- Signal delivery работает (SIGCHLD → wait4 wake проверен в цикле
  fork/exec/exit/restart).

### zsh

zsh 5.9 (musl static + ncurses 6.4, ET_EXEC, 1.6 МБ) лежит в cpio вместе
с terminfo. Зависание устранено: трассировка сисколлов показала, что zsh
крутился на номере 32 (`dup`), которого не было в таблице — `BURMALDA_SYS_dup`
добавлен, `BURMALDA_SYS_flock` исправлен с 32 на 73 (характерный номер
x86_64). `patches/test_zsh.sh`: `zsh промпт появился`, `нет ошибок untypeds`.
Нехватка untypeds при CNode 2^17 больше не наблюдается. Осталось: ввод в
интерактивном zsh пока нестабилен из-за его line editor (терминал возвращает
TCGETS/TCSETS/TIOCGWINSZ, но echo в zle не всегда виден).

### Сисколлы

Реализованы (итого ~57): `dup`, `poll`, `stat`, `geteuid/getegid`,
`nanosleep`, `clock_nanosleep`, `getpgid`, `getcwd/chdir/fchdir`,
`rename/renameat2`, `mkdir/rmdir`, `chmod/fchmod`, `readlink` (proc-пути),
TCSETS-персистентность. Относительные пути резолвятся через cwd.

ENOSYS: `epoll*`, `sendmsg/recvmsg`, `mremap`, `link`, `symlink`,
`fchown`, расширенные `stat*`, `sched_*`, `timer_getoverrun` и ~250 прочих
номеров. `nanosleep` через `clock_nanosleep` проверен.

### Проверено end-to-end

- dinit в своём VSpace, полный musl-стартап (TLS, brk/mmap heap).
- RAM-ФС: self-test create/write/read/unlink в каждом жизненном цикле.
- fork → execve → exit → SIGCHLD → reap → restart: ≥5 циклов без деградации.
- Deferred read/poll на stdin; IRQ wakeup от serial, PS/2 и xHCI.
- Интерактивная сессия: `help`, `ls /sbin`, `echo`, `uname`,
  `cat /etc/dinit.d/boot` — чисто, без `unhandled syscall`.

---

## Следующие шаги

1. ~~Пробросить TSC из bootinfo в burmalda~~ **Готово**:
   `ferrix-init: TSC ... MHz`, `sleep 2` занимает ~2.01 с.
2. ~~Разобраться, почему висит `zsh`~~ **Готово**: добавлен `dup` (nr 32),
   исправлен номер `flock` (73); промпт `ferrix#` появляется.
3. ~~Привязать MSI xHCI к notification вместо опроса event ring~~ **Готово**:
   MSI/MSI-X, IRQ-слот и ack в burmalda; QEMU-тест подтверждает прерывания.
4. ~~Настроить IOASID/IOPT и вернуть `KernelIOMMU=ON`~~ **Готово**:
   IOMMU-модуль, адаптивные IOPT, VT-d-тест под QEMU проходит.
5. ~~Настоящая сигнализация: VMFault → SIGSEGV, вложенные handler'ы,
   sigaltstack, SA_* флаги~~ **Готово** (кроме доставки в compute-bound
   потоках); регрессии PS/2, USB, zsh и clock проходят.
6. Настоящий `munmap` **Готово**; блокирующий `pselect6` — не сделан:
   defer-режим портил `sleep` из-за отсутствия timer-уведомления, отключён
   (см. ограничение выше).
