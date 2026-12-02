CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g

all: signals

signals: signals.c
	$(CC) $(CFLAGS) -o $@ $<

run: signals
	-./signals 1; echo "Код завершения: $$?"
	-./signals 2; echo "Код завершения: $$?"

clean:
	rm -f signals

.PHONY: all run clean
