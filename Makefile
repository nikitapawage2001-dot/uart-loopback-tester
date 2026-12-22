CFLAGS = -std=c11 -Wall -Wextra -Werror -O2
uart: uart.c
	$(CC) $(CFLAGS) $< -o $@
.PHONY: test clean
test: uart
	python3 test.py
clean:
	rm -f uart
