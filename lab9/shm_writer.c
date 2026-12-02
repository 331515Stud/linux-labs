/*
 * Лабораторная работа №9, задание 1.
 * Три программы построчно пишут свои данные в общий файл. Пока одна пишет
 * строку, две другие к файлу не обращаются. Взаимное исключение сделано
 * ТОЛЬКО на общих переменных в разделяемой памяти, без семафоров, по
 * алгоритму булочной Лэмпорта (Lamport's bakery algorithm).
 *
 * Из одного исходника собираются три программы: writer1, writer2, writer3
 * (номер задаётся при компиляции: -DPROG_NUM=1..3).
 *
 * Запуск: ./writerN <период_мс> <кол-во_строк> <файл>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#ifndef PROG_NUM
#error "Укажите -DPROG_NUM=1, 2 или 3"
#endif

#define SHM_KEY 0x4C390001
#define N 3                                  /* число программ */

/* Общие переменные в разделяемой памяти.
   При создании сегмента ядро заполняет его нулями. */
struct shared {
    int choosing[N];   /* программа i сейчас выбирает себе номер */
    int number[N];     /* «номерок» в очереди; 0 — не претендует на файл */
    int active;        /* сколько программ сейчас работает */
};

static struct shared *sh;
static const int me = PROG_NUM - 1;          /* индекс 0..2 */
static volatile sig_atomic_t stop = 0;

/* Атомарные чтение/запись с полным барьером памяти. Без барьеров процессор
   может переставить операции записи и чтения, и алгоритм сломается. */
#define LOAD(x)     __atomic_load_n(&(x), __ATOMIC_SEQ_CST)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_SEQ_CST)

/* Вход в критическую секцию (алгоритм булочной) */
static void lock(void)
{
    /* 1. Берём номерок на 1 больше максимального */
    STORE(sh->choosing[me], 1);
    int max = 0;
    for (int j = 0; j < N; j++) {
        int nj = LOAD(sh->number[j]);
        if (nj > max) max = nj;
    }
    STORE(sh->number[me], max + 1);
    STORE(sh->choosing[me], 0);

    /* 2. Ждём, пока все с меньшим номерком (или равным, но меньшим индексом)
          не пройдут критическую секцию */
    for (int j = 0; j < N; j++) {
        if (j == me) continue;
        while (LOAD(sh->choosing[j]))
            usleep(100);
        for (;;) {
            int nj = LOAD(sh->number[j]);
            int ni = LOAD(sh->number[me]);
            if (nj == 0 || nj > ni || (nj == ni && j > me))
                break;
            usleep(100);                      /* занято — ждём */
        }
    }
}

/* Выход из критической секции: отказываемся от номерка */
static void unlock(void)
{
    STORE(sh->number[me], 0);
}

static void on_int(int sig) { (void)sig; stop = 1; }

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc != 4) {
        fprintf(stderr, "Использование: %s <период_мс> <кол-во_строк> <файл>\n", argv[0]);
        return 1;
    }
    int period = atoi(argv[1]);
    int lines  = atoi(argv[2]);

    /* Ctrl+C: аккуратно выйти, не оставив «занятый» номерок */
    signal(SIGINT, on_int);

    /* Создаём (или находим) сегмент и присоединяем его */
    int shmid = shmget(SHM_KEY, sizeof(struct shared), IPC_CREAT | 0600);
    if (shmid == -1) { perror("shmget"); return 1; }
    sh = shmat(shmid, NULL, 0);
    if (sh == (void *)-1) { perror("shmat"); return 1; }

    lock();
    sh->active++;
    unlock();

    int fd = open(argv[3], O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd == -1) { perror("open"); return 1; }

    printf("Программа %d (PID=%d): %d строк, период %d мс, файл %s\n",
           PROG_NUM, getpid(), lines, period, argv[3]);

    for (int k = 1; k <= lines && !stop; k++) {
        char line[128], ts[16];
        time_t t = time(NULL);
        strftime(ts, sizeof ts, "%H:%M:%S", localtime(&t));
        int len = snprintf(line, sizeof line,
                           "Программа %d [PID %d]: строка %d из %d, %s\n",
                           PROG_NUM, getpid(), k, lines, ts);

        lock();                                   /* ---- вход ---- */
        /* Пишем строку ПОСИМВОЛЬНО с паузами: без взаимного исключения
           строки разных программ перемешались бы в файле */
        for (int i = 0; i < len; i++) {
            write(fd, &line[i], 1);
            usleep(1000);
        }
        unlock();                                 /* ---- выход ---- */

        printf("  записана строка %d\n", k);
        usleep((useconds_t)period * 1000);
    }
    close(fd);

    /* Последняя завершившаяся программа удаляет сегмент */
    lock();
    int left = --sh->active;
    unlock();
    shmdt(sh);
    if (left == 0) {
        shmctl(shmid, IPC_RMID, NULL);
        printf("Программа %d была последней — сегмент удалён.\n", PROG_NUM);
    }
    printf("Программа %d завершена.\n", PROG_NUM);
    return 0;
}
