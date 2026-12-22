#define _DEFAULT_SOURCE
#include <poll.h>
#include <pty.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum scenario { SPLIT_ECHO = 0, TIMEOUT = 2, CORRUPT = 3 };

/* Act as the device connected to the other end of the serial port. */
static int simulate_device(int master, enum scenario test)
{
    const unsigned char expected[] = {0x00, 0x55, 0xaa, 0xff, 0x0d, 0x0a};
    unsigned char data[sizeof expected];
    size_t used = 0;
    while (used < sizeof data) {
        struct pollfd port = {master, POLLIN, 0};
        if (poll(&port, 1, 2000) <= 0)
            return 0;
        ssize_t n = read(master, data + used, sizeof data - used);
        if (n <= 0)
            return 0;
        used += (size_t)n;
    }
    if (memcmp(data, expected, sizeof data) != 0)
        return 0;

    /* Send two bytes first. A timeout test deliberately stops here. */
    if (write(master, data, 2) != 2)
        return 0;
    if (test == TIMEOUT)
        return 1;

    usleep(20000);
    if (test == CORRUPT)
        data[2] ^= 1;
    return write(master, data + 2, 4) == 4;
}

static int same_settings(const struct termios *a, const struct termios *b)
{
    return a->c_iflag == b->c_iflag && a->c_oflag == b->c_oflag &&
           a->c_cflag == b->c_cflag && a->c_lflag == b->c_lflag &&
           cfgetispeed(a) == cfgetispeed(b) && cfgetospeed(a) == cfgetospeed(b) &&
           memcmp(a->c_cc, b->c_cc, sizeof a->c_cc) == 0;
}

static int run_test(enum scenario test, const char *name)
{
    int master, slave, status;
    struct termios before, after;
    if (openpty(&master, &slave, NULL, NULL, NULL) < 0) {
        perror("openpty");
        return 0;
    }
    int ok = 0;
    char *path = ttyname(slave);
    if (!path || tcgetattr(slave, &before) < 0)
        goto cleanup;

    /* Run the actual UART program on the virtual serial port. */
    pid_t child = fork();
    if (child < 0) {
        perror("fork");
        goto cleanup;
    }
    if (child == 0) {
        close(master);
        close(slave);
        alarm(3);
        execl("./uart", "uart", path, (char *)NULL);
        perror("execl");
        _exit(127);
    }

    int valid = simulate_device(master, test);
    ok = waitpid(child, &status, 0) == child && valid &&
         WIFEXITED(status) && WEXITSTATUS(status) == (int)test &&
         tcgetattr(slave, &after) == 0 && same_settings(&before, &after);
cleanup:
    close(master);
    close(slave);
    printf("%s - %s\n", ok ? "PASS" : "FAIL", name);
    return ok;
}

int main(void)
{
    int passed = run_test(SPLIT_ECHO, "split echo");
    passed += run_test(CORRUPT, "corrupted byte detected");
    passed += run_test(TIMEOUT, "partial reply timed out");
    printf("%d/3 tests passed\n", passed);
    return passed == 3 ? 0 : 1;
}
