CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g

all: producer consumer writer reader

producer: producer.c pc_common.h
	$(CC) $(CFLAGS) -o $@ $<
consumer: consumer.c pc_common.h
	$(CC) $(CFLAGS) -o $@ $<
writer: writer.c rw_common.h
	$(CC) $(CFLAGS) -o $@ $<
reader: reader.c rw_common.h
	$(CC) $(CFLAGS) -o $@ $<

# Удалить семафоры и память, оставшиеся после прерванного запуска
clean-ipc:
	-ipcrm -S 0x4C3A0001
	-ipcrm -M 0x4C3A0002
	-ipcrm -S 0x4C3A0003

clean:
	rm -f producer consumer writer reader rw_file.txt

.PHONY: all clean clean-ipc
