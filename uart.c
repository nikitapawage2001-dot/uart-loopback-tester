#define _DEFAULT_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h>
#include <time.h>
#include <poll.h>

static long long milliseconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static int exchange(int fd) {
    const unsigned char pattern[] = {0x00, 0x55, 0xaa, 0xff, 0x0d, 0x0a};
    unsigned char rx[sizeof pattern];
    size_t sent = 0, received = 0;
    long long deadline = milliseconds() + 1000;
    while (received < sizeof rx) {
        int sending = sent < sizeof pattern;
        struct pollfd port = {fd, sending ? POLLOUT : POLLIN, 0};
        long long left = deadline - milliseconds();
        int ready = left > 0 ? poll(&port, 1, (int)left) : 0;
        if (ready < 0) { perror("poll"); return 1; }
        if (!ready) {
            fprintf(stderr, "Timeout after %zu bytes received\n", received);
            return 2;
        }
        ssize_t n = sending ? write(fd, pattern + sent, sizeof pattern - sent)
                            : read(fd, rx + received, sizeof rx - received);
        if (n < 0) { perror("serial I/O"); return 1; }
        if (!n) { fputs("Port closed\n", stderr); return 1; }
        if (sending) sent += (size_t)n;
        else received += (size_t)n;
    }
    for (size_t i = 0; i < sizeof rx; ++i) {
        if (rx[i] != pattern[i]) {
            fprintf(stderr, "Mismatch at byte %zu, expected %02X, got %02X\n",
                    i, pattern[i], rx[i]);
            return 3;
        }
    }
    puts("PASS - all 6 bytes matched");
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "Usage: %s DEVICE\n", argv[0]); return 1; }
    int fd = open(argv[1], O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) { perror(argv[1]); return 1; }
    struct termios saved;
    if (tcgetattr(fd, &saved)) { perror("tcgetattr"); close(fd); return 1; }
    struct termios cfg = saved;
    cfmakeraw(&cfg);
    cfg.c_cflag &= ~(CSTOPB | CRTSCTS);
    cfg.c_cflag |= CLOCAL | CREAD;
    if (cfsetspeed(&cfg, B115200) || tcsetattr(fd, TCSANOW, &cfg)) {
        perror("configure"); close(fd); return 1;
    }
    int result = 1;
    if (tcflush(fd, TCIFLUSH)) perror("tcflush");
    else result = exchange(fd);
    if (tcsetattr(fd, TCSANOW, &saved)) { perror("restore"); result = 1; }
    close(fd);
    return result;
}
