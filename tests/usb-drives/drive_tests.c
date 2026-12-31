// Synthetic drive tests: src/usb-drives with libntfs_ext and FatFs, all as built for the PS3, on disk images made
// by make-images.sh, with the PS3's USB storage calls served from those images (shim/lv2_host.c) and newlib's
// file calls from the host (shim/host_syscalls.c). Each test plugs images into ports and uses the library as
// RetroArch does: newlib's __syscalls table, the sysFs-shaped calls and the drive list.
//   drive_tests IMAGES_DIR [TEST]
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <dirent.h>
#include <sys/syscalls.h>

#include "host_syscalls.h"
#include "lv2_host.h"
#include "ps3_usb_drives.h"

#define FS_ENOENT ((s32)0x80010006)
#define GIB (1024LL * 1024 * 1024)
#define UNI "Ünïcødé 日本 Привіт"

static const char* g_images;
static const char* g_test;
static int g_failed, g_checks;
static struct _reent R;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        int ok_ = (cond);                                                              \
        ++g_checks;                                                                    \
        if (!ok_) {                                                                    \
            ++g_failed;                                                                \
            fprintf(stderr, "FAIL  %s: %s (line %d)\n", g_test, #cond, __LINE__);    \
        }                                                                              \
    } while (0)

// ---- the library's log ----

static char g_log[8192];
static void capture(const char* msg) {
    size_t n = strlen(g_log);
    snprintf(g_log + n, sizeof(g_log) - n, "%s\n", msg);
}
static int logged(const char* text) { return strstr(g_log, text) != NULL; }

// ---- files ----

static char* slurp(const char* path, long* len) {
    FILE* f = fopen(path, "rb");
    char* buf;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)*len + 1);
    *len = (long)fread(buf, 1, (size_t)*len, f);
    fclose(f);
    return buf;
}

static char* ref(const char* name, long* len) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/ref/%s", g_images, name);
    return slurp(path, len);
}

static char* image(const char* name) {
    static char path[1024];
    snprintf(path, sizeof(path), "%s/%s", g_images, name);
    return path;
}

// newlib's calls, as RetroArch and the cores make them
static int t_open(const char* path, int flags) { R._errno = 0; return __syscalls.open_r(&R, path, flags, 0666); }
static long t_read(int fd, void* buf, size_t n) { R._errno = 0; return __syscalls.read_r(&R, fd, buf, n); }
static long long t_seek(int fd, long long at, int whence) { R._errno = 0; return __syscalls.lseek64_r(&R, fd, at, whence); }
static int t_close(int fd) { R._errno = 0; return __syscalls.close_r(&R, fd); }
static int t_stat(const char* path, struct stat* st) { R._errno = 0; return __syscalls.stat_r(&R, path, st); }

// A file read through the library, compared with the original in ref/
static int same_file(const char* path, const char* ref_name) {
    long want_len, got = 0, n;
    char* want = ref(ref_name, &want_len);
    char* buf = malloc((size_t)want_len + 65536);
    int fd = t_open(path, O_RDONLY), ok;
    if (fd < 0 || !want) {
        free(want);
        free(buf);
        return 0;
    }
    while ((n = t_read(fd, buf + got, 65536)) > 0) got += n;
    ok = n == 0 && got == want_len && !memcmp(buf, want, (size_t)want_len);
    t_close(fd);
    free(want);
    free(buf);
    return ok;
}

// Entries of a folder through opendir/readdir: how many, and whether name is among them as a folder (dir 1) or file
static int count_entries(const char* path, const char* name, int dir, int* found) {
    DIR* d;
    struct dirent* e;
    int n = 0;
    *found = 0;
    R._errno = 0;
    if (!(d = __syscalls.opendir_r(&R, path))) return -1;
    while ((e = __syscalls.readdir_r(&R, d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) {
            // the system lists them; the drives' folders must not (RetroArch's lists skip them anyway)
            if (ps3_usb_drives_handles(path)) return -2;
            continue;
        }
        if (name && !strcmp(e->d_name, name) && (e->d_type == DT_DIR) == dir) *found = 1;
        n++;
    }
    __syscalls.closedir_r(&R, d);
    return n;
}

// ---- drives ----

// Every port empty, then these images plugged in and scanned as when RetroRSX starts.
// sectors 0: the image's own size; more claims a bigger drive.
static void plug_drives(int count, const int* ports, const char* const* names, uint32_t sector, uint64_t sectors) {
    ps3_usb_drives_unmount();
    for (int p = 0; p < 8; p++) {
        lv2_host_pull(p);
        host_system_usb(p, 0);
    }
    ps3_usb_drives_scan();  // every port empty: forgets drives already tried
    g_log[0] = '\0';
    for (int i = 0; i < count; i++)
        if (!lv2_host_plug(ports[i], image(names[i]), sector, sectors, 0)) {
            fprintf(stderr, "cannot open %s\n", image(names[i]));
            ++g_failed;
        }
    ps3_usb_drives_scan();
}

static void plug(int port, const char* name) { plug_drives(1, &port, &name, 512, 0); }

static size_t drives(struct ps3_usb_drive* out) { return ps3_usb_drives_list(out, PS3_USB_DRIVES_MAX); }

static int one_drive(const char* root, const char* kind, const char* label, int port) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    return drives(d) == 1 && !strcmp(d[0].root, root) && !strcmp(d[0].kind, kind) && !strcmp(d[0].label, label) &&
           d[0].port == port;
}

// The full set of files make-images.sh puts on ntfs-mbr, exfat-mbr and exfat-sfd, read through root
static void full_set(const char* root) {
    char path[1024];
    struct stat st;
    int found, fd;
    snprintf(path, sizeof(path), "%sROMS/nes/test.nes", root);
    CHECK(same_file(path, "test.nes"));
    CHECK(t_stat(path, &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 16 + 1024);
    CHECK(!(st.st_mode & 0222));  // read-only to RetroArch
    snprintf(path, sizeof(path), "%sROMS/psx/" UNI "/game.bin", root);
    CHECK(same_file(path, "game.bin"));
    // fstat (newlib's fopen asks it for the buffer size) and seeking
    if ((fd = t_open(path, O_RDONLY)) >= 0) {
        char buf[4096];
        long len;
        char* want = ref("game.bin", &len);
        CHECK(__syscalls.fstat_r(&R, fd, &st) == 0 && st.st_size == 3 * 1024 * 1024);
        CHECK(t_seek(fd, 1234567, SEEK_SET) == 1234567);
        CHECK(t_read(fd, buf, sizeof(buf)) == sizeof(buf) && !memcmp(buf, want + 1234567, sizeof(buf)));
        CHECK(t_seek(fd, -10, SEEK_END) == 3 * 1024 * 1024 - 10);
        CHECK(t_read(fd, buf, sizeof(buf)) == 10 && !memcmp(buf, want + len - 10, 10));
        CHECK(t_read(fd, buf, sizeof(buf)) == 0);
        CHECK(t_seek(fd, -100, SEEK_CUR) == 3 * 1024 * 1024 - 100);
        CHECK(__syscalls.lseek_r(&R, fd, 7, SEEK_SET) == 7);
        free(want);
        t_close(fd);
    } else {
        CHECK(!"open game.bin");
    }
    snprintf(path, sizeof(path), "%sROMS/a/b/c/d/e/f/g/h/deep.txt", root);
    CHECK(same_file(path, "deep.txt"));
    snprintf(path, sizeof(path), "%sROMS/many", root);
    CHECK(count_entries(path, "f149.txt", 0, &found) == 150 && found);
    snprintf(path, sizeof(path), "%sROMS", root);
    CHECK(count_entries(path, "psx", 1, &found) == 4 && found);
    snprintf(path, sizeof(path), "%sROMS/psx", root);
    CHECK(count_entries(path, UNI, 1, &found) == 1 && found);
    // folders, the root and paths that are not there
    snprintf(path, sizeof(path), "%sROMS/", root);
    CHECK(t_stat(path, &st) == 0 && S_ISDIR(st.st_mode));
    CHECK(t_stat(root, &st) == 0 && S_ISDIR(st.st_mode));
    snprintf(path, sizeof(path), "%.*s", (int)strlen(root) - 1, root);  // "/ntfs0a:" without its slash
    CHECK(t_stat(path, &st) == 0 && S_ISDIR(st.st_mode));
    snprintf(path, sizeof(path), "%sROMS/nes/missing.nes", root);
    CHECK(t_stat(path, &st) == -1 && R._errno == ENOENT);
    CHECK(t_open(path, O_RDONLY) == -1 && R._errno == ENOENT);
    snprintf(path, sizeof(path), "%sROMS/nes", root);
    CHECK(t_open(path, O_RDONLY) == -1);  // a folder is not a file
}

// ---- the tests ----

static void ntfs_mbr_mounts_with_its_label(void) {
    plug(0, "ntfs-mbr.img");
    CHECK(one_drive("/ntfs0a:/", "NTFS", "RRSX NTFS", 0));
    CHECK(logged("/ntfs0a:/ mounted (USB 0, NTFS, \"RRSX NTFS\")"));
    CHECK(ps3_usb_drives_handles("/ntfs0a:/ROMS"));
    CHECK(ps3_usb_drives_handles("/ntfs0a:"));
    CHECK(!ps3_usb_drives_handles("/ntfs0b:/ROMS"));
    CHECK(!ps3_usb_drives_handles("/ntfs0a:x"));
    CHECK(!ps3_usb_drives_handles("/dev_hdd0/ROMS"));
}

static void ntfs_reads_the_full_set(void) {
    plug(0, "ntfs-mbr.img");
    full_set("/ntfs0a:/");
}

// Dates as seconds since 1970: DOSBox asks localtime for each file it opens, and libntfs_ext's raw NTFS time made
// that take 16 seconds on a PS3
static void file_dates_are_unix_time(void) {
    struct stat st;
    sysFSStat fs;
    long long now = (long long)time(NULL);
    int fd;
    plug(0, "ntfs-mbr.img");
    CHECK(t_stat("/ntfs0a:/ROMS/nes/test.nes", &st) == 0 && llabs(now - (long long)st.st_mtime) < 86400);
    CHECK(t_stat("/ntfs0a:/ROMS", &st) == 0 && llabs(now - (long long)st.st_mtime) < 86400);
    CHECK(ps3_usb_fs_stat("/ntfs0a:/ROMS/nes/test.nes", &fs) == 0);
    CHECK(llabs(now - (long long)fs.st_mtime) < 86400);
    fd = t_open("/ntfs0a:/ROMS/nes/test.nes", O_RDONLY);
    memset(&st, 0, sizeof(st));
    CHECK(__syscalls.fstat_r(&R, fd, &st) == 0 && llabs(now - (long long)st.st_mtime) < 86400);
    t_close(fd);
    plug(0, "exfat-mbr.img");
    CHECK(t_stat("/exfat0:/ROMS/nes/test.nes", &st) == 0 && st.st_mtime >= 0 && st.st_mtime < now + 86400);
}

static void ntfs_reads_past_4_gib(void) {
    struct stat st;
    long len;
    char* tail = ref("tail.bin", &len);
    char buf[65536];
    int fd;
    plug(0, "ntfs-mbr.img");
    CHECK(t_stat("/ntfs0a:/big/big.bin", &st) == 0 && st.st_size == 5 * GIB + 65536);
    fd = t_open("/ntfs0a:/big/big.bin", O_RDONLY);
    CHECK(fd >= 0);
    CHECK(t_seek(fd, 5 * GIB, SEEK_SET) == 5 * GIB);
    CHECK(t_read(fd, buf, sizeof(buf)) == sizeof(buf) && !memcmp(buf, tail, sizeof(buf)));
    CHECK(t_seek(fd, -65536, SEEK_END) == 5 * GIB);
    CHECK(t_seek(fd, 4 * GIB + 3, SEEK_SET) == 4 * GIB + 3);
    memset(buf, 1, 16);
    CHECK(t_read(fd, buf, 16) == 16 && !memcmp(buf, (char[16]){0}, 16));  // the sparse hole reads as zeros
    t_close(fd);
    free(tail);
}

static void ntfs_gpt_mounts(void) {
    plug(2, "ntfs-gpt.img");
    CHECK(one_drive("/ntfs2a:/", "NTFS", "RRSX GPT", 2));
    CHECK(same_file("/ntfs2a:/ROMS/nes/test.nes", "test.nes"));
}

static void ntfs_gpt_two_partitions(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    plug(0, "ntfs-gpt2.img");
    CHECK(drives(d) == 2 && !strcmp(d[0].root, "/ntfs0a:/") && !strcmp(d[0].label, "RRSX A") &&
          !strcmp(d[1].root, "/ntfs0b:/") && !strcmp(d[1].label, "RRSX B"));
    CHECK(same_file("/ntfs0a:/which.txt", "a.txt"));
    CHECK(same_file("/ntfs0b:/which.txt", "b.txt"));
}

static void ntfs_4096_byte_sectors(void) {
    int port = 1;
    const char* name = "ntfs-4k.img";
    plug_drives(1, &port, &name, 4096, 0);
    CHECK(one_drive("/ntfs1a:/", "NTFS", "RRSX 4K", 1));
    CHECK(same_file("/ntfs1a:/ROMS/nes/test.nes", "test.nes"));
}

static void ntfs_hibernated_still_mounts(void) {
    plug(0, "ntfs-hiber.img");
    CHECK(one_drive("/ntfs0a:/", "NTFS", "RRSX HIBER", 0));
    CHECK(same_file("/ntfs0a:/ROMS/nes/test.nes", "test.nes"));
}

static void ntfs_past_2_tib_stays_hidden(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    plug(0, "ntfs-2tb.img");
    CHECK(drives(d) == 0);
    CHECK(logged("reaches past 2 TiB and is not mounted"));
    CHECK(!ps3_usb_drives_handles("/ntfs0a:/"));
}

static void exfat_mbr_reads_the_full_set(void) {
    plug(0, "exfat-mbr.img");
    CHECK(one_drive("/exfat0:/", "exFAT", "RRSX EXFAT", 0));
    full_set("/exfat0:/");
}

static void exfat_without_partition_table(void) {
    plug(3, "exfat-sfd.img");
    CHECK(one_drive("/exfat3:/", "exFAT", "RRSX SFD", 3));
    full_set("/exfat3:/");
}

static void exfat_on_a_drive_over_2_tib(void) {
    int port = 0;
    const char* name = "exfat-sfd.img";
    plug_drives(1, &port, &name, 512, (1ULL << 32) + 2048);
    CHECK(one_drive("/exfat0:/", "exFAT", "RRSX SFD", 0));
    CHECK(same_file("/exfat0:/ROMS/nes/test.nes", "test.nes"));
}

static void fat32_is_not_ours(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    plug(0, "fat32.img");
    CHECK(drives(d) == 0);
    CHECK(logged("USB 0 is not NTFS or exFAT"));
}

static void fat32_the_system_mounted_is_left_alone(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    uint64_t reads;
    ps3_usb_drives_unmount();
    for (int p = 0; p < 8; p++) lv2_host_pull(p);
    ps3_usb_drives_scan();
    lv2_host_plug(0, image("fat32.img"), 512, 0, 0);
    host_system_usb(0, 1);
    reads = lv2_host_reads();
    g_log[0] = '\0';
    ps3_usb_drives_scan();
    CHECK(drives(d) == 0);
    CHECK(lv2_host_reads() == reads);  // not one sector read
    CHECK(g_log[0] == '\0');
    host_system_usb(0, 0);
}

static void mixed_drive_mounts_its_ntfs_partition(void) {
    plug(0, "mixed.img");
    CHECK(one_drive("/ntfs0a:/", "NTFS", "RRSX MIXED", 0));
    CHECK(same_file("/ntfs0a:/ROMS/nes/test.nes", "test.nes"));
}

static void two_drives_at_once(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    const int ports[] = {5, 2};
    const char* const names[] = {"exfat-mbr.img", "ntfs-gpt.img"};
    plug_drives(2, ports, names, 512, 0);
    CHECK(drives(d) == 2 && !strcmp(d[0].root, "/ntfs2a:/") && !strcmp(d[1].root, "/exfat5:/"));
    CHECK(same_file("/ntfs2a:/ROMS/nes/test.nes", "test.nes"));
    CHECK(same_file("/exfat5:/ROMS/nes/test.nes", "test.nes"));
}

static void sector_size_it_refuses(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    int port = 0;
    const char* name = "exfat-sfd.img";
    plug_drives(1, &port, &name, 8192, 0);
    CHECK(drives(d) == 0);
    CHECK(logged("USB 0 reports 8192-byte sectors: not read"));
}

static void writes_are_refused(const char* root) {
    char file[256], dir[256], other[256];
    struct utimbuf times = {0, 0};
    int fd;
    snprintf(file, sizeof(file), "%sROMS/nes/test.nes", root);
    snprintf(dir, sizeof(dir), "%sROMS/nes", root);
    snprintf(other, sizeof(other), "%sROMS/new", root);
    CHECK(t_open(file, O_WRONLY) == -1 && R._errno == EROFS);
    CHECK(t_open(file, O_RDWR) == -1 && R._errno == EROFS);
    CHECK(t_open(file, O_RDONLY | O_TRUNC) == -1 && R._errno == EROFS);
    CHECK(t_open(file, O_RDONLY | O_APPEND) == -1 && R._errno == EROFS);
    CHECK(t_open(other, O_WRONLY | O_CREAT) == -1 && R._errno == EROFS);
    CHECK(__syscalls.unlink_r(&R, file) == -1 && R._errno == EROFS);
    CHECK(__syscalls.rename_r(&R, file, other) == -1 && R._errno == EROFS);
    CHECK(__syscalls.rename_r(&R, "/tmp/nothing-here", other) == -1 && R._errno == EROFS);
    CHECK(__syscalls.link_r(&R, file, other) == -1 && R._errno == EROFS);
    CHECK(__syscalls.mkdir_r(&R, other, 0777) == -1 && R._errno == EROFS);
    CHECK(__syscalls.rmdir_r(&R, dir) == -1 && R._errno == EROFS);
    CHECK(__syscalls.truncate_r(&R, file, 0) == -1 && R._errno == EROFS);
    CHECK(__syscalls.chmod_r(&R, file, 0777) == -1 && R._errno == EROFS);
    CHECK(__syscalls.utime_r(&R, file, &times) == -1 && R._errno == EROFS);
    fd = t_open(file, O_RDONLY);
    CHECK(fd >= 0);
    CHECK(__syscalls.write_r(&R, fd, "x", 1) == -1 && R._errno == EBADF);
    CHECK(__syscalls.ftruncate_r(&R, fd, 0) == -1 && R._errno == EBADF);
    CHECK(__syscalls.fsync_r(&R, fd) == 0);
    t_close(fd);
    CHECK(same_file(file, "test.nes"));
}

static void ntfs_refuses_every_write(void) {
    plug(0, "ntfs-mbr.img");
    writes_are_refused("/ntfs0a:/");
}

static void exfat_refuses_every_write(void) {
    plug(0, "exfat-mbr.img");
    writes_are_refused("/exfat0:/");
}

static void other_paths_go_to_the_system(void) {
    char dir[] = "/tmp/usb-drives-test-XXXXXX", path[256];
    struct stat st;
    unsigned long before;
    int fd, found;
    sysFSStat fst;
    plug(0, "ntfs-mbr.img");
    CHECK(mkdtemp(dir) != NULL);
    snprintf(path, sizeof(path), "%s/save.srm", dir);
    before = host_passed();
    fd = t_open(path, O_WRONLY | O_CREAT | O_TRUNC);
    CHECK(fd >= 0 && fd < 0x5A00);
    CHECK(__syscalls.write_r(&R, fd, "saved", 5) == 5);
    CHECK(t_close(fd) == 0);
    CHECK(t_stat(path, &st) == 0 && st.st_size == 5);
    CHECK(count_entries(dir, "save.srm", 0, &found) == 1 && found);
    CHECK(ps3_usb_fs_stat(path, &fst) == 0 && fst.st_size == 5);
    CHECK(__syscalls.rename_r(&R, path, path) == 0);
    CHECK(__syscalls.unlink_r(&R, path) == 0);
    CHECK(__syscalls.rmdir_r(&R, dir) == 0);
    CHECK(host_passed() > before + 8);
    CHECK(t_open("/dev_hdd0/nothing", O_RDONLY) == -1 && R._errno == ENOENT);
}

static void sysfs_calls(const char* root, int port) {
    char path[256];
    sysFSStat st;
    sysFSDirent e;
    u64 nread;
    s32 fd;
    int files = 0, dirs = 0, other = 0;
    (void)port;
    CHECK(ps3_usb_fs_stat(root, &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR);
    snprintf(path, sizeof(path), "%sROMS/nes/test.nes", root);
    CHECK(ps3_usb_fs_stat(path, &st) == 0 && (st.st_mode & S_IFMT) == S_IFREG && st.st_size == 16 + 1024);
    CHECK(!(st.st_mode & S_IWUSR));
    snprintf(path, sizeof(path), "%sROMS/nes/missing.nes", root);
    CHECK(ps3_usb_fs_stat(path, &st) == FS_ENOENT);
    snprintf(path, sizeof(path), "%sROMS", root);
    CHECK(ps3_usb_fs_opendir(path, &fd) == 0 && fd >= 0x5B00);
    for (;;) {
        CHECK(ps3_usb_fs_readdir(fd, &e, &nread) == 0);
        if (!nread) break;
        if (e.d_type == 1) dirs++;
        else if (e.d_type == 2) files++;
        else other++;
        CHECK(e.d_namlen == strlen(e.d_name));
    }
    CHECK(dirs == 4 && files == 0 && other == 0);
    CHECK(ps3_usb_fs_closedir(fd) == 0);
    snprintf(path, sizeof(path), "%sNOPE", root);
    CHECK(ps3_usb_fs_opendir(path, &fd) == FS_ENOENT);
}

static void ntfs_sysfs_calls(void) {
    plug(0, "ntfs-mbr.img");
    sysfs_calls("/ntfs0a:/", 0);
}

static void exfat_sysfs_calls(void) {
    plug(0, "exfat-mbr.img");
    sysfs_calls("/exfat0:/", 0);
}

static void pulled_out_while_reading(const char* img, const char* root) {
    char path[256], buf[65536];
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    DIR* dir;
    int fd;
    plug(0, img);
    snprintf(path, sizeof(path), "%sROMS/psx/" UNI "/game.bin", root);
    fd = t_open(path, O_RDONLY);
    CHECK(fd >= 0 && t_read(fd, buf, sizeof(buf)) == sizeof(buf));
    snprintf(path, sizeof(path), "%sROMS/many", root);
    dir = __syscalls.opendir_r(&R, path);
    CHECK(dir != NULL && __syscalls.readdir_r(&R, dir) != NULL);
    lv2_host_pull(0);
    ps3_usb_drives_scan();
    CHECK(drives(d) == 0);
    CHECK(logged("was pulled out"));
    CHECK(t_read(fd, buf, sizeof(buf)) == -1 && R._errno == EIO);
    CHECK(t_seek(fd, 0, SEEK_SET) == -1);
    CHECK(t_close(fd) == 0);
    if (dir) {
        CHECK(__syscalls.readdir_r(&R, dir) == NULL);
        CHECK(__syscalls.closedir_r(&R, dir) == 0);
    }
    snprintf(path, sizeof(path), "%sROMS/nes/test.nes", root);
    CHECK(t_open(path, O_RDONLY) == -1);
    // plugged back in: mounted again at the next scan
    lv2_host_plug(0, image(img), 512, 0, 0);
    ps3_usb_drives_scan();
    CHECK(drives(d) == 1);
    CHECK(same_file(path, "test.nes"));
}

static void ntfs_pulled_out_while_reading(void) { pulled_out_while_reading("ntfs-mbr.img", "/ntfs0a:/"); }
static void exfat_pulled_out_while_reading(void) { pulled_out_while_reading("exfat-mbr.img", "/exfat0:/"); }

static void failing_drive(const char* img, const char* root) {
    char path[256];
    char* buf = malloc(4 * 1024 * 1024);
    long got = 0, n;
    int fd;
    plug(0, img);
    snprintf(path, sizeof(path), "%sROMS/psx/" UNI "/game.bin", root);
    fd = t_open(path, O_RDONLY);
    CHECK(fd >= 0);
    lv2_host_fail_after(0, 3);
    while ((n = t_read(fd, buf + got, 65536)) > 0) got += n;
    CHECK(n == -1 && R._errno == EIO && got < 3 * 1024 * 1024);
    CHECK(t_close(fd) == 0);
    ps3_usb_drives_unmount();
    free(buf);
}

static void ntfs_drive_failing_mid_read(void) { failing_drive("ntfs-mbr.img", "/ntfs0a:/"); }
static void exfat_drive_failing_mid_read(void) { failing_drive("exfat-mbr.img", "/exfat0:/"); }

static void open_file_limit(void) {
    int fds[65], i, opened = 0;
    plug(0, "exfat-mbr.img");
    for (i = 0; i < 65; i++)
        if ((fds[i] = t_open("/exfat0:/ROMS/nes/test.nes", O_RDONLY)) >= 0) opened++;
    CHECK(opened == 64 && fds[64] == -1 && R._errno == EMFILE);
    for (i = 0; i < 64; i++) t_close(fds[i]);
    CHECK(same_file("/exfat0:/ROMS/nes/test.nes", "test.nes"));
}

static void unmount_and_scan_again(void) {
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    struct stat st;
    plug(0, "ntfs-mbr.img");
    ps3_usb_drives_scan();  // nothing new: still one drive
    CHECK(drives(d) == 1);
    ps3_usb_drives_unmount();
    CHECK(drives(d) == 0);
    CHECK(!ps3_usb_drives_handles("/ntfs0a:/"));
    CHECK(t_stat("/ntfs0a:/ROMS", &st) == -1);  // passed to the system, which has no such path
    ps3_usb_drives_scan();
    CHECK(one_drive("/ntfs0a:/", "NTFS", "RRSX NTFS", 0));
    CHECK(same_file("/ntfs0a:/ROMS/nes/test.nes", "test.nes"));
}

// A drive plugged in while RetroRSX runs, with no scan after it: mounted when its path is first used.
static void plugged_in_later(const char* img, const char* root) {
    char path[256];
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    sysFSStat fst;
    struct stat st;
    plug_drives(0, NULL, NULL, 512, 0);
    snprintf(path, sizeof(path), "%sROMS/nes/test.nes", root);
    CHECK(t_stat(path, &st) == -1);
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(drives(d) == 0);
    CHECK(ps3_usb_fs_stat(path, &fst) == 0);
    CHECK(drives(d) == 1);
    CHECK(same_file(path, "test.nes"));
    // pulled out and plugged in again, still with no scan
    lv2_host_pull(0);
    ps3_usb_drives_scan();
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(same_file(path, "test.nes"));
    // another port's path does not mount it
    lv2_host_pull(0);
    ps3_usb_drives_scan();
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(t_stat("/ntfs1a:/ROMS", &st) == -1 && t_stat("/exfat1:/ROMS", &st) == -1);
    CHECK(drives(d) == 0);
}

// Pulled out and plugged back in while RetroRSX runs, with no scan in between: the mount is of the old device.
// Opening a file or a folder finds that out and mounts the drive afresh; so does a stat the cache cannot answer.
static void replugged(const char* img, const char* root) {
    char path[256], dir[256], missing[256];
    struct ps3_usb_drive d[PS3_USB_DRIVES_MAX];
    sysFSStat fst;
    struct stat st;
    s32 fd;
    DIR* dp;
    plug(0, img);
    snprintf(path, sizeof(path), "%sROMS/psx/" UNI "/game.bin", root);
    snprintf(dir, sizeof(dir), "%sROMS/many", root);
    snprintf(missing, sizeof(missing), "%sROMS/none.bin", root);
    CHECK(same_file(path, "game.bin"));
    // a missing file on a drive that answers leaves the mount alone
    CHECK(t_stat(missing, &st) == -1 && R._errno == ENOENT && !logged("was pulled out"));
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(same_file(path, "game.bin") && logged("was pulled out") && drives(d) == 1);
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(ps3_usb_fs_stat(path, &fst) == 0);
    CHECK(same_file(path, "game.bin"));
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(t_stat(path, &st) == 0);
    lv2_host_plug(0, image(img), 512, 0, 0);
    CHECK(ps3_usb_fs_opendir(dir, &fd) == 0 && ps3_usb_fs_closedir(fd) == 0);
    lv2_host_plug(0, image(img), 512, 0, 0);
    dp = __syscalls.opendir_r(&R, dir);
    CHECK(dp != NULL);
    if (dp) __syscalls.closedir_r(&R, dp);
    // seen by a scan too
    lv2_host_plug(0, image(img), 512, 0, 0);
    g_log[0] = 0;
    ps3_usb_drives_scan();
    CHECK(logged("was pulled out") && drives(d) == 1 && same_file(path, "game.bin"));
    // pulled out for good: the call fails and the drive goes
    lv2_host_pull(0);
    CHECK(t_open(path, O_RDONLY) == -1 && drives(d) == 0);
}

static void ntfs_replugged(void) { replugged("ntfs-mbr.img", "/ntfs0a:/"); }
static void exfat_replugged(void) { replugged("exfat-mbr.img", "/exfat0:/"); }

static void ntfs_plugged_in_later(void) { plugged_in_later("ntfs-mbr.img", "/ntfs0a:/"); }
static void exfat_plugged_in_later(void) { plugged_in_later("exfat-mbr.img", "/exfat0:/"); }

static void rewind_a_folder(void) {
    DIR* d;
    int first = 0, second = 0;
    plug(0, "ntfs-mbr.img");
    d = __syscalls.opendir_r(&R, "/ntfs0a:/ROMS/many");
    CHECK(d != NULL);
    if (!d) return;
    while (__syscalls.readdir_r(&R, d)) first++;
    __syscalls.rewinddir_r(&R, d);
    while (__syscalls.readdir_r(&R, d)) second++;
    __syscalls.closedir_r(&R, d);
    CHECK(first == 150 && second == 150);
}

// One entry a listing cannot read must not hide its folder: the rest is listed, the entry is left out and the
// log says which one it was. Unpatched, libntfs_ext failed to open each of these folders (or crashed, for half
// of a surrogate pair).
static void ntfs_entry_it_cannot_read_is_left_out(void) {
    int found;
    plug(0, "ntfs-odd.img");
    // a file record that is not in use
    CHECK(count_entries("/ntfs0a:/odd/record", "ok2.txt", 0, &found) == 2 && found);
    CHECK(logged("NTFS: skipped an entry (file record "));
    CHECK(logged(", its file record cannot be opened, error 2), name 0067 006f 006e 0065, in /ntfs0a:/odd/record"));
    // names no path can spell: three lines and a count of the rest
    g_log[0] = '\0';
    CHECK(count_entries("/ntfs0a:/odd/names", "ok1.txt", 0, &found) == 2 && found);
    CHECK(logged(", its name cannot be used in a path, error 84), name 0061 002f 0062, in /ntfs0a:/odd/names"));
    CHECK(logged("), name 0061 0000 0062, in /ntfs0a:/odd/names"));
    CHECK(logged("NTFS: skipped 2 more entries in /ntfs0a:/odd/names"));
    CHECK(same_file("/ntfs0a:/odd/names/ok2.txt", "b.txt"));
    // said once: menus open a folder many times
    g_log[0] = '\0';
    CHECK(count_entries("/ntfs0a:/odd/names", NULL, 0, &found) == 2);
    CHECK(count_entries("/ntfs0a:/odd/record", NULL, 0, &found) == 2);
    CHECK(!logged("skipped"));
    // the sysFs-shaped calls list the same
    {
        s32 fd = -1;
        sysFSDirent e;
        u64 got = 0;
        int n = 0;
        CHECK(ps3_usb_fs_opendir("/ntfs0a:/odd/record", &fd) == 0);
        while (ps3_usb_fs_readdir(fd, &e, &got) == 0 && got) n++;
        ps3_usb_fs_closedir(fd);
        CHECK(n == 2);
    }
}

// A colon in a name: unpatched, the listing ended at that entry (here the folder's first, so it read as empty)
// and no path with the name opened.
static void ntfs_colon_in_a_name(void) {
    int found;
    struct stat st;
    plug(0, "ntfs-odd.img");
    CHECK(count_entries("/ntfs0a:/odd/colon", "a:b", 0, &found) == 3 && found);
    CHECK(count_entries("/ntfs0a:/odd/colon", "ok2.txt", 0, &found) == 3 && found);
    CHECK(t_stat("/ntfs0a:/odd/colon/a:b", &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 16 + 1024);
    CHECK(same_file("/ntfs0a:/odd/colon/a:b", "test.nes"));
    CHECK(!logged("skipped"));
}

// Unusual names that were never a problem stay listed, with nothing in the log
static void ntfs_unusual_names_list(void) {
    static char longest[3 * 255 + 1];
    int found;
    for (int i = 0; i < 255; i++) memcpy(longest + 3 * i, "日", 3);
    plug(0, "ntfs-odd.img");
    CHECK(count_entries("/ntfs0a:/odd/fine", "Read", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", "READ", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", "dot.", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", "s ", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", ".DS_Store", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", "._ok1.txt", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", "😀", 0, &found) == 10 && found);
    CHECK(count_entries("/ntfs0a:/odd/fine", longest, 0, &found) == 10 && found);
    CHECK(same_file("/ntfs0a:/odd/fine/😀", "a.txt"));
    CHECK(count_entries("/ntfs0a:/odd", "fine", 1, &found) == 4 && found);
    CHECK(!logged("skipped"));
}

static const struct {
    const char* name;
    void (*run)(void);
} tests[] = {
#define T(f) {#f, f}
    T(ntfs_mbr_mounts_with_its_label), T(ntfs_reads_the_full_set), T(ntfs_reads_past_4_gib), T(file_dates_are_unix_time), T(ntfs_gpt_mounts),
    T(ntfs_gpt_two_partitions), T(ntfs_4096_byte_sectors), T(ntfs_hibernated_still_mounts),
    T(ntfs_past_2_tib_stays_hidden), T(exfat_mbr_reads_the_full_set), T(exfat_without_partition_table),
    T(exfat_on_a_drive_over_2_tib), T(fat32_is_not_ours), T(fat32_the_system_mounted_is_left_alone),
    T(mixed_drive_mounts_its_ntfs_partition), T(two_drives_at_once), T(sector_size_it_refuses),
    T(ntfs_refuses_every_write), T(exfat_refuses_every_write), T(other_paths_go_to_the_system),
    T(ntfs_sysfs_calls), T(exfat_sysfs_calls), T(ntfs_pulled_out_while_reading), T(exfat_pulled_out_while_reading),
    T(ntfs_drive_failing_mid_read), T(exfat_drive_failing_mid_read), T(open_file_limit), T(unmount_and_scan_again),
    T(ntfs_replugged), T(exfat_replugged), T(ntfs_plugged_in_later), T(exfat_plugged_in_later), T(rewind_a_folder),
    T(ntfs_entry_it_cannot_read_is_left_out), T(ntfs_colon_in_a_name), T(ntfs_unusual_names_list),
#undef T
};

int main(int argc, char** argv) {
    int ran = 0;
    void* probe;
    if (argc < 2) {
        fprintf(stderr, "usage: drive_tests IMAGES_DIR [TEST]\n");
        return 2;
    }
    // Keep every allocation on the low brk heap: libntfs_ext's ps3_io.c keeps pointers in int file handles.
    mallopt(M_MMAP_MAX, 0);
    mallopt(M_ARENA_MAX, 1);
    probe = malloc(64 * 1024 * 1024);
    if ((uintptr_t)probe >= 0x7FFFFFFF) {
        fprintf(stderr, "drive tests: the heap is above 2 GB (%p); build with -no-pie\n", probe);
        return 2;
    }
    free(probe);
    g_images = argv[1];
    ps3_usb_drives_log = capture;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        int before = g_failed;
        if (argc > 2 && strcmp(argv[2], tests[i].name)) continue;
        g_test = tests[i].name;
        tests[i].run();
        printf("%s  %s\n", g_failed == before ? "ok  " : "FAIL", g_test);
        ran++;
    }
    ps3_usb_drives_unmount();
    // Read-only: not one sector was written to any image
    g_test = "no sector written";
    CHECK(lv2_host_writes() == 0);
    printf("%d tests, %d checks, %d failed; %llu sectors read, %llu written\n", ran, g_checks, g_failed,
           (unsigned long long)lv2_host_reads(), (unsigned long long)lv2_host_writes());
    return g_failed || !ran ? 1 : 0;
}
