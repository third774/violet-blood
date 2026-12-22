// Violet Blood: one native adapter for all apps. ARM64 Linux ABI.
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

enum { W = 720, H = 1600 };
static uint32_t *pixels;
static int done;
static int64_t epoch;
extern int vb_step(int state, int kind, int x, int y);

static void span(int y, int64_t left, int64_t right, unsigned rgb) {
    if (left < 0) left = 0;
    if (right > W) right = W;
    for (int64_t x = left; x < right; ++x)
        pixels[y * W + x] = 0xff000000u | rgb;
}

void vb_rect(int x, int y, int w, int h, int rgb) {
    if (w <= 0 || h <= 0) return;
    for (int row = y < 0 ? 0 : y; row < H && row < (int64_t)y + h; ++row)
        span(row, x, (int64_t)x + w, rgb);
}

void vb_disc(int x, int y, int r, int rgb) {
    if (r < 0 || r > 4096) return;
    int dx = r;
    for (int dy = 0; dy <= r; ++dy) {
        while (dx * dx + dy * dy > r * r) --dx;
        int64_t top = (int64_t)y - dy, bottom = (int64_t)y + dy;
        int64_t l = (int64_t)x - dx, end = (int64_t)x + dx + 1;
        if (top >= 0 && top < H) span((int)top, l, end, rgb);
        if (dy && bottom >= 0 && bottom < H) span((int)bottom, l, end, rgb);
    }
}

static int64_t now_ms(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return 0;
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
int vb_millis(void) { return (int)((now_ms() - epoch) & INT32_MAX); }
void vb_quit(void) { done = 1; }

// One private four-byte file per slot, named after the installation ID.
static int storage(int slot, int *value, int save) {
    if (slot < 0 || slot > 9) return -1;
    char path[] = "/data/" VB_NAME ".0";
    path[sizeof(path)-2] = '0' + slot;
    int fd = open(path, save ? O_WRONLY | O_CREAT | O_TRUNC : O_RDONLY, 0600);
    if (fd < 0) return -1;
    ssize_t n = save ? write(fd, value, 4) : read(fd, value, 4);
    return close(fd) == 0 && n == 4 ? 0 : -1;
}
int vb_load(int slot, int fallback) {
    int v;
    return storage(slot, &v, 0) == 0 ? v : fallback;
}
int vb_save(int slot, int value) { return storage(slot, &value, 1); }

int main(void) {
    int screen = open("/dev/violet/screen", O_RDWR);
    unsigned info[6] = {0};
    if (screen < 0 || ioctl(screen, 0x5601, info) || info[0] != W ||
        info[1] != H || info[5] < W * H * 4) return 1;
    pixels = mmap(NULL, info[5], PROT_READ | PROT_WRITE, MAP_SHARED, screen, 0);
    if (pixels == MAP_FAILED) return 2;
    struct pollfd input = { .fd = open("/dev/violet/events", O_RDONLY), .events = POLLIN };
    if (input.fd < 0) return 3;
    unsigned rect[6] = {0,0,W,H,0,0};
    epoch = now_ms();
    int state = vb_step(0, -1, 0, 0);
    int64_t next = epoch;
    while (!done) {
        int64_t now = now_ms();
        if (now >= next) {
            state = vb_step(state, 0, 0, 0);
            if (write(screen, rect, sizeof rect) != sizeof rect) return 4;
            next = now + 33;
        }
        if (done) break;
        int ready = poll(&input, 1, (int)(next - now));
        if (ready < 0 && errno == EINTR) continue;
        if (ready < 0 || (input.revents & (POLLERR | POLLHUP | POLLNVAL))) return 5;
        if (input.revents & POLLIN) {
            struct { uint64_t time; uint16_t kind, code; int x,y,value; } event;
            if (read(input.fd, &event, sizeof event) != sizeof event) return 6;
            if (event.kind >= 1 && event.kind <= 3 && (unsigned)event.x < W && (unsigned)event.y < H)
                state = vb_step(state, event.kind, event.x, event.y);
        }
    }
    return 0;
}
