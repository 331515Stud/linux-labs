CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g

all: periodic

periodic: periodic.c
	$(CC) $(CFLAGS) -o $@ $<

run: periodic
	./periodic 1 3
	./periodic 0.5 4
	./periodic 2 2

# Задания 1–2: установка и удаление расписания cron
cron-install:
	$(MAKE) -C ../lab4 thread_close
	crontab lab6.cron
	crontab -l

cron-remove:
	crontab -r
	-crontab -l

clean:
	rm -f periodic cron.log

.PHONY: all run cron-install cron-remove clean
