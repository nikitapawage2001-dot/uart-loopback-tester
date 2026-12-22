CFLAGS = -std=c11 -Wall -Wextra -Werror -O2
uart: uart.c
	$(CC) $(CFLAGS) $< -o $@
.PHONY: test clean
uart_tests: test.c
	$(CC) $(CFLAGS) $< -o $@ -lutil
test: uart uart_tests
	./uart_tests
clean:
	rm -f uart uart_tests
