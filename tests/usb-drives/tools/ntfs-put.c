// ntfs-put VOLUME LOCAL /PATH/ON/VOLUME [OFFSET]
// Puts a file on an NTFS file system image through ntfs-3g's own library (not the code under test), making its
// folders first; ntfscp can't make folders. With OFFSET the data is written at that byte offset, leaving a hole
// before it: NTFS stores the hole sparse, so a file of several GiB fits in a small image.
// ntfs-put VOLUME --mkdir /PATH makes just the folders.
// ntfs-put VOLUME --raw /FOLDER HEX... makes an empty file in the folder whose name is those UTF-16 code units
// (hexadecimal), whatever they are: a name no path could spell, such as half of a surrogate pair. Prints the
// number of the file's MFT record.
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <ntfs-3g/attrib.h>
#include <ntfs-3g/dir.h>
#include <ntfs-3g/inode.h>
#include <ntfs-3g/unistr.h>
#include <ntfs-3g/volume.h>

static ntfs_volume* vol;

static void die(const char* what) {
    fprintf(stderr, "ntfs-put: %s: %s\n", what, strerror(errno));
    exit(1);
}

// The inode of path's folder, made if missing (every level)
static ntfs_inode* folder(const char* path) {
    char part[4096] = "";
    const char* at = path;
    ntfs_inode* dir = ntfs_pathname_to_inode(vol, NULL, "/");
    if (!dir) die("root");
    while (*at == '/') at++;
    while (*at) {
        const char* end = strchr(at, '/');
        size_t len = end ? (size_t)(end - at) : strlen(at);
        char name[1024];
        ntfs_inode* next;
        snprintf(name, sizeof(name), "%.*s", (int)len, at);
        strcat(part, "/");
        strcat(part, name);
        if (!(next = ntfs_pathname_to_inode(vol, NULL, part))) {
            ntfschar* uname = NULL;
            int ulen = ntfs_mbstoucs(name, &uname);
            if (ulen < 0) die(name);
            if (!(next = ntfs_create(dir, const_cpu_to_le32(0), uname, (u8)ulen, S_IFDIR))) die(part);
            free(uname);
        }
        ntfs_inode_close(dir);
        dir = next;
        at += len;
        while (*at == '/') at++;
    }
    return dir;
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: ntfs-put VOLUME LOCAL /PATH [OFFSET] | VOLUME --mkdir /PATH | VOLUME --raw /FOLDER HEX...\n");
        return 2;
    }
    if (!(vol = ntfs_mount(argv[1], 0))) die(argv[1]);
    if (!strcmp(argv[2], "--mkdir")) {
        ntfs_inode_close(folder(argv[3]));
    } else if (!strcmp(argv[2], "--raw")) {
        ntfschar uname[255];
        int ulen = 0;
        ntfs_inode *dir = folder(argv[3]), *file;
        for (int i = 4; i < argc && ulen < 255; i++) uname[ulen++] = cpu_to_le16((u16)strtoul(argv[i], NULL, 16));
        if (!ulen || !(file = ntfs_create(dir, const_cpu_to_le32(0), uname, (u8)ulen, S_IFREG))) die("raw name");
        printf("%llu\n", (unsigned long long)file->mft_no);
        ntfs_inode_close(file);
        ntfs_inode_close(dir);
    } else {
        char parent[4096];
        const char* slash = strrchr(argv[3], '/');
        const char* base = slash ? slash + 1 : argv[3];
        long long offset = argc > 4 ? atoll(argv[4]) : 0;
        ntfschar* uname = NULL;
        int ulen = ntfs_mbstoucs(base, &uname);
        ntfs_inode *dir, *file;
        ntfs_attr* data;
        FILE* in = fopen(argv[2], "rb");
        char buf[65536];
        size_t n;
        if (!in) die(argv[2]);
        snprintf(parent, sizeof(parent), "%.*s", slash ? (int)(slash - argv[3]) : 0, argv[3]);
        dir = folder(parent);
        if (ulen < 0 || !(file = ntfs_create(dir, const_cpu_to_le32(0), uname, (u8)ulen, S_IFREG))) die(argv[3]);
        if (!(data = ntfs_attr_open(file, AT_DATA, AT_UNNAMED, 0))) die("data");
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
            if (ntfs_attr_pwrite(data, offset, (s64)n, buf) != (s64)n) die("write");
            offset += (long long)n;
        }
        fclose(in);
        ntfs_attr_close(data);
        ntfs_inode_close(file);
        ntfs_inode_close(dir);
        free(uname);
    }
    if (ntfs_umount(vol, FALSE)) die("unmount");
    return 0;
}
