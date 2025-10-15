#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/time.h>

#define ESC "\x1b"
#define HIDE_CURSOR ESC "[?25l"
#define SHOW_CURSOR ESC "[?25h"
#define RESET_COLOR ESC "[0m"

#define FRAME_DELAY_US 60000  // 60ms ~ 16fps

// Restore terminal cursor and exit
static void restore_terminal(int sig) {
    (void)sig;
    write(STDOUT_FILENO, RESET_COLOR SHOW_CURSOR "\n", 13);
    exit(0);
}

// Initialize signal handlers
void setup_signal_handlers() {
    signal(SIGINT, restore_terminal);
    signal(SIGTERM, restore_terminal);
}

// Get terminal dimensions
void get_terminal_size(int *rows, int *cols) {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        *rows = 24;
        *cols = 80;
    } else {
        *rows = w.ws_row;
        *cols = w.ws_col;
    }
}

// Calculate color based on sine functions
int calculate_color(double x, double y, double t) {
    double v = sin(x + t) + sin(y * 1.3 - t * 0.7) + sin((x + y) * 0.5 + t * 0.3);
    int color = (int)((v + 3.0) / 6.0 * 230.0) + 16;
    if (color < 16) return 16;
    if (color > 231) return 231;
    return color;
}

// Append formatted data to buffer
int append(char *buf, int max_len, int pos, const char *fmt, ...) {
    if (pos >= max_len) return pos;
    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(buf + pos, max_len - pos, fmt, args);
    va_end(args);
    return (written > 0) ? pos + written : pos;
}

int main(int argc, char *argv[]) {
    int rows, cols;
    get_terminal_size(&rows, &cols);
    cols /= 2;  // Each "pixel" is two spaces wide

    setup_signal_handlers();
    srand((unsigned)time(NULL));
    write(STDOUT_FILENO, HIDE_CURSOR, 6);

    double t = 0.0;
    char buffer[8192];

    while (1) {
        int pos = 0;
        pos = append(buffer, sizeof(buffer), pos, ESC "[H"); // Move cursor to home

        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < cols; ++x) {
                double nx = (double)x / cols * 6.0;
                double ny = (double)y / rows * 6.0;
                int color = calculate_color(nx, ny, t);
                pos = append(buffer, sizeof(buffer), pos, ESC "[48;5;%dm  ", color);
            }
            pos = append(buffer, sizeof(buffer), pos, RESET_COLOR "\n");
        }

        write(STDOUT_FILENO, buffer, pos);
        t += 0.08;
        usleep(FRAME_DELAY_US);
    }

    restore_terminal(0);
    return 0;
}
