/*
 * Лабораторная работа №7, задание 1. Программа-родитель.
 *
 * Запуск: ./pipe_merge <вход1> <вход2> <выход>
 *
 * Открывает канал и выходной файл, порождает двух потомков. Каждый потомок
 * заменяет себя программой ./line_writer (exec), получая дескриптор канала
 * для записи и имя своего входного файла. Потомки построчно пишут текст
 * в канал, а родитель параллельно посимвольно читает канал и пишет символы
 * в выходной файл, пока оба потомка не закончат и канал не опустеет.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);   /* построчная буферизация вывода */
    if (argc != 4) {
        fprintf(stderr, "Использование: %s <вход1> <вход2> <выход>\n", argv[0]);
        return 1;
    }

    int fd[2];                       /* fd[0] — чтение, fd[1] — запись */
    if (pipe(fd) == -1) { perror("pipe"); return 1; }

    int out = open(argv[3], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out == -1) { perror("open"); return 1; }

    pid_t kids[2];
    for (int i = 0; i < 2; i++) {
        kids[i] = fork();
        if (kids[i] == -1) { perror("fork"); return 1; }
        if (kids[i] == 0) {
            /* Потомок: читающий конец и выходной файл ему не нужны */
            close(fd[0]);
            close(out);
            char fdstr[16];
            snprintf(fdstr, sizeof fdstr, "%d", fd[1]);
            /* Номер дескриптора передаём как параметр exec */
            execl("./line_writer", "line_writer", fdstr, argv[1 + i], (char *)NULL);
            perror("execl ./line_writer");
            _exit(127);
        }
        printf("[Родитель] Потомок %d: PID=%d, файл %s\n", i + 1, kids[i], argv[1 + i]);
    }

    /* ВАЖНО: родитель закрывает свой конец записи. Иначе read() никогда
       не вернёт 0 (конец файла), т.к. канал останется открыт на запись. */
    close(fd[1]);

    /* Посимвольное чтение канала. read() вернёт 0, когда буфер пуст
       и все пишущие дескрипторы закрыты (оба потомка завершились). */
    char c;
    long total = 0;
    while (read(fd[0], &c, 1) == 1) {
        write(out, &c, 1);
        total++;
    }

    for (int i = 0; i < 2; i++) {
        int st;
        waitpid(kids[i], &st, 0);
        printf("[Родитель] Потомок %d завершился с кодом %d\n", i + 1, WEXITSTATUS(st));
    }

    close(fd[0]);
    close(out);
    printf("[Родитель] Записано в %s символов (байт): %ld\n", argv[3], total);
    return 0;
}
