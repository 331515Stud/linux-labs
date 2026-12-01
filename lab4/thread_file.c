/*
 * Лабораторная работа №4, задание 1.
 * Программа открывает текстовый файл, порождает поток и ждёт его завершения.
 * Потоку передаётся дескриптор файла. Поток выводит класс планирования,
 * текущий/минимальный/максимальный приоритеты, содержимое файла и
 * (в зависимости от варианта сборки) закрывает файл.
 * После завершения потока main выводит текущий приоритет, проверяет,
 * закрыт ли файл, и при необходимости закрывает его сам.
 *
 * Вариант сборки задаётся макросом CLOSE_IN_THREAD:
 *   -DCLOSE_IN_THREAD=1  -> поток закрывает файл
 *   -DCLOSE_IN_THREAD=0  -> поток НЕ закрывает файл
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sched.h>
#include <sys/resource.h>

#ifndef CLOSE_IN_THREAD
#define CLOSE_IN_THREAD 1
#endif

/* Перевод числового кода политики планирования в имя */
static const char *policy_name(int policy)
{
    switch (policy) {
    case SCHED_OTHER: return "SCHED_OTHER (обычное разделение времени)";
    case SCHED_FIFO:  return "SCHED_FIFO (реальное время, очередь)";
    case SCHED_RR:    return "SCHED_RR (реальное время, карусель)";
#ifdef SCHED_BATCH
    case SCHED_BATCH: return "SCHED_BATCH";
#endif
#ifdef SCHED_IDLE
    case SCHED_IDLE:  return "SCHED_IDLE";
#endif
    default:          return "неизвестно";
    }
}

/* Функция потока. arg — указатель на дескриптор файла */
static void *thread_func(void *arg)
{
    int fd = *(int *)arg;
    int policy;
    struct sched_param param;

    /* Класс планирования и приоритет текущего потока */
    pthread_getschedparam(pthread_self(), &policy, &param);
    printf("[Поток] TID = %ld\n", (long)gettid());
    printf("[Поток] Класс планирования: %s\n", policy_name(policy));
    printf("[Поток] Текущий приоритет (sched_priority): %d\n", param.sched_priority);
    printf("[Поток] Значение nice: %d\n", getpriority(PRIO_PROCESS, 0));
    printf("[Поток] Минимальный приоритет: %d\n", sched_get_priority_min(policy));
    printf("[Поток] Максимальный приоритет: %d\n", sched_get_priority_max(policy));

    /* Вывод содержимого файла */
    printf("[Поток] Содержимое файла:\n");
    printf("----------------------------------------\n");
    char buf[256];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
        fwrite(buf, 1, (size_t)n, stdout);
    printf("----------------------------------------\n");

#if CLOSE_IN_THREAD
    close(fd);
    printf("[Поток] Файл закрыт потоком.\n");
#else
    printf("[Поток] Файл НЕ закрывается потоком.\n");
#endif
    pthread_exit(NULL);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Использование: %s <текстовый_файл>\n", argv[0]);
        return 1;
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }
    printf("[Main] Файл '%s' открыт, дескриптор = %d\n", argv[1], fd);

    pthread_t tid;
    if (pthread_create(&tid, NULL, thread_func, &fd) != 0) {
        perror("pthread_create");
        close(fd);
        return 1;
    }

    /* Ожидание завершения потока */
    pthread_join(tid, NULL);
    printf("[Main] Поток завершился.\n");

    /* Текущий приоритет главного потока */
    int policy;
    struct sched_param param;
    pthread_getschedparam(pthread_self(), &policy, &param);
    printf("[Main] Текущий приоритет: %d (nice = %d)\n",
           param.sched_priority, getpriority(PRIO_PROCESS, 0));

    /* Проверка: закрыт ли файл. fcntl(F_GETFD) на закрытом дескрипторе
       возвращает -1 и устанавливает errno = EBADF */
    if (fcntl(fd, F_GETFD) == -1 && errno == EBADF) {
        printf("[Main] Проверка: файл уже закрыт.\n");
    } else {
        printf("[Main] Проверка: файл НЕ закрыт -> закрываем принудительно.\n");
        close(fd);
        if (fcntl(fd, F_GETFD) == -1 && errno == EBADF)
            printf("[Main] Файл успешно закрыт.\n");
    }
    return 0;
}
