// Tests of the network share (src/net-share) on Linux: scripts/net-share-test.sh builds and runs them, in
// Docker on a Mac. The library is the PS3's, unchanged; its file calls are reached the way a PS3 program
// reaches them, through newlib's table (host_calls.h). Two servers answer: the real ps3netsrv, built from
// its source, on a generated share (make_share.py), and fake_server.py, which breaks one thing per mode.
//
//   ns_tests [--order net-first|other-first] [TEST-NAME]
//
// NS_SRV: the ps3netsrv program. NS_FAKE: fake_server.py. NS_SHARE: the share's folder.
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <sys/syscalls.h>
#include "ps3_net_share.h"
#include "net_share.h"
#include "ns_port.h"
#include "host_calls.h"
#include "host_syscalls.h"
#include "other_hook.h"

#define ROOT "/ps3net:"

static const char *g_srv, *g_fake, *g_share;
// Below the ports Linux gives to outgoing connections (32768 and up): one of those, left over from an earlier
// test's connection, would keep a server from listening
static int g_port = 21000;
static pid_t g_pid;
static int g_keep_stdin = -1;
static int g_failed, g_test_failed;
static const char* g_only;

// ---- reporting ----

static void fail(const char* file, int line, const char* fmt, ...) {
    va_list ap;
    g_test_failed++;
    fprintf(stderr, "      %s:%d: ", file, line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}
#define CHECK(cond, ...) \
    do {                 \
        if (!(cond)) fail(__FILE__, __LINE__, __VA_ARGS__); \
    } while (0)

static double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

// ---- the servers ----

static void server_stop(void) {
    if (g_pid > 0) {
        kill(g_pid, SIGKILL);
        waitpid(g_pid, NULL, 0);
    }
    if (g_keep_stdin >= 0) close(g_keep_stdin);
    g_pid = 0;
    g_keep_stdin = -1;
}

static int raw_connect(int port) {
    struct sockaddr_in sa = {0};
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, (struct sockaddr*)&sa, sizeof(sa)) < 0) {
        close(s);
        return -1;
    }
    return s;
}

// Starts a server on port: the real one on the share, or the fake one in a mode. Returns when it listens.
static void server_start_on(bool real, const char* mode, int port) {
    int in[2], out[2];
    char num[16];
    server_stop();
    snprintf(num, sizeof(num), "%d", port);
    if (pipe(in) || pipe(out)) abort();
    if (!(g_pid = fork())) {
        dup2(in[0], 0);
        dup2(out[1], 1);
        close(in[1]);
        close(out[0]);
        if (real) {
            int log = open("/tmp/ps3netsrv.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
            dup2(log, 1);
            dup2(log, 2);
            execl(g_srv, g_srv, g_share, num, (char*)NULL);
        } else
            execlp("python3", "python3", "-I", g_fake, mode, num, (char*)NULL);
        _exit(127);
    }
    close(in[0]);
    close(out[1]);
    g_keep_stdin = in[1];   // the real server reads its input when it fails: kept open
    if (real) {
        double until = now_s() + 10;
        int s = -1;
        while (now_s() < until && (s = raw_connect(port)) < 0) usleep(20000);
        if (s < 0) {
            fprintf(stderr, "ps3netsrv did not start on port %d; its output:\n", port);
            fflush(stderr);
            if (system("tail -n 20 /tmp/ps3netsrv.log >&2")) {}
            exit(2);
        }
        close(s);
        usleep(50000);
    } else {
        char line[16] = "";
        if (read(out[0], line, 5) != 5 || strncmp(line, "ready", 5)) {
            fprintf(stderr, "fake_server.py %s did not start\n", mode);
            exit(2);
        }
    }
    close(out[0]);
}

// A server on a new port, and the library set to it with a 1 s timeout
static void serve(bool real, const char* mode) {
    server_start_on(real, mode, ++g_port);
    ps3_net_share_configure("", 0, 0);
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 1);
}

// ---- file contents (as make_share.py and fake_server.py write them) ----

static uint32_t fnv(const char* path) {
    uint32_t h = 0x811C9DC5u;
    for (; *path; path++) h = (h ^ (uint8_t)*path) * 0x01000193u;
    return h;
}

static bool pattern_ok(const char* share_path, uint64_t offset, const uint8_t* buf, size_t n) {
    uint64_t seed = (uint64_t)fnv(share_path) << 32;
    size_t i;
    for (i = 0; i < n; i++) {
        uint64_t at = offset + i;
        uint64_t word = seed | ((at / 8) & 0xFFFFFFFFu);
        if (buf[i] != (uint8_t)(word >> (8 * (7 - at % 8)))) return false;
    }
    return true;
}

// Reads len bytes at offset of an open file and checks them: the bytes read, or -1
static long read_check(int fd, const char* share_path, uint64_t offset, size_t len) {
    uint8_t* buf = malloc(len ? len : 1);
    long got;
    if (t_lseek(fd, (int64_t)offset, SEEK_SET) != (int64_t)offset) {
        free(buf);
        return -2;
    }
    got = t_read(fd, buf, len);
    if (got > 0 && !pattern_ok(share_path, offset, buf, (size_t)got)) got = -3;   // wrong data: the worst
    free(buf);
    return got;
}

static int open_share(const char* share_path) {
    char path[2048];
    snprintf(path, sizeof(path), ROOT "%s", share_path);
    return t_open(path, O_RDONLY);
}

// Counts the files below a folder of the share whose name ends in ext; -1 when a folder could not be opened
static int count_tree(const char* dir, const char* ext, int* failed_dirs) {
    DIR* d = t_opendir(dir);
    struct dirent* e;
    int n = 0;
    if (!d) {
        if (failed_dirs) (*failed_dirs)++;
        return 0;
    }
    while ((e = t_readdir(d))) {
        char path[2048];
        size_t len = strlen(e->d_name), el = strlen(ext);
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        if (e->d_type == DT_DIR)
            n += count_tree(path, ext, failed_dirs);
        else if (len >= el && !strcmp(e->d_name + len - el, ext))
            n++;
    }
    t_closedir(d);
    return n;
}

static int count_dir(const char* dir, bool* has, const char* name) {
    DIR* d = t_opendir(dir);
    struct dirent* e;
    int n = 0;
    if (has) *has = false;
    if (!d) return -1;
    while ((e = t_readdir(d))) {
        n++;
        if (has && !strcmp(e->d_name, name)) *has = true;
    }
    t_closedir(d);
    return n;
}

// ---- the tests ----

static void test_no_contact_before_use(void) {
    unsigned long before = ns_port_connects;
    struct stat st;
    serve(true, NULL);
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 3);
    CHECK(ps3_net_share_enabled(), "a server is set");
    CHECK(ps3_net_share_handles(ROOT "/two/a.bin") && ps3_net_share_handles(ROOT), "share paths are taken");
    CHECK(!ps3_net_share_handles("/ps3net") && !ps3_net_share_handles("/ps3net:x/a") && !ps3_net_share_handles("/dev_hdd0/x"),
          "other paths are not");
    CHECK(t_stat("/tmp", &st) == 0, "another path still works");
    CHECK(ns_port_connects == before, "setting the server connected %lu times", ns_port_connects - before);
    CHECK(t_stat(ROOT "/two/a.bin", &st) == 0 && st.st_size == 3 << 20, "first use works");
    CHECK(ns_port_connects == before + 1, "first use connected once, not %lu times", ns_port_connects - before);
}

static void two_files(bool real) {
    static const size_t sizes[] = {1, 7, 4096, 65536, 65537, 200000, 13};
    const char* a = real ? "/two/a.bin" : "/a.bin";
    const char* b = real ? "/two/b.bin" : "/b.bin";
    unsigned long before;
    int fa, fb, i;
    serve(real, "ok");
    fa = open_share(a);
    fb = open_share(b);
    CHECK(fa >= 0 && fb >= 0, "both open (%d %d, errno %d)", fa, fb, t_errno);
    before = ns_port_connects;
    srand(1);
    for (i = 0; i < 60; i++) {
        size_t len = sizes[i % 7];
        uint64_t off_a = (uint64_t)rand() % ((3 << 20) - 200000), off_b = (uint64_t)rand() % ((3 << 20) - 200000);
        CHECK(read_check(fa, a, off_a, len) == (long)len, "round %d: first file, %zu bytes at %llu", i, len, (unsigned long long)off_a);
        CHECK(read_check(fb, b, off_b, len) == (long)len, "round %d: second file, %zu bytes at %llu", i, len, (unsigned long long)off_b);
    }
    CHECK(ns_port_connects == before, "all over one connection (%lu more)", ns_port_connects - before);
    t_close(fa);
    t_close(fb);
}
static void test_two_files_real(void) { two_files(true); }
static void test_two_files_fake(void) { two_files(false); }

static void test_stat_list_scan_while_open(void) {
    struct stat st;
    sysFSStat fst;
    s32 ret = -1, dfd = -1;
    int fd, n, failed = 0;
    serve(true, NULL);
    fd = open_share("/two/a.bin");
    CHECK(read_check(fd, "/two/a.bin", 0, 100000) == 100000, "first read");
    CHECK(t_stat(ROOT "/two/b.bin", &st) == 0 && st.st_size == 3 << 20 && S_ISREG(st.st_mode), "stat of another file");
    CHECK(read_check(fd, "/two/a.bin", 100000, 100000) == 100000, "read after a stat");
    CHECK(count_dir(ROOT "/ROMS/snes", NULL, NULL) == 13, "a listing");
    CHECK(read_check(fd, "/two/a.bin", 200000, 100000) == 100000, "read after a listing");
    n = count_tree(ROOT "/ROMS", ".sfc", &failed);
    CHECK(n == 22 && !failed, "a scan found %d of 22", n);
    CHECK(read_check(fd, "/two/a.bin", 300000, 100000) == 100000, "read after a scan");
    CHECK(ps3_net_fs_stat(ROOT "/two", &fst, &ret) && ret == 0 && (fst.st_mode & S_IFDIR), "sysFs stat of a folder");
    CHECK(ps3_net_fs_opendir(ROOT "/two", &dfd, &ret) && ret == 0, "sysFs opendir");
    for (n = 0;; n++) {
        sysFSDirent e;
        u64 nread = 0;
        if (!ps3_net_fs_readdir(dfd, &e, &nread, &ret) || !nread) break;
    }
    CHECK(n == 5, "sysFs readdir gave %d of 5", n);
    CHECK(ps3_net_fs_closedir(dfd, &ret), "sysFs closedir");
    CHECK(!ps3_net_fs_stat("/dev_hdd0/x", &fst, &ret) && !ps3_net_fs_closedir(3, &ret), "sysFs calls leave other paths alone");
    CHECK(read_check(fd, "/two/a.bin", 400000, 100000) == 100000, "read after the sysFs calls");
    t_close(fd);
}

// The reply to the second read comes 2.5 s late, with a 1 s timeout. Every read must be right or fail.
static void test_late_reply(void) {
    int fd, i, wrong = 0, errors = 0;
    double t;
    serve(false, "stale");
    fd = open_share("/x.bin");
    CHECK(read_check(fd, "/x.bin", 0, 4096) == 4096, "first read");
    t = now_s();
    CHECK(read_check(fd, "/x.bin", 1 << 20, 4096) == -1 && t_errno == EIO, "the late read fails");
    CHECK(now_s() - t < 1.5, "after one timeout, not %.1f s", now_s() - t);
    for (i = 0; i < 40; i++) {
        long got = read_check(fd, "/x.bin", (uint64_t)(i + 32) << 17, 4096);
        if (got == -3) wrong++;
        if (got == -1) errors++;
        usleep(100000);   // the late reply arrives somewhere in here
    }
    CHECK(wrong == 0, "%d reads returned another read's data", wrong);
    CHECK(errors == 0, "%d reads failed after the server was back", errors);
    t_close(fd);
}

static void test_server_restarted(void) {
    int fd, port;
    double t;
    serve(true, NULL);
    port = g_port;
    fd = open_share("/two/a.bin");
    CHECK(read_check(fd, "/two/a.bin", 0, 65536) == 65536, "read");
    server_stop();
    t = now_s();
    CHECK(read_check(fd, "/two/a.bin", 65536, 65536) == -1 && t_errno == EIO, "server stopped: the read fails");
    CHECK(now_s() - t < 1.5, "within one timeout, not %.1f s", now_s() - t);
    server_start_on(true, NULL, port);
    ps3_net_share_wake();
    CHECK(read_check(fd, "/two/a.bin", 65536, 65536) == 65536, "server started again: the same file goes on");
    t_close(fd);
}

// Another program on the console (webMAN) connects to the same server: the server closes our connection.
static void test_kicked_by_same_address(void) {
    unsigned long errors, connects;
    int fd, other;
    serve(true, NULL);
    fd = open_share("/two/a.bin");
    CHECK(read_check(fd, "/two/a.bin", 0, 65536) == 65536, "read");
    errors = ps3_net_share_errors();
    connects = ns_port_connects;
    other = raw_connect(g_port);
    usleep(200000);
    CHECK(read_check(fd, "/two/a.bin", 65536, 65536) == 65536, "the read after being cut off is right");
    CHECK(ns_port_connects == connects + 1, "over one new connection (%lu)", ns_port_connects - connects);
    CHECK(ps3_net_share_errors() == errors, "and counts as no error");
    close(other);
    t_close(fd);
}

static void test_file_changed(void) {
    char real_path[1024], cmd[1200];
    int fd, fb;
    serve(true, NULL);
    snprintf(real_path, sizeof(real_path), "%s/two/change.bin", g_share);
    snprintf(cmd, sizeof(cmd), "cp '%s/two/a.bin' '%s'", g_share, real_path);
    CHECK(system(cmd) == 0, "copy");
    fd = open_share("/two/change.bin");
    fb = open_share("/two/b.bin");
    CHECK(fd >= 0 && fb >= 0, "open");
    // a.bin's pattern: the copy has its bytes
    CHECK(read_check(fd, "/two/a.bin", 0, 4096) == 4096, "read before the change");
    snprintf(cmd, sizeof(cmd), "truncate -s 1000000 '%s'", real_path);
    CHECK(system(cmd) == 0, "truncate");
    CHECK(read_check(fb, "/two/b.bin", 0, 4096) == 4096, "another file is read");
    CHECK(read_check(fd, "/two/a.bin", 1 << 17, 4096) == -1 && t_errno == EIO, "the changed file reads as an error");
    CHECK(read_check(fd, "/two/a.bin", 0, 4096) == -1, "and stays one");
    CHECK(read_check(fb, "/two/b.bin", 4096, 4096) == 4096, "the other file goes on");
    t_close(fd);
    // The same when only the date changed, noticed after the connection was made anew
    fd = open_share("/two/change.bin");
    CHECK(read_check(fd, "/two/a.bin", 0, 4096) == 4096, "open again: reads");
    snprintf(cmd, sizeof(cmd), "touch -d '2001-01-01' '%s'", real_path);
    CHECK(system(cmd) == 0, "touch");
    ps3_net_share_close();
    CHECK(read_check(fd, "/two/a.bin", 1 << 17, 4096) == -1 && t_errno == EIO, "a new date reads as an error");
    t_close(fd);
    t_close(fb);
    unlink(real_path);
}

static void test_scan_22_games(void) {
    int fd, n, failed = 0;
    serve(true, NULL);
    fd = open_share("/two/a.bin");
    CHECK(read_check(fd, "/two/a.bin", 0, 4096) == 4096, "a file is open and read");
    n = count_tree(ROOT "/ROMS/snes", ".sfc", &failed);
    CHECK(n == 22 && failed == 0, "found %d of 22 games, %d folders failed", n, failed);
    t_close(fd);
}

// The connection breaks in the middle of a scan: the folders that fail look empty, so the count of errors
// is what tells the scan that its result is not whole.
static void test_scan_cut(void) {
    unsigned long before;
    DIR* d;
    struct dirent* e;
    int found = 0, failed = 0;
    serve(true, NULL);
    before = ps3_net_share_errors();
    d = t_opendir(ROOT "/ROMS/snes");
    CHECK(d != NULL, "top folder");
    server_stop();
    while (d && (e = t_readdir(d))) {
        char path[2048];
        snprintf(path, sizeof(path), ROOT "/ROMS/snes/%s", e->d_name);
        if (e->d_type == DT_DIR)
            found += count_tree(path, ".sfc", &failed);
        else
            found++;
    }
    if (d) t_closedir(d);
    CHECK(found == 10 && failed == 3, "the scan saw %d games and %d failed folders (10 and 3)", found, failed);
    CHECK(ps3_net_share_errors() > before, "the errors were counted");
    CHECK(ps3_net_share_last_error() == PS3_NET_SHARE_REFUSED || ps3_net_share_last_error() == PS3_NET_SHARE_LOST,
          "as a lost server (%d)", ps3_net_share_last_error());
}

static void test_big_folders(void) {
    struct stat st;
    bool has;
    int n;
    serve(true, NULL);
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 5);
    n = count_dir(ROOT "/many/4096", &has, "f04095.bin");
    CHECK(n == 4096 && has, "4,096 entries: %d", n);
    CHECK(!ps3_net_share_listing_cut(), "and known to be all");
    n = count_dir(ROOT "/many/5000", &has, "f04999.bin");
    CHECK(n == 5000 && has, "5,000 entries: %d", n);
    CHECK(!ps3_net_share_listing_cut(), "and known to be all");
    CHECK(t_stat(ROOT "/many/5000/f02500.bin", &st) == 0 && S_ISREG(st.st_mode), "stat from the listing");
    CHECK(t_stat(ROOT "/many/5000/nothing.bin", &st) == -1 && t_errno == ENOENT, "stat of a name the listing lacks");
    // 4,095 files and a link to nothing: 4,096 entries, the link among them
    n = count_dir(ROOT "/many/4095", &has, "broken");
    CHECK(n == 4096 && has, "4,095 files and a broken link: %d", n);
    n = count_dir(ROOT "/links", &has, "zlast.bin");
    CHECK(n == 3 && has, "a broken link does not end a listing: %d of 3", n);
}

static void test_big_file(void) {
    const char* p = "/big/five.bin";
    struct stat st;
    uint8_t buf[200];
    int fd;
    serve(true, NULL);
    fd = open_share(p);
    CHECK(fd >= 0, "open");
    CHECK(t_fstat(fd, &st) == 0 && st.st_size == 5LL << 30, "5 GiB (%lld)", (long long)st.st_size);
    CHECK(read_check(fd, p, 0, 65536) == 65536, "the start");
    CHECK(read_check(fd, p, 0x7FFF0000ull, 65536) == 65536, "up to 2 GiB");
    CHECK(read_check(fd, p, 0xFFFF0000ull, 65536) == 65536, "up to 4 GiB");
    CHECK(read_check(fd, p, 0xFFFFF000ull, 8192) == 8192, "across 4 GiB");
    CHECK(read_check(fd, p, 0x100000000ull, 65536) == 65536, "past 4 GiB");
    CHECK(read_check(fd, p, 0x13FFF0000ull, 65536) == 65536, "the last 64 KiB");
    CHECK(t_lseek(fd, -100, SEEK_END) == (5LL << 30) - 100, "seek from the end");
    CHECK(t_read(fd, buf, 200) == 100 && pattern_ok(p, (5ull << 30) - 100, buf, 100), "the last 100 bytes, of 200 asked");
    CHECK(t_read(fd, buf, 200) == 0, "then the end");
    CHECK(t_lseek(fd, 6LL << 30, SEEK_SET) == 6LL << 30 && t_read(fd, buf, 10) == 0, "nothing past the end");
    CHECK(t_lseek(fd, -1, SEEK_SET) == -1 && t_errno == EINVAL, "no position below zero");
    t_close(fd);
}

// One broken thing per mode: each must end as an error (or as right data) within the 1 s timeout
static void hostile_read(const char* mode) {
    double t;
    long got;
    int fd;
    serve(false, mode);
    fd = open_share("/x.bin");
    CHECK(fd >= 0, "%s: open (errno %d)", mode, t_errno);
    t = now_s();
    got = read_check(fd, "/x.bin", 4096, 4096);
    CHECK(got == -1 && t_errno == EIO, "%s: the read gave %ld, not an error", mode, got);
    CHECK(now_s() - t < 1.6, "%s: took %.1f s", mode, now_s() - t);
    t_close(fd);
}

static void hostile_open(const char* mode) {
    double t = 0;
    int fd;
    serve(false, mode);
    t = now_s();
    fd = open_share("/x.bin");
    CHECK(fd == -1, "%s: open succeeded", mode);
    CHECK(now_s() - t < 1.6, "%s: took %.1f s", mode, now_s() - t);
    if (fd >= 0) t_close(fd);
}

static void hostile_dir(const char* mode, double limit) {
    double t;
    DIR* d;
    serve(false, mode);
    t = now_s();
    d = t_opendir(ROOT "/dir");
    CHECK(d == NULL, "%s: the folder opened", mode);
    CHECK(now_s() - t < limit, "%s: took %.1f s", mode, now_s() - t);
    if (d) t_closedir(d);
}

static void test_hostile_replies(void) {
    struct stat st;
    bool has;
    double t;
    int n;
    hostile_read("toomany");
    hostile_read("neg");
    hostile_read("min");
    hostile_read("zero");
    hostile_read("half");
    hostile_read("drip");
    hostile_open("hugesize");
    hostile_open("negsize");
    hostile_open("closeopen");
    hostile_open("shortstat");
    hostile_open("statneg");
    hostile_open("mute");
    hostile_open("off");
    hostile_dir("dirneg", 1.6);
    hostile_dir("dircount", 1.6);
    hostile_dir("dirhalf", 1.6);
    // A long listing may take its length at 256 KiB a second on top: 0.8 s for these 400 entries
    hostile_dir("dirdrip", 2.6);

    serve(false, "dirnames");
    n = count_dir(ROOT "/dir", &has, "ok2");
    CHECK(n == 3 && has, "names that cannot be: %d entries left of the 3 good ones", n);
    CHECK(t_stat(ROOT "/dir/../x.bin", &st) == -1 && t_errno == ENOENT, "a path with .. is refused");
    CHECK(open_share("/***PS3***/x") == -1, "and so is the server's disc image prefix");

    serve(false, "v2long");
    n = count_dir(ROOT "/dir", &has, "r4095");
    CHECK(n == 4096 && has && ps3_net_share_listing_cut(), "a 65,535-byte name: the %d entries of the first listing, marked as cut", n);

    serve(false, "v2names");
    n = count_dir(ROOT "/dir", &has, "good2");
    CHECK(n == 4098 && has, "bad names entry by entry: %d of 4,098", n);

    serve(false, "v2stop");
    n = count_dir(ROOT "/dir", &has, "v000003");
    CHECK(n == 4099 && has && ps3_net_share_listing_cut(), "a listing that stops early: %d of 4,099, marked as cut", n);

    serve(false, "v2endless");
    t = now_s();
    n = count_dir(ROOT "/dir", &has, "v000001");
    CHECK(n == NS_DIR_LIMIT && ps3_net_share_listing_cut(), "a listing without end: %d entries, marked as cut", n);
    CHECK(now_s() - t < 11.5, "took %.1f s", now_s() - t);
}

static void test_ten_failed_opens(void) {
    unsigned long before;
    double t;
    int i, fd;
    // A computer that is switched off: connections time out
    serve(false, "off");
    before = ns_port_connects;
    t = now_s();
    for (i = 0; i < 10; i++) {
        fd = open_share("/x.bin");
        CHECK(fd == -1 && t_errno == EIO, "open %d failed (%d, errno %d)", i, fd, t_errno);
    }
    CHECK(now_s() - t < 1.5 && now_s() - t > 0.9, "ten failed opens took %.2f s, one timeout is 1 s", now_s() - t);
    CHECK(ns_port_connects == before + 1, "and %lu connection attempts", ns_port_connects - before);
    CHECK(ps3_net_share_last_error() == PS3_NET_SHARE_UNREACHABLE, "reported as unreachable (%d)", ps3_net_share_last_error());
    // No server on the port: refused at once
    server_stop();
    ps3_net_share_configure("127.0.0.1", (unsigned)++g_port, 1);
    before = ns_port_connects;
    t = now_s();
    for (i = 0; i < 10; i++) CHECK(open_share("/x.bin") == -1, "open %d", i);
    CHECK(now_s() - t < 0.5 && ns_port_connects == before + 1, "ten refused opens: %.2f s, %lu attempts", now_s() - t,
          ns_port_connects - before);
    CHECK(ps3_net_share_last_error() == PS3_NET_SHARE_REFUSED, "reported as refused (%d)", ps3_net_share_last_error());
    // The server comes up: still failing fast until the back-off is over or the user acts
    server_start_on(true, NULL, g_port);
    CHECK(open_share("/two/a.bin") == -1 && ns_port_connects == before + 1, "inside the back-off: no attempt");
    ps3_net_share_wake();
    fd = open_share("/two/a.bin");
    CHECK(fd >= 0, "after the user's action: connects");
    t_close(fd);
}

struct reader {
    const char* path;
    int errors;
    bool scan;
    size_t step;
};

static void* reader_thread(void* arg) {
    struct reader* r = arg;
    int round;
    if (r->scan) {
        for (round = 0; round < 20; round++)
            if (count_tree(ROOT "/ROMS/snes", ".sfc", NULL) != 22) r->errors++;
        return NULL;
    }
    for (round = 0; round < 3; round++) {
        int fd = open_share(r->path);
        uint64_t at = 0;
        size_t step = r->step + (size_t)round * 30011;
        if (fd < 0) {
            r->errors++;
            continue;
        }
        while (at < (3u << 20)) {
            size_t len = (3u << 20) - at < step ? (3u << 20) - at : step;
            if (read_check(fd, r->path, at, len) != (long)len) r->errors++;
            at += len;
        }
        t_close(fd);
    }
    return NULL;
}

static void two_threads(bool real) {
    // The real server sends a reply in two parts, which costs a small read tens of milliseconds (see the
    // speed test): fewer, longer reads there
    size_t step = real ? 20000 : 1000;
    struct reader r[3] = {{real ? "/two/a.bin" : "/a.bin", 0, false, step}, {real ? "/two/b.bin" : "/b.bin", 0, false, step}, {NULL, 0, true, 0}};
    pthread_t th[3];
    int i, n = real ? 3 : 2;
    serve(real, "ok");
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 5);
    for (i = 0; i < n; i++) pthread_create(&th[i], NULL, reader_thread, &r[i]);
    for (i = 0; i < n; i++) pthread_join(th[i], NULL);
    CHECK(r[0].errors == 0 && r[1].errors == 0, "two threads, two files: %d and %d wrong reads", r[0].errors, r[1].errors);
    if (real) CHECK(r[2].errors == 0, "a third thread scanning meanwhile: %d wrong scans", r[2].errors);
}
static void test_two_threads_real(void) { two_threads(true); }
static void test_two_threads_fake(void) { two_threads(false); }

// ---- disc images: windows, reading ahead, a server that goes away ----

#define SECTOR 2352

struct disc {
    const char* path;   // on the share
    const char* pattern;   // the file whose bytes it has (itself, or the file it is a copy of)
    int fd;
    uint64_t at;
    int wrong, failed;
    double longest;   // the longest read, s
};

static bool disc_open(struct disc* d, const char* path, uint64_t at) {
    memset(d, 0, sizeof(*d));
    d->path = d->pattern = path;
    d->at = at;
    d->fd = open_share(path);
    return d->fd >= 0;
}

// The next sector, as the PlayStation core reads it: a seek and a read of 2,352 bytes. 1 when it was read
// and is right.
static int disc_next(struct disc* d) {
    double t = now_s();
    long got = read_check(d->fd, d->pattern, d->at, SECTOR);
    t = now_s() - t;
    if (t > d->longest) d->longest = t;
    if (got == -3) d->wrong++;
    if (got != SECTOR) {
        d->failed++;
        return 0;
    }
    d->at += SECTOR;
    return 1;
}

// n sectors, one every pace_ms
static void disc_play(struct disc* d, int n, int pace_ms) {
    int i;
    for (i = 0; i < n; i++) {
        disc_next(d);
        usleep((useconds_t)pace_ms * 1000);
    }
}

static void test_read_ahead(void) {
    struct ns_counts c;
    struct disc d;
    double t;
    // 50 ms for each request: a reader that fetched its own pieces would wait that long every 28 sectors
    serve(false, "slow");
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 5);
    CHECK(disc_open(&d, "/a.bin", 1000 * SECTOR), "open");
    ns_counts_get(&c, true);
    disc_play(&d, 4, 4);
    d.longest = 0;
    t = now_s();
    disc_play(&d, 700, 4);   // 1.6 MiB, more than all the windows hold
    t = now_s() - t;
    ns_counts_get(&c, false);
    CHECK(d.failed == 0 && d.wrong == 0, "700 sectors: %d failed, %d wrong", d.failed, d.wrong);
    CHECK(c.waited <= 1, "the reader fetched %lu pieces itself (the first one only)", c.waited);
    CHECK(c.ahead >= 25, "the thread fetched %lu pieces", c.ahead);
    CHECK(d.longest < 0.030, "no read waited for the network: the longest took %.0f ms", d.longest * 1000);
    CHECK(t < 700 * 0.004 * 2 + 1.5, "at the reader's pace: %.1f s", t);
    printf("      700 sectors at one every 4 ms: %.2f s, longest read %.1f ms, %lu pieces ahead, %lu waited for\n", t,
           d.longest * 1000, c.ahead, c.waited);
    // A jump to the start of a piece, then on from there: the reader fetches that piece, and the 27 sectors
    // in it (108 ms) give the thread the time of two requests for the next one. No read waits after the first.
    d.at = (200000 * (uint64_t)SECTOR + 65535) / 65536 * 65536;
    ns_counts_get(&c, true);
    disc_play(&d, 2, 4);
    d.longest = 0;
    disc_play(&d, 200, 4);
    ns_counts_get(&c, false);
    CHECK(d.failed == 0 && d.wrong == 0, "after a jump: %d failed, %d wrong", d.failed, d.wrong);
    CHECK(c.waited == 1 && d.longest < 0.030, "after a jump: %lu waits, longest %.0f ms", c.waited, d.longest * 1000);
    // A jump to three sectors before the end of a piece: the next piece is needed 12 ms later, sooner than
    // any request can bring it. The reader waits once more, for no longer than a request of its own would
    // take (50 ms here), and not again after that.
    d.at = (400000 * (uint64_t)SECTOR + 65535) / 65536 * 65536 - 3 * SECTOR;
    ns_counts_get(&c, true);
    d.longest = 0;
    disc_play(&d, 1, 4);
    CHECK(d.longest >= 0.045, "the jump itself waits for a piece: %.0f ms", d.longest * 1000);
    d.longest = 0;
    disc_play(&d, 12, 4);
    CHECK(d.longest < 0.050 + 0.040, "a jump to the end of a piece: the next wait took %.0f ms", d.longest * 1000);
    d.longest = 0;
    disc_play(&d, 200, 4);
    ns_counts_get(&c, false);
    CHECK(d.failed == 0 && d.wrong == 0, "a jump to the end of a piece: %d failed, %d wrong", d.failed, d.wrong);
    CHECK(c.waited <= 2 && d.longest < 0.030, "a jump to the end of a piece: %lu waits, longest %.0f ms after it",
          c.waited, d.longest * 1000);
    // The same through a buffer of 64 KiB, as stdio reads the image on the console: whole pieces, one in
    // every 60 ms
    {
        uint64_t at = 300000 * (uint64_t)SECTOR & ~(uint64_t)65535;
        double longest = 0, t0;
        int i, bad = 0;
        for (i = 0; i < 2; i++, at += 65536)
            if (read_check(d.fd, "/a.bin", at, 65536) != 65536) bad++;
        usleep(300000);
        ns_counts_get(&c, true);
        for (i = 0; i < 30; i++, at += 65536) {
            t0 = now_s();
            if (read_check(d.fd, "/a.bin", at, 65536) != 65536) bad++;
            if (now_s() - t0 > longest) longest = now_s() - t0;
            usleep(60000);
        }
        ns_counts_get(&c, false);
        CHECK(bad == 0, "whole pieces: %d wrong", bad);
        CHECK(c.waited == 0 && longest < 0.030, "whole pieces: %lu waits, longest %.0f ms", c.waited, longest * 1000);
    }
    // Back to where it was, read before: right again (from the server, the windows moved on)
    d.at = 1000 * SECTOR;
    disc_play(&d, 30, 1);
    CHECK(d.failed == 0 && d.wrong == 0, "read again: %d failed, %d wrong", d.failed, d.wrong);
    t_close(d.fd);
    usleep(100000);
    CHECK(ps3_net_share_memory() < 64 * 1024, "the windows are freed with the last file (%zu bytes held)",
          ps3_net_share_memory());
}

static void test_two_discs(void) {
    struct ns_counts c;
    struct disc a, b;
    int i;
    // A game's data track and a music track, read in turn
    serve(false, "slow");
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 5);
    CHECK(disc_open(&a, "/a.bin", 0) && disc_open(&b, "/b.bin", 5000 * SECTOR), "open");
    for (i = 0; i < 40; i++) {
        disc_next(&a);
        disc_next(&b);
        usleep(8000);
    }
    ns_counts_get(&c, true);
    a.longest = b.longest = 0;
    for (i = 0; i < 400; i++) {   // 0.9 MiB of each: every window is used several times
        disc_next(&a);
        disc_next(&b);
        usleep(8000);
    }
    ns_counts_get(&c, false);
    CHECK(a.failed + b.failed == 0 && a.wrong + b.wrong == 0, "two files in turn: %d failed, %d wrong",
          a.failed + b.failed, a.wrong + b.wrong);
    CHECK(c.waited == 0, "neither reader fetched a piece itself (%lu)", c.waited);
    CHECK(a.longest < 0.030 && b.longest < 0.030, "longest reads %.0f and %.0f ms", a.longest * 1000, b.longest * 1000);
    CHECK(ps3_net_share_memory() <= (size_t)NS_WINDOWS * NS_WINDOW + 4096, "memory held: %zu bytes",
          ps3_net_share_memory());
    printf("      two files, 400 sectors each: longest reads %.1f and %.1f ms, %lu pieces ahead, %zu KiB held\n",
           a.longest * 1000, b.longest * 1000, c.ahead, ps3_net_share_memory() / 1024);
    t_close(a.fd);
    t_close(b.fd);
}

static void test_scattered_reads(void) {
    struct ns_counts c;
    uint64_t at = 12345;
    int fd, i, bad = 0;
    serve(true, NULL);
    fd = open_share("/two/a.bin");
    ns_counts_get(&c, true);
    for (i = 0; i < 40; i++) {
        at = (at * 2654435761u + 977) % ((3u << 20) - 600);
        if (read_check(fd, "/two/a.bin", at, 512) != 512) bad++;
        usleep(5000);
    }
    ns_counts_get(&c, false);
    CHECK(bad == 0, "40 reads all over a file: %d wrong", bad);
    CHECK(c.ahead <= 8, "and little is read ahead of them (%lu pieces)", c.ahead);
    t_close(fd);
}

struct scanner {
    bool stop;
    int scans, errors;
};

static void* scanner_thread(void* arg) {
    struct scanner* s = arg;
    while (!__atomic_load_n(&s->stop, __ATOMIC_RELAXED)) {
        if (count_tree(ROOT "/ROMS/snes", ".sfc", NULL) != 22) s->errors++;
        s->scans++;
    }
    return NULL;
}

struct loader {
    bool stop;
    int loads, errors;
};

// A core that loads a whole file, 1 MiB at a time, again and again
static void* loader_thread(void* arg) {
    struct loader* l = arg;
    while (!__atomic_load_n(&l->stop, __ATOMIC_RELAXED)) {
        int fd = open_share("/two/b.bin");
        uint64_t at;
        for (at = 0; at < (3u << 20); at += 1 << 20)
            if (read_check(fd, "/two/b.bin", at, 1 << 20) != (1 << 20)) l->errors++;
        t_close(fd);
        l->loads++;
    }
    return NULL;
}

static void test_game_and_scan(void) {
    struct scanner s = {0};
    struct loader l = {0};
    struct ns_counts c;
    struct disc d;
    pthread_t ts, tl;
    double t;
    serve(true, NULL);
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 5);
    CHECK(disc_open(&d, "/two/a.bin", 0), "open");
    disc_play(&d, 10, 2);
    pthread_create(&ts, NULL, scanner_thread, &s);
    pthread_create(&tl, NULL, loader_thread, &l);
    ns_counts_get(&c, true);
    d.longest = 0;
    t = now_s();
    disc_play(&d, 1200, 2);   // 2.7 MiB
    t = now_s() - t;
    ns_counts_get(&c, false);
    __atomic_store_n(&s.stop, true, __ATOMIC_RELAXED);
    __atomic_store_n(&l.stop, true, __ATOMIC_RELAXED);
    pthread_join(ts, NULL);
    pthread_join(tl, NULL);
    CHECK(d.failed == 0 && d.wrong == 0, "the game: %d failed, %d wrong", d.failed, d.wrong);
    CHECK(s.errors == 0 && l.errors == 0, "the scan and the loads: %d and %d wrong", s.errors, l.errors);
    CHECK(s.scans >= 3 && l.loads >= 1, "the scan (%d) and the loads (%d) went on beside the game", s.scans, l.loads);
    CHECK(t < 1200 * 0.002 + 3, "the game kept its pace beside them: %.1f s", t);
    CHECK(c.ahead >= 20, "and was read ahead of (%lu pieces, %lu waited for)", c.ahead, c.waited);
    printf("      a game beside a scan and a loading core: %.2f s for 1200 sectors, longest read %.1f ms, %d scans, "
           "%d loads, %lu waits\n", t, d.longest * 1000, s.scans, l.loads, c.waited);
    t_close(d.fd);
}

struct restart {
    int port;
    int away_ms;
    char cmd[3400];   // run while the server is away
};

static void* restart_thread(void* arg) {
    struct restart* r = arg;
    server_stop();
    if (r->cmd[0] && system(r->cmd)) abort();
    usleep((useconds_t)r->away_ms * 1000);
    server_start_on(true, NULL, r->port);
    return NULL;
}

// The server goes away for 2 s under a game, with pieces being read ahead: the game stands still and goes on.
static void test_outage_short(void) {
    struct restart r = {0};
    struct ns_counts c;
    struct disc d;
    pthread_t th;
    unsigned long errors;
    serve(true, NULL);
    ns_set_patience(8000);
    r.port = g_port;
    r.away_ms = 2000;
    CHECK(disc_open(&d, "/two/a.bin", 0), "open");
    disc_play(&d, 100, 2);
    errors = ps3_net_share_errors();
    ns_counts_get(&c, true);
    d.longest = 0;
    pthread_create(&th, NULL, restart_thread, &r);
    disc_play(&d, 1100, 2);   // 2.5 MiB: far past what was in memory when the server went
    pthread_join(th, NULL);
    ns_counts_get(&c, false);
    CHECK(d.failed == 0, "no read failed (%d)", d.failed);
    CHECK(d.wrong == 0, "no read gave wrong data (%d)", d.wrong);
    CHECK(d.longest > 0.5 && d.longest < 5.0, "one stall while the server was away: %.1f s", d.longest);
    CHECK(ps3_net_share_errors() > errors, "the lost connection was counted");
    printf("      server away for 2 s: the longest read took %.2f s, %lu pieces ahead after it\n", d.longest, c.ahead);
    t_close(d.fd);
    ns_set_patience(0);
}

// Away for longer than a read waits: what is in memory still reads, then one bounded stall and an error,
// then errors at once; when the server is back the same file goes on with no action of the user's.
static void test_outage_long(void) {
    struct disc d;
    double t, stall, fast = 0;
    int i, port, from_memory = 0, back = 0;
    serve(true, NULL);
    ns_set_patience(1500);
    port = g_port;
    CHECK(disc_open(&d, "/two/a.bin", 0), "open");
    disc_play(&d, 100, 2);
    usleep(300000);   // the thread fills its windows
    server_stop();
    while (d.failed == 0 && from_memory < 2000) {
        t = now_s();
        if (disc_next(&d) && now_s() - t < 0.02) from_memory++;
    }
    stall = d.longest;
    CHECK(from_memory >= 100, "%d sectors were read from memory with the server away", from_memory);
    CHECK(d.failed == 1 && t_errno == EIO, "then a read failed");
    CHECK(stall >= 1.4 && stall < 1.5 + 1.0 + 1.0, "after waiting %.1f s (1.5 s and at most a timeout)", stall);
    for (i = 0; i < 20; i++) {
        t = now_s();
        CHECK(!disc_next(&d), "a read with the server away succeeded");
        if (now_s() - t > fast) fast = now_s() - t;
        usleep(20000);
    }
    CHECK(fast < 0.05, "later reads fail at once (the slowest took %.0f ms)", fast * 1000);
    CHECK(d.wrong == 0, "no wrong data (%d)", d.wrong);
    server_start_on(true, NULL, port);
    t = now_s();
    while (now_s() - t < 8 && !back) {
        back = disc_next(&d);   // the game asks again, as a console's drive would be asked
        if (!back) usleep(100000);
    }
    CHECK(back, "the server is back: the file reads again without any action");
    printf("      server away for good: %d sectors from memory, a stall of %.2f s, errors within %.1f ms; back %.1f s "
           "after the server\n", from_memory, stall, fast * 1000, now_s() - t);
    d.failed = 0;
    d.longest = 0;
    disc_play(&d, 300, 2);
    CHECK(d.failed == 0 && d.wrong == 0, "and goes on: %d failed, %d wrong", d.failed, d.wrong);
    t_close(d.fd);
    ns_set_patience(0);
}

// The file is another one when the server comes back: never its bytes for the old file's.
static void test_outage_changed(void) {
    struct restart r = {0};
    char real_path[1024], cmd[1200];
    struct disc d;
    pthread_t th;
    int i;
    serve(true, NULL);
    ns_set_patience(8000);
    snprintf(real_path, sizeof(real_path), "%s/two/change2.bin", g_share);
    snprintf(cmd, sizeof(cmd), "cp '%s/two/a.bin' '%s'", g_share, real_path);
    CHECK(system(cmd) == 0, "copy");
    CHECK(disc_open(&d, "/two/change2.bin", 0), "open");
    d.pattern = "/two/a.bin";
    disc_play(&d, 100, 2);
    // b.bin's bytes under the same name and size, with a new date
    snprintf(r.cmd, sizeof(r.cmd), "cp '%s/two/b.bin' '%s' && touch -d '2001-01-01' '%s'", g_share, real_path, real_path);
    r.port = g_port;
    r.away_ms = 1000;
    pthread_create(&th, NULL, restart_thread, &r);
    for (i = 0; i < 1100; i++) {
        disc_next(&d);
        usleep(2000);
    }
    pthread_join(th, NULL);
    CHECK(d.wrong == 0, "no read gave the new file's bytes (%d)", d.wrong);
    CHECK(d.failed > 0, "the reads failed once the file was seen to have changed");
    CHECK(read_check(d.fd, "/two/a.bin", 0, SECTOR) == -1 && t_errno == EIO, "also where it was read before");
    t_close(d.fd);
    unlink(real_path);
    ns_set_patience(0);
}

static void test_thread_stops(void) {
    struct ns_counts c;
    struct disc d;
    serve(true, NULL);
    CHECK(disc_open(&d, "/two/a.bin", 0), "open");
    ns_counts_get(&c, true);
    disc_play(&d, 200, 2);
    // What a program does before it is replaced by another: the connection is closed, the thread ends
    ps3_net_share_close();
    ns_counts_get(&c, false);
    CHECK(c.threads == 1, "one thread was started (%lu)", c.threads);
    disc_play(&d, 200, 2);
    ns_counts_get(&c, false);
    CHECK(c.threads == 2, "and another after the close (%lu)", c.threads);
    CHECK(d.failed == 0 && d.wrong == 0, "reads on both sides of it: %d failed, %d wrong", d.failed, d.wrong);
    // Left alone, the thread ends by itself and a later read starts one more
    usleep(4500000);
    disc_play(&d, 100, 2);
    ns_counts_get(&c, false);
    CHECK(c.threads == 3, "a thread ends when nothing is read on (%lu started)", c.threads);
    CHECK(d.failed == 0 && d.wrong == 0, "after a pause: %d failed, %d wrong", d.failed, d.wrong);
    t_close(d.fd);
}

// What the library holds with as much open as a game with several tracks and a scan beside it
static void test_memory(void) {
    struct disc d[5];
    int small[4], i, j;
    void* dir;
    size_t held, top = 0;
    serve(true, NULL);
    CHECK(disc_open(&d[0], "/two/a.bin", 0) && disc_open(&d[1], "/two/b.bin", 0) && disc_open(&d[2], "/two/odd.bin", 0)
          && disc_open(&d[3], "/PSXISO/disc.bin", 0) && disc_open(&d[4], "/two/a.bin", 1500000), "open five files");
    for (i = 0; i < 4; i++) small[i] = open_share("/two/small.cue");
    dir = t_opendir(ROOT "/many/5000");
    CHECK(dir != NULL, "open a folder of 5,000");
    for (j = 0; j < 300; j++) {
        for (i = 0; i < 5; i++) disc_next(&d[i]);
        usleep(1000);
        held = ps3_net_share_memory();
        if (held > top) top = held;
    }
    for (i = 0; i < 5; i++) CHECK(d[i].failed == 0 && d[i].wrong == 0, "file %d: %d failed, %d wrong", i, d[i].failed, d[i].wrong);
    CHECK(top <= (size_t)NS_WINDOWS * NS_WINDOW + 4 * 4096 + 700 * 1024, "the most held: %zu bytes", top);
    printf("      five files read on, four small ones and a folder of 5,000 open: %zu KiB held at most\n", top / 1024);
    t_closedir(dir);
    for (i = 0; i < 4; i++) t_close(small[i]);
    for (i = 0; i < 5; i++) t_close(d[i].fd);
}

// Not judged: how long reads take from the real server on this machine, printed for the record. The server
// sends the length and the data of a reply separately and does not turn off Nagle's algorithm, so a reply
// can wait for the client's delayed acknowledgement.
static void test_speed(void) {
    static const size_t sizes[] = {512, 2352, 65536, 1 << 20};
    uint8_t* buf = malloc(1 << 20);
    size_t i;
    int fd;
    serve(true, NULL);
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 5);
    fd = open_share("/two/a.bin");
    CHECK(fd >= 0, "open");
    for (i = 0; i < 4; i++) {
        int n = 0;
        size_t bytes = 0;
        double t = now_s();
        t_lseek(fd, 0, SEEK_SET);
        while (now_s() - t < 1.0 && bytes + sizes[i] <= (3u << 20)) {
            if (t_read(fd, buf, sizes[i]) != (long)sizes[i]) break;
            bytes += sizes[i];
            n++;
        }
        t = now_s() - t;
        printf("      reads of %zu bytes: %.2f ms each, %.1f MiB/s\n", sizes[i], n ? t * 1000 / n : 0, bytes / t / (1 << 20));
    }
    free(buf);
    t_close(fd);
}

static void test_small_files_from_memory(void) {
    uint8_t buf[4096];
    int cue, bin, empty;
    serve(true, NULL);
    bin = open_share("/two/a.bin");
    cue = open_share("/two/small.cue");
    empty = open_share("/two/empty.bin");
    CHECK(bin >= 0 && cue >= 0 && empty >= 0, "open");
    CHECK(read_check(bin, "/two/a.bin", 0, 4096) == 4096, "the big file");
    CHECK(t_read(empty, buf, 10) == 0, "an empty file reads as empty");
    server_stop();
    CHECK(read_check(cue, "/two/small.cue", 0, 4096) == 4096, "a small file reads with the server gone");
    CHECK(read_check(cue, "/two/small.cue", 1000, 5000) == 3096, "and ends where it ends");
    CHECK(read_check(bin, "/two/a.bin", 1 << 20, 4096) == -1, "the big one does not");
    t_close(bin);
    t_close(cue);
    t_close(empty);
}

static void test_other_paths_and_read_only(void) {
    char tmp[] = "/tmp/ns-pass-XXXXXX";
    struct stat st;
    unsigned long passed, connects;
    char buf[16];
    int fd = mkstemp(tmp), i;
    CHECK(write(fd, "local", 5) == 5, "write");
    close(fd);
    serve(true, NULL);
    passed = host_passed();
    fd = t_open(tmp, O_RDONLY);
    CHECK(fd >= 0 && fd < 0x5C00 && t_read(fd, buf, 16) == 5 && !memcmp(buf, "local", 5), "a local file reads through the table");
    CHECK(t_fstat(fd, &st) == 0 && st.st_size == 5 && t_close(fd) == 0, "fstat and close");
    CHECK(host_passed() >= passed + 4, "and reached the system's entries");
    unlink(tmp);

    CHECK(t_open(ROOT "/two/new.bin", O_WRONLY | O_CREAT) == -1 && t_errno == EROFS, "no new file");
    CHECK(t_open(ROOT "/two/a.bin", O_RDWR) == -1 && t_errno == EROFS, "no opening for writing");
    CHECK(t_unlink(ROOT "/two/a.bin") == -1 && t_errno == EROFS, "no unlink");
    CHECK(t_rename(ROOT "/two/a.bin", "/tmp/x") == -1 && t_errno == EROFS, "no rename out");
    CHECK(t_rename("/tmp/x", ROOT "/two/x") == -1 && t_errno == EROFS, "no rename in");
    CHECK(t_mkdir(ROOT "/newdir") == -1 && t_errno == EROFS, "no mkdir");
    CHECK(t_rmdir(ROOT "/two") == -1 && t_errno == EROFS, "no rmdir");
    CHECK(t_truncate(ROOT "/two/a.bin") == -1 && t_errno == EROFS, "no truncate");
    CHECK(t_stat(ROOT "/two/a.bin", &st) == 0 && st.st_size == 3 << 20, "the file is as it was");

    CHECK(t_stat(ROOT, &st) == 0 && S_ISDIR(st.st_mode), "the root is a folder");
    CHECK(t_stat(ROOT "/", &st) == 0 && S_ISDIR(st.st_mode), "with a slash too");
    CHECK(t_stat(ROOT "//two///a.bin", &st) == 0, "doubled slashes");
    CHECK(t_open(ROOT "/two", O_RDONLY) == -1 && t_errno == EISDIR, "a folder does not open as a file");
    CHECK(t_opendir(ROOT "/two/a.bin") == NULL, "nor a file as a folder");
    CHECK(t_opendir(ROOT "/none") == NULL && t_errno == ENOENT, "a missing folder");
    CHECK(t_stat(ROOT "/names/Ünïcødé 日本 Привіт.bin", &st) == 0 && st.st_size == 4096, "a name in three scripts");
    CHECK(t_stat(ROOT "/deep/1/2/3/4/5/6/7/8/file.bin", &st) == 0, "a deep folder");
    connects = ns_port_connects;
    for (i = 0; i < 5; i++) CHECK(open_share("/two/missing.bin") == -1 && t_errno == ENOENT, "a missing file");
    CHECK(t_stat(ROOT "/two/a.bin", &st) == 0 && ns_port_connects == connects, "missing files cost no new connection (%lu)",
          ns_port_connects - connects);
}

static void test_limits_and_settings(void) {
    struct stat st;
    int fds[NS_FILES + 1], i;
    DIR* d;
    serve(true, NULL);
    for (i = 0; i < NS_FILES; i++) fds[i] = open_share("/two/a.bin");
    CHECK(fds[NS_FILES - 1] >= 0, "%d files open", NS_FILES);
    CHECK(open_share("/two/a.bin") == -1 && t_errno == EMFILE, "one more is refused");
    CHECK(read_check(fds[0], "/two/a.bin", 0, 4096) == 4096 && read_check(fds[NS_FILES - 1], "/two/a.bin", 8192, 4096) == 4096,
          "the first and the last read");
    for (i = 0; i < NS_FILES; i++) t_close(fds[i]);
    d = t_opendir(ROOT "/two");
    CHECK(d && t_readdir(d) && t_readdir(d), "a folder");
    if (d) {
        struct dirent* e;
        int n = 0;
        t_rewinddir(d);
        while ((e = t_readdir(d))) n++;
        CHECK(n == 5, "rewind: %d of 5 entries", n);
        t_closedir(d);
    }

    CHECK(ps3_net_share_address_ok("192.168.1.20") && ps3_net_share_address_ok("nas.local") && ps3_net_share_address_ok("my-pc"),
          "addresses that can be");
    CHECK(!ps3_net_share_address_ok("") && !ps3_net_share_address_ok("192.168.1.20/Roms") && !ps3_net_share_address_ok("ps3net://pc")
              && !ps3_net_share_address_ok("pc:38008") && !ps3_net_share_address_ok("my pc") && !ps3_net_share_address_ok("-x"),
          "addresses that cannot");
    i = open_share("/two/a.bin");
    ps3_net_share_configure("192.168.1.20/Roms", 0, 0);
    CHECK(!ps3_net_share_enabled() && !ps3_net_share_handles(ROOT "/two/a.bin"), "a bad address turns the share off");
    CHECK(t_stat(ROOT "/two/a.bin", &st) == -1, "its paths then go to the system, which has no such file");
    ps3_net_share_configure("127.0.0.1", (unsigned)g_port, 1);
    CHECK(read_check(i, "/two/a.bin", 0, 4096) == -1, "a file of the server set before reads as an error");
    t_close(i);
    CHECK(t_stat(ROOT "/two/a.bin", &st) == 0, "set again: works");
    // The connection is closed before another program is started: an open file goes on over a new one
    i = open_share("/two/a.bin");
    ps3_net_share_close();
    CHECK(read_check(i, "/two/a.bin", 4096, 4096) == 4096, "closed and used again");
    t_close(i);
}

static void test_probe(void) {
    struct ps3_net_share_probe p;
    double t;
    serve(true, NULL);
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_OK && !strcmp(p.roms, "ROMS") && !strcmp(p.psxiso, "PSXISO") && p.entries >= 8,
          "the real share: error %d, '%s', '%s', %u entries", p.error, p.roms, p.psxiso, p.entries);
    serve(false, "ok");
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_OK && !strcmp(p.roms, "ROMS") && !strcmp(p.psxiso, "psxiso"),
          "folders in another case: error %d, '%s', '%s'", p.error, p.roms, p.psxiso);
    serve(false, "off");
    t = now_s();
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_UNREACHABLE && now_s() - t < 1.5, "a computer that is off: error %d after %.1f s", p.error, now_s() - t);
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_UNREACHABLE && now_s() - t > 1.9, "a second test tries again");
    serve(false, "mute");
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_LOST, "a server that says nothing: error %d", p.error);
    serve(false, "dirneg");
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_BAD_REPLY, "something that is not a PS3 Net Server: error %d", p.error);
    server_stop();
    ps3_net_share_configure("127.0.0.1", (unsigned)++g_port, 1);
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_REFUSED, "no server on the port: error %d", p.error);
    CHECK(ps3_net_share_error_age() < 1000 && ps3_net_share_last_error() == PS3_NET_SHARE_REFUSED,
          "which a moment later is still known as the reason (%lu ms ago)", ps3_net_share_error_age());
    usleep(1200000);
    CHECK(ps3_net_share_error_age() >= 1200, "and is known to be %lu ms old", ps3_net_share_error_age());
    ps3_net_share_configure("", 0, 0);
    ps3_net_share_probe(&p);
    CHECK(p.error == PS3_NET_SHARE_NOT_SET, "no server set: error %d", p.error);
}

static void test_stdio(void) {
    char line[64];
    uint8_t buf[5000];
    FILE* f;
    serve(true, NULL);
    f = t_fopen(ROOT "/two/odd.bin", "rb");
    CHECK(f != NULL, "fopen");
    if (!f) return;
    CHECK(fseeko(f, 0, SEEK_END) == 0 && ftello(f) == (1 << 20) + 5, "size by fseek and ftell");
    CHECK(fseeko(f, 123456, SEEK_SET) == 0 && fread(buf, 1, 5000, f) == 5000 && pattern_ok("/two/odd.bin", 123456, buf, 5000), "fread");
    CHECK(fseeko(f, (1 << 20), SEEK_SET) == 0 && fread(buf, 1, 5000, f) == 5 && feof(f), "fread at the end");
    fclose(f);
    CHECK(t_fopen(ROOT "/two/none.txt", "r") == NULL && errno == ENOENT, "fopen of a missing file");
    CHECK(t_fopen(ROOT "/two/new.txt", "w") == NULL && errno == EROFS, "fopen for writing");
    (void)line;
}

// The share's hook and another library's, installed in either order (--order): each serves its own paths
// and both leave the system's alone.
static void test_two_hooks(void) {
    struct stat st;
    char buf[64];
    int fd, fb;
    serve(true, NULL);
    fd = t_open("/otherdrive:/hello", O_RDONLY);
    fb = open_share("/two/a.bin");
    CHECK(fd == 0x5A00 && fb >= 0x5C00, "each library opened its own file (%d, %d)", fd, fb);
    CHECK(t_read(fd, buf, sizeof(buf)) == (long)strlen(other_hook_text()) && !memcmp(buf, other_hook_text(), strlen(other_hook_text())),
          "the other library's file reads");
    CHECK(read_check(fb, "/two/a.bin", 0, 4096) == 4096, "the share's file reads");
    CHECK(t_stat("/otherdrive:/hello", &st) == 0 && t_stat(ROOT "/two/a.bin", &st) == 0 && t_stat("/tmp", &st) == 0,
          "stat reaches all three");
    CHECK(t_stat("/otherdrive:/none", &st) == -1 && t_stat(ROOT "/none", &st) == -1 && t_stat("/tmp/none-such", &st) == -1,
          "and fails on all three");
    CHECK(t_close(fd) == 0 && t_close(fb) == 0, "close");
}

// ---- running ----

struct test {
    const char* name;
    void (*run)(void);
};

static const struct test tests[] = {
    {"nothing is contacted before the share is used", test_no_contact_before_use},
    {"two files read in turn (ps3netsrv)", test_two_files_real},
    {"two files read in turn (fake server)", test_two_files_fake},
    {"stat, list and scan while a file is open", test_stat_list_scan_while_open},
    {"a reply later than the timeout", test_late_reply},
    {"the server stopped and started mid-file", test_server_restarted},
    {"cut off by a second connection from this address", test_kicked_by_same_address},
    {"a file changed on the server while open", test_file_changed},
    {"22 games in subfolders", test_scan_22_games},
    {"the connection cut in the middle of a scan", test_scan_cut},
    {"4,095, 4,096 and 5,000 entries, and a broken link", test_big_folders},
    {"a 5 GiB file", test_big_file},
    {"broken and hostile replies", test_hostile_replies},
    {"ten failed opens in a row", test_ten_failed_opens},
    {"two threads reading two files (ps3netsrv)", test_two_threads_real},
    {"two threads reading two files (fake server)", test_two_threads_fake},
    {"a disc image read on is read ahead of", test_read_ahead},
    {"two disc images read in turn", test_two_discs},
    {"reads all over a file", test_scattered_reads},
    {"a game beside a scan and a loading core", test_game_and_scan},
    {"the server away for two seconds under a game", test_outage_short},
    {"the server away for longer than a read waits", test_outage_long},
    {"the file changed while the server was away", test_outage_changed},
    {"the thread that reads ahead starts and ends", test_thread_stops},
    {"memory held", test_memory},
    {"read speed from ps3netsrv on this machine (printed, not judged)", test_speed},
    {"small files are read whole when opened", test_small_files_from_memory},
    {"other paths, and nothing is written", test_other_paths_and_read_only},
    {"limits and settings", test_limits_and_settings},
    {"the connection test", test_probe},
    {"stdio on the share", test_stdio},
    {"two libraries hooked into the file calls", test_two_hooks},
};

static void say(const char* msg) {
    if (getenv("NS_VERBOSE")) fprintf(stderr, "      [share] %s\n", msg);
}

int main(int argc, char** argv) {
    const char* order = "net-first";
    size_t i;
    int ran = 0;
    for (i = 1; i < (size_t)argc; i++) {
        if (!strcmp(argv[i], "--order") && i + 1 < (size_t)argc)
            order = argv[++i];
        else
            g_only = argv[i];
    }
    g_srv = getenv("NS_SRV");
    g_fake = getenv("NS_FAKE");
    g_share = getenv("NS_SHARE");
    if (!g_srv || !g_fake || !g_share) {
        fprintf(stderr, "set NS_SRV, NS_FAKE and NS_SHARE (scripts/net-share-test.sh does)\n");
        return 2;
    }
    if (getenv("NS_PORT_BASE")) g_port = atoi(getenv("NS_PORT_BASE"));
    signal(SIGPIPE, SIG_IGN);
    setvbuf(stdout, NULL, _IOLBF, 0);
    ps3_net_share_log = say;
    ns_set_patience(0);   // a read waits for a lost server only in the tests that say so
    // The hook goes in at the first server set. The other library's goes in before or after it.
    if (!strcmp(order, "other-first")) other_hook_install();
    ps3_net_share_configure("127.0.0.1", 1, 1);
    ps3_net_share_configure("", 0, 0);
    if (strcmp(order, "other-first")) other_hook_install();

    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        if (g_only && !strstr(tests[i].name, g_only)) continue;
        g_test_failed = 0;
        tests[i].run();
        server_stop();
        printf("%s  %s\n", g_test_failed ? "FAIL" : "ok  ", tests[i].name);
        g_failed += g_test_failed != 0;
        ran++;
    }
    ps3_net_share_configure("", 0, 0);
    printf("%d tests, %d failed (hooks: %s)\n", ran, g_failed, order);
    return g_failed ? 1 : 0;
}
