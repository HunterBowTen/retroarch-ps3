// A Nintendo 64 game read from the share by the lines its core reads it with (src/n64-core/game_file.h, and
// the order of calls of rom_open and rom_open_pages in src/n64-core/libretro.c): stdio on a FILE that opens
// through newlib's table (host_calls.h), against the real ps3netsrv.
//
// A game up to 32 MB is read whole: open, seek to the end for the size, back, one fread. A bigger one stays on
// the share: the FILE is made unbuffered, its first 4 KB are read, and then the engine's reader thread reads
// pages of 256 KB at places of its own. Here that thread runs while another file of the share is read in
// short pieces, which the share's own thread reads ahead of: both threads use the one connection.
//
// The stdio is the host's (glibc), not newlib's: what is tested is the share's side of each call and the
// core's lines above it. One difference is evened out: of an unbuffered FILE newlib 1.20 (the PS3's) hands a
// whole fread to one read call, where glibc reads such a FILE a byte at a time. The game's FILE therefore gets
// a buffer of one page here, and the share is asked what the PS3 asks it: a seek and one read of 256 KB a page.
// The first 4 KB, which the PS3 asks for as they are, are asked for that way on a descriptor of their own.
//
//   n64_test SHARE-FOLDER PORT      a ps3netsrv serves SHARE-FOLDER on PORT; the test adds its files there
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ps3_net_share.h"
#include "ns_port.h"
#include "net_share.h"
#include "host_calls.h"
#define PAGE (256u << 10)
#define setvbuf(file, buf, mode, size) setvbuf(file, buf, _IOFBF, PAGE)
#include "../../src/n64-core/game_file.h"
#undef setvbuf

// As in the core
#define WHOLE_MAX (32u << 20)
#define IPL3_END 4096u

#define WHOLE_BYTES ((5u << 20) + 123)
#define PAGED_BYTES ((34u << 20) + 4096 + 77)

static int failed;
static void check(int ok, const char* name) {
    printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
    failed += !ok;
}

// Bytes that show a wrong file or a wrong place
static uint8_t* make(const char* folder, const char* name, size_t bytes, uint64_t seed) {
    char path[1024];
    uint8_t* data = malloc(bytes);
    FILE* f;
    size_t i;
    if (!data) return NULL;
    for (i = 0; i < bytes; i++) {
        seed ^= seed << 13, seed ^= seed >> 7, seed ^= seed << 17;
        data[i] = (uint8_t)(seed >> 32);
    }
    snprintf(path, sizeof(path), "%s/n64test", folder);
    mkdir(path, 0755);
    snprintf(path, sizeof(path), "%s/n64test/%s", folder, name);
    if (!(f = fopen(path, "wb")) || fwrite(data, 1, bytes, f) != bytes || fclose(f)) {
        free(data);
        return NULL;
    }
    return data;
}

// The engine's reader thread: pages in a row, as a long copy from the cartridge, then pages all over the game
struct reader {
    FILE* file;
    const uint8_t* want;
    size_t size;
    int pages, wrong, failed;
};

static void* reader_main(void* arg) {
    struct reader* r = arg;
    uint8_t* page = malloc(PAGE);
    uint32_t npages = (uint32_t)((r->size + PAGE - 1) / PAGE), n, at = 7;
    for (n = 0; page && n < 64; n++) {
        uint32_t p = n < 24 ? 40 + n : n == 24 ? npages - 1 : (at = at * 1103515245u + 12345u) % npages;
        uint64_t off = (uint64_t)p * PAGE;
        size_t len = off + PAGE > r->size ? r->size - off : PAGE;
        int got = game_file_read_at(r->file, off, page, len);
        r->pages++;
        if (got < 0)
            r->failed++;
        else if ((size_t)got != len || memcmp(page, r->want + off, len))
            r->wrong++;
    }
    free(page);
    return NULL;
}

int main(int argc, char** argv) {
    uint8_t *whole, *paged, *got;
    char name[240];
    struct ns_counts counts;
    unsigned long connects;
    FILE* f;
    long size;
    if (argc != 3) return 2;
    setvbuf(stdout, NULL, _IOLBF, 0);
    whole = make(argv[1], "whole.z64", WHOLE_BYTES, 0x9E3779B97F4A7C15ull);
    paged = make(argv[1], "paged.z64", PAGED_BYTES, 0xD1B54A32D192ED03ull);
    got = malloc(WHOLE_BYTES);
    if (!whole || !paged || !got) {
        printf("FAIL  the test's own files\n");
        return 1;
    }
    ps3_net_share_configure("127.0.0.1", (unsigned)atoi(argv[2]), 5);
    connects = ns_port_connects;

    // rom_open, a game that fits in memory
    f = t_fopen(PS3_NET_SHARE_ROOT_DIR "n64test/whole.z64", "rb");
    check(f != NULL, "a game of 5 MB opens from the share");
    if (f) {
        size_t n;
        size = game_file_size(f);
        snprintf(name, sizeof(name), "its size comes from a seek to the end (%ld)", size);
        check(size == (long)WHOLE_BYTES && size <= (long)WHOLE_MAX, name);
        n = fread(got, 1, WHOLE_BYTES, f);
        check(n == WHOLE_BYTES && !memcmp(got, whole, WHOLE_BYTES), "read whole after that seek, it is the file's bytes from the start");
        fclose(f);
        snprintf(name, sizeof(name), "once it is closed the share holds no memory for it (%u KiB)", (unsigned)(ps3_net_share_memory() / 1024));
        check(ps3_net_share_memory() == 0, name);
    }
    errno = 0;
    f = t_fopen(PS3_NET_SHARE_ROOT_DIR "n64test/none.z64", "rb");
    snprintf(name, sizeof(name), "a game that is not there fails to open with \"%s\"", strerror(errno));
    check(!f && errno == ENOENT, name);
    if (f) fclose(f);

    // rom_open and rom_open_pages, a game that stays on the share
    f = t_fopen(PS3_NET_SHARE_ROOT_DIR "n64test/paged.z64", "rb");
    check(f != NULL, "a game of 34 MB opens from the share");
    if (f) {
        struct reader r = {f, paged, PAGED_BYTES, 0, 0, 0};
        uint8_t head[IPL3_END], sector[2352];
        pthread_t thread;
        size_t at = 0, bad = 0;
        long n;
        int fd;
        size = game_file_size(f);
        snprintf(name, sizeof(name), "its size comes from a seek to the end (%ld)", size);
        check(size == (long)PAGED_BYTES && size > (long)WHOLE_MAX, name);
        game_file_unbuffered(f);
        check(fread(head, 1, IPL3_END, f) == IPL3_END && !memcmp(head, paged, IPL3_END), "after that seek and the change of its buffer, its first 4 KB are read from the start");
        fd = t_open(PS3_NET_SHARE_ROOT_DIR "n64test/paged.z64", 0);
        memset(head, 0, sizeof(head));
        check(fd >= 0 && t_read(fd, head, IPL3_END) == (long)IPL3_END && !memcmp(head, paged, IPL3_END), "and as one short read of 4 KB, the PS3's way");
        if (fd >= 0) t_close(fd);
        ns_counts_get(&counts, true);
        // Beside the reader thread, the other file in short reads that follow one another
        fd = t_open(PS3_NET_SHARE_ROOT_DIR "n64test/whole.z64", 0);
        pthread_create(&thread, NULL, reader_main, &r);
        while (fd >= 0 && at < WHOLE_BYTES && (n = t_read(fd, sector, sizeof(sector))) > 0) {
            bad += memcmp(sector, whole + at, (size_t)n) != 0;
            at += (size_t)n;
        }
        pthread_join(thread, NULL);
        ns_counts_get(&counts, false);
        snprintf(name, sizeof(name), "the reader thread gets %d pages of 256 KB, in a row and all over the game, each with its own bytes (%d wrong, %d failed)",
                 r.pages, r.wrong, r.failed);
        check(r.pages == 64 && !r.wrong && !r.failed, name);
        snprintf(name, sizeof(name), "meanwhile another file read in short pieces is read ahead of and whole (%lu pieces ahead, %zu wrong)",
                 counts.ahead, bad);
        check(fd >= 0 && at == WHOLE_BYTES && !bad && counts.ahead > 0, name);
        if (fd >= 0) t_close(fd);
        {
            uint8_t tail[512];
            int end = game_file_read_at(f, PAGED_BYTES - 100, tail, sizeof(tail));
            int past = game_file_read_at(f, (uint64_t)PAGED_BYTES + PAGE, tail, sizeof(tail));
            snprintf(name, sizeof(name), "a page at the file's end is as long as the file (%d), and past it there is nothing (%d)", end, past);
            check(end == 100 && !memcmp(tail, paged + PAGED_BYTES - 100, 100) && past == 0, name);
        }
        snprintf(name, sizeof(name), "all of it over one connection, with no error (%lu, %lu)", ns_port_connects - connects, ps3_net_share_errors());
        check(ns_port_connects - connects <= 1 && ps3_net_share_errors() == 0, name);
        {
            // Another server is set under the open game: its pages fail, they are not some other bytes
            uint8_t* page = malloc(PAGE);
            int ret;
            ps3_net_share_configure("127.0.0.1", 1, 1);
            ret = page ? game_file_read_at(f, 8 * PAGE, page, PAGE) : 0;
            snprintf(name, sizeof(name), "with the server gone a page fails (%d): it is not given as bytes", ret);
            check(ret == -1, name);
            free(page);
        }
        fclose(f);
    }
    ps3_net_share_configure("", 0, 0);
    free(whole), free(paged), free(got);
    printf("%d failed (a Nintendo 64 game as its core reads it)\n", failed);
    return failed != 0;
}
