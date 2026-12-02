CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g

all: msg_server msg_client prog1 prog2 prog3

msg_server: msg_server.c msg_common.h
	$(CC) $(CFLAGS) -o $@ $<
msg_client: msg_client.c msg_common.h
	$(CC) $(CFLAGS) -o $@ $<

# Три программы из одного исходника, отличаются номером
prog%: reader.c
	$(CC) $(CFLAGS) -DPROG_NUM=$* -o $@ $<

# Удалить очереди, если программа была прервана (Ctrl+C) и не убрала за собой
clean-ipc:
	-ipcrm -Q 0x4C380001
	-ipcrm -Q 0x4C380002

clean:
	rm -f msg_server msg_client prog1 prog2 prog3

.PHONY: all clean clean-ipc
