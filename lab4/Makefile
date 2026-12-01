CC      = gcc
CFLAGS  = -Wall -Wextra -O0 -g
LDLIBS  = -pthread

all: thread_close thread_noclose threads_split

# Вариант 1: поток закрывает файл
thread_close: thread_file.c
	$(CC) $(CFLAGS) -DCLOSE_IN_THREAD=1 -o $@ $< $(LDLIBS)

# Вариант 2: поток НЕ закрывает файл
thread_noclose: thread_file.c
	$(CC) $(CFLAGS) -DCLOSE_IN_THREAD=0 -o $@ $< $(LDLIBS)

threads_split: threads_split.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

run: all
	./thread_close   input.txt
	./thread_noclose input.txt
	./threads_split  input.txt odd.txt even.txt
	@echo "--- odd.txt ---";  cat odd.txt
	@echo "--- even.txt ---"; cat even.txt

clean:
	rm -f thread_close thread_noclose threads_split odd.txt even.txt

.PHONY: all run clean
