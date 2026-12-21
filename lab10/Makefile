CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g

all: writer reader

writer: writer.c rw_common.h
	$(CC) $(CFLAGS) -o $@ $<
reader: reader.c rw_common.h
	$(CC) $(CFLAGS) -o $@ $<

clean-ipc:
	-ipcrm -S 0x4C3A0003

clean:
	rm -f writer reader rw_file.txt

.PHONY: all clean clean-ipc
