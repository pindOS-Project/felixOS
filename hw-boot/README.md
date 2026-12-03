# Ferrix — установка на реальное железо

## Что это
Загрузочная флешка с GRUB, seL4 ядром и Ferrix POSIX-окружением
(dinit + fsh + busybox + chimera coreutils). Консоль — COM1 (serial).

## Требования к железу
- x86_64 CPU (Intel Nehalem+ / AMD, SSE4.2 не обязателен)
- Serial port (COM1, 0x3F8) — встроенный или PCI/USB адаптер
- ≥ 128 МБ RAM
- Загрузка через BIOS (Legacy/CSM) — GRUB multiboot

## Подготовка флешки (Linux, с другого ПК)

```bash
# 1. Разметка: один раздел FAT32, загрузочный флаг
sudo fdisk /dev/sdX   # создать раздел, type 0x0C (FAT32 LBA), boot flag

# 2. Форматирование и GRUB
sudo mkfs.vfat -F 32 /dev/sdX1
sudo mount /dev/sdX1 /mnt
sudo grub-install --boot-directory=/mnt/boot/grub --target=i386-pc /dev/sdX

# 3. Копирование файлов
sudo cp -r hw-boot/boot/* /mnt/boot/
sudo umount /mnt
```

## Подключение
COM1: 115200 8N1, без управления потоком.
`picocom -b 115200 /dev/ttyUSB0` (или `screen /dev/ttyS0 115200`)

## Что работает
- fsh shell (busybox + chimera coreutils: ls, cat, grep, uname...)
- dinit service manager (getty service → fsh)
- RAM-FS (/bin, /etc, /dev...)

## Известные ограничения (см. ISSUES.md)
- zsh собран, но exec висит (untyped/CNode проблема)
- Ввод: консольный UART read — busy-poll через IRQ wakeup
- Сигналы доставляются только на syscall-границах
- Без VGA вывода (только serial)

## Отладка
- Нет VGA: всё через serial
- Если boot не начинается: проверить, что GRUB загружает multiboot
  (kernel должен быть первым модулем — multiboot header в ELF)
- Kernel debug печать идёт в тот же COM1

## Файлы
- boot/kernel/kernel-x86_64-pc99 — seL4 ядро (i386 multiboot ELF)
- boot/kernel/ferrix_init-image-x86_64-pc99 — rootserver (dinit+all)
- boot/grub/grub.cfg — GRUB конфиг
