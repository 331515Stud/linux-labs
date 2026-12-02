CC     = gcc
CFLAGS = -Wall -Wextra -O0 -g
PROGS  = pipe_merge line_writer pipe_split char_reader

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

run: all
	./pipe_merge in1.txt in2.txt merged.txt
	@echo "--- merged.txt ---"; cat merged.txt
	./pipe_split text.txt odd_chars.txt even_chars.txt
	@echo "--- odd_chars.txt ---";  cat odd_chars.txt;  echo
	@echo "--- even_chars.txt ---"; cat even_chars.txt; echo

clean:
	rm -f $(PROGS) merged.txt odd_chars.txt even_chars.txt

.PHONY: all run clean
