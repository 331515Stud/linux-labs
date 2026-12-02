/* Общие определения для программ задания 1 лабораторной №8 */
#ifndef MSG_COMMON_H
#define MSG_COMMON_H

#include <sys/types.h>

/* Ключ очереди. Обе программы должны использовать один и тот же ключ. */
#define QUEUE_KEY 0x4C380001

#define MSG_TIMEOUT 1          /* тип сообщения: «новое время ожидания» */

struct timeout_msg {
    long  mtype;               /* обязательное первое поле — тип сообщения */
    int   seconds;             /* новое время ожидания для первой программы */
    pid_t sender;              /* PID отправителя (для информации) */
};

/* Размер «полезной» части сообщения (без поля mtype) */
#define TIMEOUT_MSG_SIZE (sizeof(struct timeout_msg) - sizeof(long))

#endif
