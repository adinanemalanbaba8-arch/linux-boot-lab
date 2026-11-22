#include <stdio.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>

int main(void) {
    struct utsname u;
    struct sysinfo si;

    uname(&u);      /* получаем имя и версию ядра */
    sysinfo(&si);   /* получаем аптайм, процессы и память */

    printf("=== Информация о системе MiniOS ===\n");
    printf("Ядро: %s %s\n", u.sysname, u.release);
    printf("Архитектура: %s\n", u.machine);
    printf("Аптайм: %ld сек\n", si.uptime);
    printf("Запущено процессов: %d\n", si.procs);
    printf("Свободная память: %lu КБ\n", si.freeram * si.mem_unit / 1024);
    printf("Смонтированные файловые системы:\n");

    FILE *f = fopen("/proc/mounts", "r");   /* список монтирований */
    char line[256];
    while (f && fgets(line, sizeof line, f))
        printf("  %s", line);
    if (f) fclose(f);
    return 0;
}
