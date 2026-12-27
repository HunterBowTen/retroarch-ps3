// A disc image read from the share by the PlayStation core's own code (PCSX-ReARMed's libpcsxcore/cdriso.c,
// compiled unchanged from the commit in cores.txt, with stdio as on the PS3): the tracks and the data must
// be the ones the same code reads from the local copy of the files.
//
// Then the server is stopped under an open disc: the read must fail in the way that the core's drive code,
// with our patch 0004, tries again for an image on the share and for no other image.
//
//   disc_test SHARE-FOLDER PORT PID      a ps3netsrv with process id PID serves SHARE-FOLDER on PORT
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ps3_net_share.h"
#include "ns_port.h"
#include "net_share.h"
#include "retrorsx_net.h"   // from the core, with patch 0004

// cdriso.h
int ISOinit(void);
int ISOshutdown(void);
int ISOopen(const char* fname);
int ISOclose(void);
int ISOgetTN(unsigned char* buffer);
int ISOgetTD(int track, unsigned char* buffer);
int ISOreadTrack(const unsigned char* time, void* buf);
int ISOreadCDDA(const unsigned char* time, void* buffer);

// What the disc code takes from the rest of the core
void SysPrintf(const char* fmt, ...) {
    va_list ap;
    if (!getenv("NS_VERBOSE")) return;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}
int LoadSBI(const char* fname, int sector_count) { return -1; }
void UnloadSBI(void) {}
int CDR__getStatus(void* stat) { return 0; }

struct seen {
    int opened, first, last;
    unsigned char td[8][3];
    int read_ok, read_failed, nonzero;
    uint64_t hash;
};

static void mix(struct seen* s, const unsigned char* buf, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        s->hash = (s->hash ^ buf[i]) * 0x100000001B3ull;
        s->nonzero += buf[i] != 0;
    }
}

static unsigned sector_of(const unsigned char* msf) { return (msf[0] * 60u + msf[1]) * 75 + msf[2]; }
static void msf_of(unsigned s, unsigned char* msf) {
    msf[0] = (unsigned char)(s / 75 / 60);
    msf[1] = (unsigned char)(s / 75 % 60);
    msf[2] = (unsigned char)(s % 75);
}

// Opens a disc and reads sectors all over every track
static void look(const char* cue, struct seen* s) {
    unsigned char tn[2] = {0, 0}, buf[2352], msf[3];
    int t;
    memset(s, 0, sizeof(*s));
    s->hash = 0xCBF29CE484222325ull;
    ISOinit();
    s->opened = ISOopen(cue) == 0;
    if (!s->opened) return;
    ISOgetTN(tn);
    s->first = tn[0];
    s->last = tn[1] > 7 ? 7 : tn[1];
    for (t = 0; t <= s->last; t++) ISOgetTD(t, s->td[t]);
    for (t = 1; t <= s->last; t++) {
        unsigned start = sector_of(s->td[t]);
        unsigned end = sector_of(s->td[t == s->last ? 0 : t + 1]);
        unsigned at, step = (end - start) / 60 + 1;
        // Forwards, then a few backwards: a game seeks
        for (at = start; at < end; at += step) {
            int ret;
            msf_of(at, msf);
            memset(buf, 0, sizeof(buf));
            ret = t == 1 ? ISOreadTrack(msf, buf) : ISOreadCDDA(msf, buf);
            if (ret == 0) s->read_ok++;
            else s->read_failed++;
            mix(s, buf, sizeof(buf));
        }
        for (at = end - 1; at > start && at + 5 * step > end; at -= step) {
            msf_of(at, msf);
            memset(buf, 0, sizeof(buf));
            if ((t == 1 ? ISOreadTrack(msf, buf) : ISOreadCDDA(msf, buf)) == 0) s->read_ok++;
            else s->read_failed++;
            mix(s, buf, sizeof(buf));
        }
    }
    ISOclose();
    ISOshutdown();
}

static int failed;
static void check(int ok, const char* name) {
    printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
    failed += !ok;
}

int main(int argc, char** argv) {
    static const struct {
        const char* cue;
        int tracks;
        const char* name;
    } discs[] = {{"one.cue", 1, "a disc of one .bin"}, {"three.cue", 3, "a disc of three .bin, two of them music"}};
    size_t i;
    if (argc != 4) return 2;
    setvbuf(stdout, NULL, _IOLBF, 0);
    ps3_net_share_configure("127.0.0.1", (unsigned)atoi(argv[2]), 5);
    for (i = 0; i < 2; i++) {
        char local[1024], shared[1024], name[200];
        struct seen a, b;
        unsigned long connects = ns_port_connects;
        snprintf(local, sizeof(local), "%s/disc/%s", argv[1], discs[i].cue);
        snprintf(shared, sizeof(shared), PS3_NET_SHARE_ROOT_DIR "disc/%s", discs[i].cue);
        look(local, &a);
        look(shared, &b);
        snprintf(name, sizeof(name), "%s: the local copy opens with %d tracks and reads (%d sectors, %d failed)", discs[i].name,
                 discs[i].tracks, a.read_ok, a.read_failed);
        check(a.opened && a.last == discs[i].tracks && a.read_ok >= 50 * discs[i].tracks && !a.read_failed && a.nonzero > 100000, name);
        snprintf(name, sizeof(name), "%s: from the share, the same tracks and the same data (%d sectors, %d failed)", discs[i].name,
                 b.read_ok, b.read_failed);
        check(b.opened && !memcmp(&a, &b, sizeof(a)), name);
        snprintf(name, sizeof(name), "%s: over one connection (%lu)", discs[i].name, ns_port_connects - connects);
        check(ns_port_connects - connects <= 1 && ps3_net_share_errors() == 0, name);
    }
    {
        // The server goes away under an open disc. The far end of the track was not read: it is not in memory.
        char local[1024], name[200];
        const char* shared = PS3_NET_SHARE_ROOT_DIR "disc/one.cue";
        unsigned char td[3], buf[2352], msf[3];
        int first, ret, err;
        snprintf(local, sizeof(local), "%s/disc/one.cue", argv[1]);
        ns_set_patience(0);
        ISOinit();
        check(ISOopen(shared) == 0, "the server away: the disc opens while it is there");
        ISOgetTD(0, td);
        msf_of(150, msf);
        first = ISOreadTrack(msf, buf);
        kill((pid_t)atoi(argv[3]), SIGKILL);
        usleep(200000);
        msf_of(sector_of(td) - 2, msf);
        errno = 0;
        ret = ISOreadTrack(msf, buf);
        err = errno;
        snprintf(name, sizeof(name), "the server away: a sector not in memory fails with an I/O error (%d, errno %d)", ret, err);
        check(first == 0 && ret != 0 && err == EIO, name);
        check(retrorsx_read_comes_back(shared, ret, err) == 1, "the server away: the drive tries again for the image on the share");
        check(retrorsx_read_comes_back(local, ret, EIO) == 0 && retrorsx_read_comes_back("/dev_usb000/ROMS/psx/a.cue", ret, EIO) == 0 &&
                  retrorsx_read_comes_back("/ntfs0a:/a.cue", ret, EIO) == 0 && retrorsx_read_comes_back("/dev_hdd0/a.cue", ret, EIO) == 0 &&
                  retrorsx_read_comes_back("/ps3net:x/a.cue", ret, EIO) == 0 && retrorsx_read_comes_back(NULL, ret, EIO) == 0,
              "an I/O error on an image anywhere else is a disc error at once");
        check(retrorsx_read_comes_back(shared, ret, ENOENT) == 0 && retrorsx_read_comes_back(shared, ret, 0) == 0 &&
                  retrorsx_read_comes_back(shared, 0, EIO) == 0,
              "on the share, only an I/O error of a failed read is tried again");
        ISOclose();
        ISOshutdown();
    }
    ps3_net_share_configure("", 0, 0);
    printf("%d failed (the PlayStation core's disc code)\n", failed);
    return failed != 0;
}
