/* Общие определения для задания 3 лабораторной №9 */
#ifndef SHM_COMMON_H
#define SHM_COMMON_H

#define KEY_FORWARD 0x4C390002   /* область 1: программа 1 -> программа 2 */
#define KEY_BACK    0x4C390003   /* область 2: программа 2 -> программа 1 */
#define MAXN 100

/* Разделяемая область: флаг готовности + массив */
struct area {
    int ready;        /* 0 — данных нет, 1 — данные записаны и готовы */
    int n;            /* количество чисел */
    int data[MAXN];
};

#define LOAD(x)     __atomic_load_n(&(x), __ATOMIC_SEQ_CST)
#define STORE(x, v) __atomic_store_n(&(x), (v), __ATOMIC_SEQ_CST)

#endif
