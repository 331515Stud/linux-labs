#ifndef RW_COMMON_H
#define RW_COMMON_H

#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#define RW_SEM_KEY 0x4C3A0003
#define RW_FILE    "rw_file.txt"

#define WW 0
#define AR 1
#define WL 2

union semun {
    int              val;
    struct semid_ds *buf;
    unsigned short  *array;
};

static inline int rw_sem_get(void)
{
    int id = semget(RW_SEM_KEY, 3, IPC_CREAT | IPC_EXCL | 0600);
    if (id != -1) {
        union semun a = { .val = 1 };
        semctl(id, WL, SETVAL, a);
        struct sembuf op[2] = { { WL, -1, 0 }, { WL, +1, 0 } };
        semop(id, op, 2);
        return id;
    }
    if (errno != EEXIST) return -1;
    id = semget(RW_SEM_KEY, 3, 0600);
    if (id == -1) return -1;
    struct semid_ds ds;
    union semun a = { .buf = &ds };
    for (int i = 0; i < 100; i++) {
        semctl(id, 0, IPC_STAT, a);
        if (ds.sem_otime != 0) return id;
        usleep(10000);
    }
    return id;
}

#endif
