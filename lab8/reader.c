/*
 * Лабораторная работа №8, задание 3.
 * Три программы, которые читают один файл по очереди (взаимное исключение
 * на сообщениях; это алгоритм Рикарта–Агравалы).
 *
 * Из одного исходника собираются три программы: prog1, prog2, prog3.
 * Номер программы задаётся при компиляции: -DPROG_NUM=1 (2, 3).
 *
 * Запуск: ./progN <файл> [сколько_сек_отвечать_после_чтения]
 *
 * Протокол:
 *  - Все ЗАПРОСЫ идут через одну общую очередь (ключ COMMON_KEY).
 *    Тип сообщения = номер программы-получателя, поэтому каждая программа
 *    выбирает из общей очереди только адресованные ей запросы.
 *  - ОТВЕТЫ каждая программа получает в свою локальную очередь
 *    (IPC_PRIVATE). Её идентификатор передаётся в запросе.
 *  - Читать файл можно, только получив ответы от двух других программ.
 *  - На чужой запрос программа отвечает сразу, если она уже прочитала файл
 *    или если чужой запрос был послан раньше её собственного. Иначе запрос
 *    запоминается и обслуживается после чтения файла.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#ifndef PROG_NUM
#error "Укажите номер программы: -DPROG_NUM=1, 2 или 3"
#endif

#define COMMON_KEY 0x4C380002
#define NPROG 3

/* Запрос на разрешение чтения */
struct request {
    long   mtype;        /* номер программы, КОТОРОЙ послан запрос */
    int    from;         /* номер программы, которая просит разрешения */
    int    reply_qid;    /* куда отвечать: id локальной очереди просящего */
    long long req_time;  /* время посылки запроса, мкс от 1970 г. */
};
/* Ответ (разрешение) */
struct reply {
    long   mtype;        /* всегда 1 */
    int    from;         /* номер отвечающей программы */
    long long rep_time;  /* время ответа, мкс */
};
#define REQ_SIZE (sizeof(struct request) - sizeof(long))
#define REP_SIZE (sizeof(struct reply) - sizeof(long))

static long long now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (long long)ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}

static const char *fmt_time(long long us, char *buf, size_t sz)
{
    time_t s = (time_t)(us / 1000000);
    char hms[16];
    strftime(hms, sizeof hms, "%H:%M:%S", localtime(&s));
    snprintf(buf, sz, "%s.%06lld", hms, us % 1000000);
    return buf;
}

static int me = PROG_NUM;
static int common_q, local_q;

static void send_reply(const struct request *rq)
{
    struct reply rp = { .mtype = 1, .from = me, .rep_time = now_us() };
    char t[32];
    if (msgsnd(rq->reply_qid, &rp, REP_SIZE, 0) == -1)
        perror("  msgsnd(ответ)");
    else
        printf("  -> ответ программе %d (время ответа %s)\n",
               rq->from, fmt_time(rp.rep_time, t, sizeof t));
}

/* Чей запрос «раньше»: сравниваем время, при равенстве — номер программы */
static int earlier(long long t1, int n1, long long t2, int n2)
{
    return t1 < t2 || (t1 == t2 && n1 < n2);
}

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc < 2) {
        fprintf(stderr, "Использование: %s <файл> [сек_ожидания_после_чтения]\n", argv[0]);
        return 1;
    }
    const char *path = argv[1];
    int linger = (argc > 2) ? atoi(argv[2]) : 20;

    /* Общая очередь запросов: создаётся первой запущенной программой */
    common_q = msgget(COMMON_KEY, IPC_CREAT | 0600);
    /* Локальная очередь ответов: IPC_PRIVATE — всегда новая очередь */
    local_q  = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (common_q == -1 || local_q == -1) { perror("msgget"); return 1; }

    printf("Программа %d, PID=%d. Общая очередь id=%d, локальная id=%d\n",
           me, getpid(), common_q, local_q);

    /* 1. Посылаем запросы двум другим программам */
    long long my_time = now_us();
    char t[32];
    for (int k = 1; k <= NPROG; k++) {
        if (k == me) continue;
        struct request rq = { .mtype = k, .from = me,
                              .reply_qid = local_q, .req_time = my_time };
        msgsnd(common_q, &rq, REQ_SIZE, 0);
    }
    printf("Запросы на чтение отправлены программам, время запроса %s\n",
           fmt_time(my_time, t, sizeof t));

    struct request deferred[64];     /* отложенные запросы */
    int ndeferred = 0;
    struct reply got[NPROG];
    int ngot = 0;

    /* 2. Ждём два ответа, параллельно обслуживая чужие запросы */
    while (ngot < NPROG - 1) {
        struct reply rp;
        /* IPC_NOWAIT — не засыпать, если сообщений нет */
        if (msgrcv(local_q, &rp, REP_SIZE, 0, IPC_NOWAIT) != -1) {
            got[ngot++] = rp;
            printf("  <- получен ответ от программы %d\n", rp.from);
            continue;
        }
        struct request rq;
        if (msgrcv(common_q, &rq, REQ_SIZE, me, IPC_NOWAIT) != -1) {
            printf("  <- запрос от программы %d (время %s)\n",
                   rq.from, fmt_time(rq.req_time, t, sizeof t));
            if (earlier(rq.req_time, rq.from, my_time, me))
                send_reply(&rq);                  /* он попросил раньше нас */
            else {
                printf("     запрос отложен: наш запрос был раньше\n");
                deferred[ndeferred++] = rq;
            }
            continue;
        }
        usleep(10000);                            /* ничего нет — 10 мс пауза */
    }

    /* 3. Критическая секция: читаем файл */
    printf("\n===== Программа %d начинает чтение файла =====\n", me);
    for (int i = 0; i < ngot; i++)
        printf("Ответ от программы %d, время ответа %s\n",
               got[i].from, fmt_time(got[i].rep_time, t, sizeof t));
    FILE *f = fopen(path, "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof line, f)) {
            fputs(line, stdout);
            usleep(300000);              /* медленный вывод: видно, что другие ждут */
        }
        fclose(f);
    } else
        perror(path);
    printf("===== Программа %d закончила чтение =====\n\n", me);

    /* 4. Обслуживаем отложенные запросы */
    for (int i = 0; i < ndeferred; i++)
        send_reply(&deferred[i]);

    /* 5. Ещё linger секунд отвечаем на новые запросы (файл уже прочитан,
          значит отвечаем сразу) — чтобы программы, запущенные позже,
          тоже смогли получить разрешение. */
    printf("Ещё %d с отвечаю на запросы других программ...\n", linger);
    long long until = now_us() + (long long)linger * 1000000LL;
    while (now_us() < until) {
        struct request rq;
        if (msgrcv(common_q, &rq, REQ_SIZE, me, IPC_NOWAIT) != -1) {
            printf("  <- запрос от программы %d\n", rq.from);
            send_reply(&rq);
        } else
            usleep(10000);
    }

    msgctl(local_q, IPC_RMID, NULL);   /* локальную очередь удаляем */
    printf("Программа %d завершена.\n", me);
    return 0;
}
