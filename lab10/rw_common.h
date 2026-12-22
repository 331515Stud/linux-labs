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
    int val;
};

static inline int rw_sem_get(void)
{
    int id = semget(RW_SEM_KEY, 3, IPC_CREAT | IPC_EXCL | 0600);
    if (id != -1) {
        union semun a = { .val = 1 };
        semctl(id, WL, SETVAL, a);
        return id;
    }
    if (errno != EEXIST) return -1;
    return semget(RW_SEM_KEY, 3, 0600);
}

#endif
