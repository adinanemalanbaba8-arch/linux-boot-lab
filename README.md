# Загрузка ядра Linux: U-Boot + Linux 6.18 + BusyBox в QEMU

Малам Баба, группа МО-251, ОмГТУ.

## Цель
Собрать из исходников ядро Linux, загрузчик U-Boot и статический BusyBox для платы vexpress-a9, подготовить образ SD-карты, запустить систему в QEMU, проверить сохранность данных после перезагрузки и написать собственную ARM-программу на C.

## Содержимое репозитория
- `kernel-info.c` — моя ARM-программа (версия ядра, аптайм, процессы, память, смонтированные ФС)
- `extlinux.conf` — конфигурация загрузки для U-Boot
- `initramfs/init` — скрипт `/init` временной корневой ФС
- `rootfs/etc/inittab`, `rootfs/etc/rcS` — настройка BusyBox init
- `screenshots/` — скриншоты выполнения

Образ `sd.img` и исходники ядра и U-Boot не добавлены из-за размера.

## Ход работы
1. Инструменты: `sudo apt install build-essential flex bison libssl-dev libgnutls28-dev crossbuild-essential-armhf qemu-system-arm fakeroot dosfstools e2fsprogs mtools git wget cpio`
2. Исходники: U-Boot `v2026.10`, BusyBox `1_38_0`, Linux `6.18`.
3. BusyBox (статический): `make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- defconfig`, затем `CONFIG_STATIC=y`, `make oldconfig`, `make -j$(nproc)`.
   Проверка: `Machine: ARM`, `INTERP` = 0.
4. Ядро: `make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- vexpress_defconfig`, затем `make -j$(nproc)`. Получены `zImage` и `vexpress-v2p-ca9.dtb` (первые байты `d00dfeed`).
5. U-Boot: `vexpress_ca9x4_defconfig` + `CONFIG_BOOTCOMMAND` с адресами `kernel_addr_r`, `ramdisk_addr_r`, `fdt_addr_r`, `scriptaddr`.
6. initramfs: `find . | cpio -o -H newc --owner=0:0 | gzip > initramfs.cpio.gz`.
7. rootfs: каталоги, ссылки на BusyBox, `inittab`, `rcS`.
8. SD-карта: таблица разделов (FAT32 64 МБ + ext4 191 МБ), загрузочный раздел через `mtools`, ext4 через `fakeroot mkfs.ext4 -d`.
9. Запуск: `qemu-system-arm -M vexpress-a9 -m 512M -nographic -drive file=sd.img,if=sd,format=raw -kernel u-boot.elf`.
10. Своя программа: `arm-linux-gnueabihf-gcc -static -Wall -o kernel-info kernel-info.c`, копирование в `build/rootfs/root/`, пересоздание ext4.

## Проверка
![Проверки 1–4](screenshots/01a_ubuntu_verifications.png)
![Проверки 5–9](screenshots/01b_ubuntu_verifications.png)

## Компоненты загрузки
- **U-Boot** — загрузчик: читает `extlinux.conf`, загружает ядро, initramfs и DTB в ОЗУ и передаёт управление ядру.
- **zImage** — сжатый образ ядра Linux.
- **DTB** — описание оборудования платы (устройства и адреса).
- **initramfs** — временная корневая ФС в ОЗУ; её `/init` (PID 1) монтирует `/proc`, `/sys`, `/dev`, находит `mmcblk0p2` и делает `switch_root`.
- **rootfs (ext4)** — постоянная корневая ФС.
- **BusyBox multicall** — один бинарник вместо многих утилит; ведёт себя по имени вызова. Собран статически, так как в rootfs нет динамических библиотек.
- **FAT32 для загрузки** — U-Boot гарантированно умеет её читать. **ext4 для корня** — права доступа, символические ссылки, журнал.
