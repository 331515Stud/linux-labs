/* Общие определения для Поставщика и Потребителя (лабораторная №10, задание 1) */
#ifndef PC_COMMON_H
#define PC_COMMON_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#define SEM_KEY 0x4C3A0001
#define SHM_KEY 0x4C3A0002
#define BUF_SIZE 5                /* размер циклического буфера */

/* Номера простых семафоров во множественном семафоре */
#define SEM_EMPTY 0               /* сколько свободных ячеек (сначала BUF_SIZE) */
#define SEM_FULL  1               /* сколько занятых ячеек   (сначала 0)        */
#define SEM_MUTEX 2               /* монопольный доступ к буферу (сначала 1)    */

/* Циклический буфер в разделяемой памяти */
struct ring {
    char buf[BUF_SIZE];
    int  in;                      /* куда Поставщик положит следующий символ */
    int  out;                     /* откуда Потребитель возьмёт следующий    */
    int  done;                    /* 1 — Поставщик закончил работу           */
};

/* В Linux union semun нужно объявлять самому (см. man semctl) */
union semun {
    int              val;
    struct semid_ds *buf;
    unsigned short  *array;
};

/* Одна команда над одним простым семафором */
static inline int sem_change(int semid, int num, int delta)
{
    struct sembuf op = { .sem_num = (unsigned short)num,
                         .sem_op  = (short)delta,
                         .sem_flg = 0 };
    return semop(semid, &op, 1);
}
#define P(id, n) sem_change(id, n, -1)    /* «захватить» / уменьшить */
#define V(id, n) sem_change(id, n, +1)    /* «освободить» / увеличить */

#endif
