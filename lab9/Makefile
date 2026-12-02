CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g

all: writer1 writer2 writer3 shm_sender shm_receiver

writer%: shm_writer.c
	$(CC) $(CFLAGS) -DPROG_NUM=$* -o $@ $<

shm_sender: shm_sender.c shm_common.h
	$(CC) $(CFLAGS) -o $@ $<
shm_receiver: shm_receiver.c shm_common.h
	$(CC) $(CFLAGS) -o $@ $<

clean-ipc:
	-ipcrm -M 0x4C390001
	-ipcrm -M 0x4C390002
	-ipcrm -M 0x4C390003

clean:
	rm -f writer1 writer2 writer3 shm_sender shm_receiver common.txt

.PHONY: all clean clean-ipc
