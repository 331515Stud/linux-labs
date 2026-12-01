/*
 * Лабораторная работа №4, задание 3.
 * Программа открывает входной файл и два выходных. В цикле читает
 * по две строки: нечётную отдаёт первому потоку, чётную — второму.
 * Оба потока работают параллельно, каждый пишет строку в свой файл
 * и завершается. Главный поток ждёт оба потока (pthread_join) и
 * повторяет цикл, пока не дочитает файл. Затем закрывает все файлы.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define MAX_LINE 1024

/* Аргумент, передаваемый в поток: строка и файл, куда её записать */
struct task {
    char  line[MAX_LINE];
    FILE *out;
    int   number;      /* номер строки во входном файле (для вывода) */
};

static void *writer(void *arg)
{
    struct task *t = (struct task *)arg;
    fputs(t->line, t->out);
    printf("  поток %lu записал строку №%d\n",
           (unsigned long)pthread_self(), t->number);
    pthread_exit(NULL);
}

int main(int argc, char *argv[])
{
    if (argc < 4) {
        fprintf(stderr, "Использование: %s <вход> <выход_нечётные> <выход_чётные>\n", argv[0]);
        return 1;
    }

    FILE *in   = fopen(argv[1], "r");
    FILE *odd  = fopen(argv[2], "w");
    FILE *even = fopen(argv[3], "w");
    if (!in || !odd || !even) {
        perror("fopen");
        return 1;
    }

    struct task t_odd  = { .out = odd };
    struct task t_even = { .out = even };
    int line_no = 0;

    for (;;) {
        pthread_t th1, th2;
        int have_odd = 0, have_even = 0;

        /* Читаем нечётную строку */
        if (fgets(t_odd.line, MAX_LINE, in)) {
            t_odd.number = ++line_no;
            have_odd = 1;
        }
        /* Читаем чётную строку */
        if (have_odd && fgets(t_even.line, MAX_LINE, in)) {
            t_even.number = ++line_no;
            have_even = 1;
        }
        if (!have_odd)
            break;                      /* файл прочитан полностью */

        if (have_even)
            printf("Итерация: строки %d и %d\n", t_odd.number, t_even.number);
        else
            printf("Итерация: строка %d (последняя, пары нет)\n", t_odd.number);

        /* Порождаем потоки — они выполняются параллельно */
        pthread_create(&th1, NULL, writer, &t_odd);
        if (have_even)
            pthread_create(&th2, NULL, writer, &t_even);

        /* Ждём завершения обоих потоков перед следующей итерацией */
        pthread_join(th1, NULL);
        if (have_even)
            pthread_join(th2, NULL);

        if (!have_even)
            break;
    }

    fclose(in);
    fclose(odd);
    fclose(even);
    printf("Готово: прочитано строк — %d. Все файлы закрыты.\n", line_no);
    return 0;
}
