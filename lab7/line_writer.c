/*
 * Лабораторная работа №7, задание 1. Программа потомка.
 *
 * Запуск (из pipe_merge через exec): line_writer <fd_записи> <входной_файл>
 * Построчно читает входной файл и записывает каждую строку в канал.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Использование: %s <fd> <файл>\n", argv[0]);
        return 1;
    }
    int wfd = atoi(argv[1]);          /* дескриптор канала, унаследованный от родителя */

    FILE *in = fopen(argv[2], "r");
    if (!in) { perror(argv[2]); return 1; }

    char line[1024];
    int n = 0;
    while (fgets(line, sizeof line, in)) {
        /* Одна строка = один вызов write. Запись до PIPE_BUF (4096 байт)
           атомарна, поэтому строки двух потомков не перемешаются внутри. */
        write(wfd, line, strlen(line));
        n++;
        usleep(50000);                /* пауза, чтобы было видно чередование */
    }
    fclose(in);
    close(wfd);
    fprintf(stderr, "  [line_writer %d] из %s записано строк: %d\n", getpid(), argv[2], n);
    return 0;
}
