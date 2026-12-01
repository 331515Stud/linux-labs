/*
 * Лабораторная работа №5. Обработка сигналов.
 * Программа перехватывает сигналы SIGFPE (ошибка арифметики, деление на 0)
 * и SIGSEGV (нарушение защиты памяти). Тип ошибки задаётся параметром:
 *   1 — деление на ноль          -> SIGFPE  -> выход с кодом 1
 *   2 — обращение по NULL-указателю -> SIGSEGV -> выход с кодом 2
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

/* Обработчик. В нём можно вызывать только async-signal-safe функции,
   поэтому используем write() и _exit(), а не printf() и exit(). */
static void handler(int sig, siginfo_t *info, void *context)
{
    (void)context;
    char msg[160];
    int len;

    if (sig == SIGFPE) {
        len = snprintf(msg, sizeof msg,
            "\nПерехвачен сигнал SIGFPE (%d): ошибка деления на ноль "
            "(si_code=%d). Завершение с кодом 1.\n", sig, info->si_code);
        write(STDERR_FILENO, msg, (size_t)len);
        _exit(1);
    } else if (sig == SIGSEGV) {
        len = snprintf(msg, sizeof msg,
            "\nПерехвачен сигнал SIGSEGV (%d): нарушение защиты памяти, "
            "адрес %p. Завершение с кодом 2.\n", sig, info->si_addr);
        write(STDERR_FILENO, msg, (size_t)len);
        _exit(2);
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2 || (strcmp(argv[1], "1") && strcmp(argv[1], "2"))) {
        fprintf(stderr,
            "Использование: %s <тип_ошибки>\n"
            "  1 - деление на ноль (SIGFPE)\n"
            "  2 - неверный указатель (SIGSEGV)\n", argv[0]);
        return 3;
    }

    /* Настраиваем реакцию на сигналы через sigaction */
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = handler;        /* расширенный обработчик (с siginfo) */
    sa.sa_flags = SA_SIGINFO;         /* передавать в обработчик siginfo_t   */
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGFPE);   /* на время обработки блокируем оба */
    sigaddset(&sa.sa_mask, SIGSEGV);

    if (sigaction(SIGFPE, &sa, NULL) == -1 ||
        sigaction(SIGSEGV, &sa, NULL) == -1) {
        perror("sigaction");
        return 3;
    }

    printf("PID = %d. Обработчики SIGFPE и SIGSEGV установлены.\n", getpid());

    if (argv[1][0] == '1') {
        /* volatile — чтобы компилятор не выкинул деление при оптимизации */
        volatile int a = 10, b = 0;
        printf("Выполняю деление %d / %d ...\n", a, b);
        fflush(stdout);
        volatile int c = a / b;       /* здесь процессор генерирует исключение */
        printf("Результат: %d (сюда не попадём)\n", c);
    } else {
        int *volatile p = NULL;
        printf("Записываю значение по указателю %p ...\n", (void *)p);
        fflush(stdout);
        *p = 42;                      /* обращение к недоступной памяти */
        printf("Записано (сюда не попадём)\n");
    }
    return 0;
}
