// The folders of a share that hold a system's games, and the share's games in a system's game list: RetroArch's own code
// (retrorsx/net_share_names.h, given as NS_NAMES_H), against the real ps3netsrv on Linux, where "snes" and
// "SNES" are two folders: the test first proves that the server tells upper from lower case.
//
//   names_test PORT      a ps3netsrv serves the share of make_share.py on PORT
#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ps3_net_share.h"
#include "host_calls.h"

#include NS_NAMES_H

#define ROMS PS3_NET_SHARE_ROOT_DIR "ROMS"

// As RetroArch's compat_strcasestr(), which the menu's search uses on a game's label
char* strcasestr(const char* haystack, const char* needle);

static int failed;
static void check(int ok, const char* name) {
    printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
    failed += !ok;
}

// The folders of dir, as the server spells them
static int folders_of(const char* dir, char names[][64], int max) {
    DIR* d = t_opendir(dir);
    struct dirent* e;
    int n = 0;
    if (!d) return -1;
    while ((e = t_readdir(d)))
        if (e->d_type == DT_DIR && strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && n < max)
            snprintf(names[n++], 64, "%.63s", e->d_name);
    t_closedir(d);
    return n;
}

static int cmp(const void* a, const void* b) { return strcmp((const char*)a, (const char*)b); }

// The folders of the share that the scan takes for a system, sorted and joined by spaces: what
// net_share_scan_system does with the one listing of ROMS (and one of "ports" for "ports/doom")
static const char* system_folders(const char* folder, char roms[][64], int count) {
    static char out[1024];
    char found[16][160];
    int n = 0, i;
    const char* slash = strchr(folder, '/');
    for (i = 0; i < count && n < 16; i++)
        if (retrorsx_net_share_folder_is(folder, roms[i])) snprintf(found[n++], 160, "%s", roms[i]);
    if (slash) {
        char outer[64], inner[32][64], dir[256];
        snprintf(outer, sizeof(outer), "%.*s", (int)(slash - folder), folder);
        for (i = 0; i < count && n < 16; i++) {
            int j, m;
            if (!retrorsx_net_share_same(outer, roms[i])) continue;
            snprintf(dir, sizeof(dir), ROMS "/%s", roms[i]);
            m = folders_of(dir, inner, 32);
            for (j = 0; j < m && n < 16; j++)
                if (retrorsx_net_share_same(slash + 1, inner[j])) snprintf(found[n++], 160, "%s/%s", roms[i], inner[j]);
        }
    }
    qsort(found, (size_t)n, sizeof(found[0]), cmp);
    out[0] = '\0';
    for (i = 0; i < n; i++) {
        if (i) strcat(out, " ");
        strcat(out, found[i]);
    }
    return out;
}

static int opens(const char* path) {
    int fd = t_open(path, O_RDONLY);
    if (fd >= 0) t_close(fd);
    return fd >= 0;
}

// A list as RetroArch writes it, of the games given as "path|label" strings
static char* list_of(const char* name, const char* folder, const char* const* games, int n) {
    char* s = malloc(4096 + (size_t)n * 600);
    int i, at;
    at = sprintf(s,
                 "{\n  \"version\": \"1.5\",\n  \"default_core_path\": \"/c/x.SELF\",\n  \"default_core_name\": \"X\",\n"
                 "  \"scan_content_dir\": \"%s\",\n  \"scan_file_exts\": \"sfc\",\n  \"items\": [",
                 folder);
    for (i = 0; i < n; i++) {
        const char* bar = strchr(games[i], '|');
        at += sprintf(s + at,
                      "%s\n    {\n      \"path\": \"%.*s\",\n      \"label\": \"%s\",\n      \"core_path\": \"DETECT\",\n"
                      "      \"core_name\": \"DETECT\",\n      \"crc32\": \"00000000|crc\",\n      \"db_name\": \"%s\"\n    }",
                      i ? "," : "", (int)(bar - games[i]), games[i], bar + 1, name);
    }
    sprintf(s + at, "%s]\n}\n", n ? "\n  " : "");
    return s;
}

static int count_of(const char* text, const char* what) {
    int n = 0;
    for (; (text = strstr(text, what)); text += strlen(what)) n++;
    return n;
}

// Brackets and quotes pair up: a text a JSON reader will take
static int balanced(const char* s) {
    int depth = 0, in = 0;
    for (; *s; s++) {
        if (in) {
            if (*s == '\\' && s[1]) s++;
            else if (*s == '"') in = 0;
        } else if (*s == '"')
            in = 1;
        else if (*s == '{' || *s == '[')
            depth++;
        else if (*s == '}' || *s == ']')
            depth--;
        if (depth < 0) return 0;
    }
    return depth == 0 && !in;
}

static void test_names(void) {
    check(retrorsx_net_share_folder_is("snes", "snes") && retrorsx_net_share_folder_is("snes", "SNES") &&
              retrorsx_net_share_folder_is("snes", "Snes"),
          "a system's folder in lower, upper and mixed case");
    check(retrorsx_net_share_folder_is("megadrive", "GENESIS") && retrorsx_net_share_folder_is("megadrive", "genesis") &&
              retrorsx_net_share_folder_is("megadrive", "MEGAD") && retrorsx_net_share_folder_is("megadrive", "GEN") &&
              retrorsx_net_share_folder_is("mastersystem", "MASTER") && retrorsx_net_share_folder_is("gamegear", "GG") &&
              retrorsx_net_share_folder_is("pcengine", "PCE") && retrorsx_net_share_folder_is("pcengine", "PCECD") &&
              retrorsx_net_share_folder_is("wonderswan", "WSWAM") && retrorsx_net_share_folder_is("snes", "SNES9X_NEXT") &&
              retrorsx_net_share_folder_is("gb", "GBC") && retrorsx_net_share_folder_is("ports/doom", "DOOM"),
          "webMAN MOD's names for a system, in any case");
    check(!retrorsx_net_share_folder_is("snes", "NES") && !retrorsx_net_share_folder_is("nes", "SNES") &&
              !retrorsx_net_share_folder_is("megadrive", "GENES") && !retrorsx_net_share_folder_is("megadrive", "GENESISX") &&
              !retrorsx_net_share_folder_is("megadrive", "GE") && !retrorsx_net_share_folder_is("gb", "GBA") &&
              !retrorsx_net_share_folder_is("gba", "GB") && !retrorsx_net_share_folder_is("ngp", "NGPCX") &&
              !retrorsx_net_share_folder_is("snes", "") && !retrorsx_net_share_folder_is("ports/doom", "ports") &&
              !retrorsx_net_share_folder_is("ports/doom", "doom ") && !retrorsx_net_share_folder_is("cps", "FBNEO") &&
              !retrorsx_net_share_folder_is("snes", "JUNK"),
          "no other name: a part of a name, a longer name, another system's, an unknown folder");
}

static void test_share(void) {
    char roms[64][64], msg[400];
    int count = folders_of(ROMS, roms, 64);
    const char* got;
    // The proof that this server is one that tells the cases apart
    check(opens(ROMS "/SNES/upper.smc") && !opens(ROMS "/snes/upper.smc") && opens(ROMS "/snes/game0.sfc") &&
              !opens(ROMS "/SNES/game0.sfc") && opens(ROMS "/Gba/mixed.gba") && !opens(ROMS "/gba/mixed.gba"),
          "this server tells upper case from lower: a game opens under its folder's real spelling only");
    snprintf(msg, sizeof(msg), "one listing of ROMS gives its folders (%d)", count);
    check(count >= 8, msg);

    got = system_folders("snes", roms, count);
    snprintf(msg, sizeof(msg), "snes and SNES are both the Super Nintendo's (%s)", got);
    check(!strcmp(got, "SNES snes"), msg);
    got = system_folders("gba", roms, count);
    snprintf(msg, sizeof(msg), "a folder in mixed case, spelled as the server has it (%s)", got);
    check(!strcmp(got, "Gba"), msg);
    got = system_folders("megadrive", roms, count);
    snprintf(msg, sizeof(msg), "our folder and webMAN MOD's for one system (%s)", got);
    check(!strcmp(got, "GENESIS megadrive"), msg);
    got = system_folders("ports/doom", roms, count);
    snprintf(msg, sizeof(msg), "a folder in a folder, and webMAN MOD's one folder for it (%s)", got);
    check(!strcmp(got, "DOOM Ports/Doom"), msg);
    got = system_folders("nes", roms, count);
    snprintf(msg, sizeof(msg), "a system with one folder keeps it (%s)", got);
    check(!strcmp(got, "nes"), msg);
    check(!*system_folders("n64", roms, count) && !*system_folders("gb", roms, count), "a system with no folder gets none");
    {
        // JUNK is no system's; snes.txt is a file named like a folder
        static const char* const all[] = {"nes", "snes", "gb", "gba", "virtualboy", "pokemini", "gameandwatch", "megadrive",
            "mastersystem", "gamegear", "segacd", "sg1000", "sega32x", "n64", "psx", "pcengine", "supergrafx", "ngp",
            "neogeocd", "wonderswan", "atari2600", "atari7800", "atarilynx", "intellivision", "vectrex", "arcade", "neogeo",
            "cps", "colecovision", "amiga", "c64", "zxspectrum", "amstradcpc", "msx", "atari800", "ports/doom"};
        size_t i;
        int junk = 0, file = 0;
        for (i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
            const char* f = system_folders(all[i], roms, count);
            if (strstr(f, "JUNK")) junk++;
            if (strstr(f, "snes.txt")) file++;
        }
        check(!junk && !file, "an unknown folder and a file named like a folder are nobody's");
    }
}

// The share's games in a system's own list: the games of a drive stay, the share's are replaced by what a scan found
static void test_lists(void) {
    #define USB "/dev_usb000/ROMS/snes"
    const char* main_name = "Nintendo - Super Nintendo Entertainment System.lpl";
    const char* scan1 = "Nintendo - Super Nintendo Entertainment System (ps3net scan 1).lpl";
    const char* scan2 = "Nintendo - Super Nintendo Entertainment System (ps3net scan 2).lpl";
    static const char* const local[] = {USB "/Alpha.sfc|Alpha", USB "/q\\\"uote}].sfc|My own name", USB "/Zeta.sfc|Zeta"};
    static const char* const found1[] = {ROMS "/snes/game0.sfc|game0", ROMS "/snes/A/A0.sfc|A0", ROMS "/snes/noname.sfc|"};
    static const char* const found2[] = {ROMS "/SNES/upper.sfc|upper", ROMS "/snes/game0.sfc|game0", ROMS "/SNES/game0.sfc|game0",
                                         USB "/stray.sfc|stray"};
    static const char* const later1[] = {ROMS "/snes/game0.sfc|game0", ROMS "/snes/new.sfc|new"};
    char* own = list_of(main_name, USB, local, 3);
    char* none = list_of(main_name, USB, NULL, 0);
    char* a = list_of(scan1, ROMS "/snes", found1, 3);
    char* b = list_of(scan2, ROMS "/SNES", found2, 4);
    char* c = list_of(scan1, ROMS "/snes", later1, 2);
    char* no_games = list_of(scan1, ROMS "/snes", NULL, 0);
    const char* two[2];
    const char* one[1];
    unsigned games = 99, on_share = 0, elsewhere = 0;
    char *mixed, *again, *renamed, *later, *gone, *fresh, *carried, *lone;
    char* at;

    two[0] = a;
    two[1] = b;
    mixed = retrorsx_net_share_mix(own, two, 2, main_name, 0, &games);
    check(mixed && games == 5 && count_of(mixed, "\"path\"") == 8,
          "the share's games are added to the system's list (5 from two folders, beside 3 of the drive)");
    check(mixed && count_of(mixed, "\"label\": \"[ps3net] ") == 5 && strstr(mixed, "\"label\": \"[ps3net] game0\"") &&
              strstr(mixed, "\"label\": \"Alpha\"") && strstr(mixed, "\"label\": \"My own name\"") && strstr(mixed, "\"label\": \"Zeta\""),
          "each of them is marked \"[ps3net] \", the drive's games are not");
    check(mixed && strstr(mixed, "\"label\": \"[ps3net] noname\""), "a game without a label is marked with its file's name");
    check(mixed && count_of(mixed, ROMS "/snes/game0.sfc\"") == 1 && strstr(mixed, "\"" ROMS "/SNES/game0.sfc\"") &&
              strstr(mixed, "\"" ROMS "/SNES/upper.sfc\""),
          "a path two scans have is there once; SNES/game0 and snes/game0 are two games, spelled as the server has them");
    check(mixed && !strstr(mixed, "ps3net scan") && !strstr(mixed, "stray") && count_of(mixed, main_name) == 8,
          "every game says it is of the system's list; a scan's game that is not on the share is not taken");
    check(mixed && balanced(mixed) && strstr(mixed, "q\\\"uote}].sfc") && strstr(mixed, "\"scan_content_dir\": \"" USB "\"") &&
              strstr(mixed, "\"default_core_path\": \"/c/x.SELF\""),
          "the text is a list still, and the list's own settings and folder are the drive's");
    at = mixed ? strstr(mixed, "\"items\"") : NULL;
    check(at && strstr(at, "Alpha") < strstr(at, "My own name") && strstr(at, "My own name") < strstr(at, "Zeta") &&
              strstr(at, "Zeta") < strstr(at, "[ps3net]"),
          "the drive's games keep their order");
    retrorsx_net_share_list_games(mixed ? mixed : "", &on_share, &elsewhere);
    check(on_share == 5 && elsewhere == 3, "counting a list's games on the share and elsewhere");

    again = mixed ? retrorsx_net_share_mix(mixed, two, 2, main_name, 0, &games) : NULL;
    check(again && games == 5 && !strcmp(again, mixed), "a second scan that finds the same changes nothing, to the letter");

    // The user renamed a game of the share and gave it a core: both stay while the game is on the share
    renamed = mixed ? strdup(mixed) : NULL;
    if (renamed && (at = strstr(renamed, "\"[ps3net] game0\",\n      \"core_path\": \"DETECT\""))) {
        memcpy(at, "\"My Game 00000.\"", 16);
        memcpy(strstr(at, "DETECT"), "/c/y.S", 6);
    }
    one[0] = c;
    later = renamed ? retrorsx_net_share_mix(renamed, one, 1, main_name, 0, &games) : NULL;
    check(later && games == 2 && count_of(later, "\"path\"") == 5,
          "a later scan: the games gone from the share are gone from the list, a new one is added");
    check(later && strstr(later, "\"label\": \"My Game 00000.\",\n      \"core_path\": \"/c/y.S\"") && !strstr(later, "[ps3net] game0\"") &&
              strstr(later, "\"label\": \"[ps3net] new\""),
          "a game that is still there keeps the name and the core the user gave it");
    check(later && !strstr(later, "upper") && !strstr(later, "A0") && strstr(later, "Alpha") && strstr(later, "My own name") &&
              strstr(later, "Zeta") && balanced(later),
          "and the drive's games are all there");

    gone = mixed ? retrorsx_net_share_mix(mixed, NULL, 0, main_name, 0, &games) : NULL;
    check(gone && games == 0 && !strcmp(gone, own), "a system whose folder left the share: its list is the drive's games again, to the letter");
    one[0] = no_games;
    free(gone);
    gone = mixed ? retrorsx_net_share_mix(mixed, one, 1, main_name, 0, &games) : NULL;
    check(gone && games == 0 && !strcmp(gone, own), "the same for a folder that is there and empty");

    one[0] = a;
    fresh = retrorsx_net_share_mix(none, one, 1, main_name, 0, &games);
    check(fresh && games == 3 && balanced(fresh) && count_of(fresh, "\"path\"") == 3 && !strstr(fresh, "[,") && !strstr(fresh, ",\n  ]"),
          "into a list with no games (a system no drive has games of)");
    lone = fresh ? retrorsx_net_share_mix(fresh, NULL, 0, main_name, 0, &games) : NULL;
    check(lone && !strcmp(lone, none), "and out of it again: the empty list, to the letter");

    // At start, a list with only the share's games is made again for a drive that has the system's games now
    one[0] = fresh;
    carried = fresh ? retrorsx_net_share_mix(own, one, 1, main_name, 1, &games) : NULL;
    check(carried && games == 3 && count_of(carried, "[ps3net] ") == 3 && !strstr(carried, "[ps3net] [ps3net]") &&
              count_of(carried, "\"path\"") == 6 && balanced(carried),
          "the share's games carried into a list made anew keep their one mark");

    check(!retrorsx_net_share_mix("junk", two, 2, main_name, 0, &games) &&
              !retrorsx_net_share_mix("{ \"items\": [ { \"path\": \"x", two, 2, main_name, 0, &games),
          "a text that is no list is left as it is");
    one[0] = "junk";
    free(gone);
    gone = retrorsx_net_share_mix(own, one, 1, main_name, 0, &games);
    check(gone && !strcmp(gone, own), "a scan's list that is no list adds nothing");

    check(!strcmp(retrorsx_net_share_plain_label("[ps3net] Game (USA)"), "Game (USA)") &&
              !strcmp(retrorsx_net_share_plain_label("Game [ps3net] x"), "Game [ps3net] x") &&
              !strcmp(retrorsx_net_share_plain_label("[PS3NET] Game"), "[PS3NET] Game") && !retrorsx_net_share_plain_label(NULL),
          "box art goes by the name without the mark");
    check(retrorsx_net_share_path_is(ROMS "/snes/a.sfc") && !retrorsx_net_share_path_is(USB "/a.sfc") &&
              !retrorsx_net_share_path_is("/ps3net:x") && !retrorsx_net_share_path_is(NULL),
          "a game is of the share by its path");
    // The menu's search looks for the typed text anywhere in the label, in any case (strcasestr)
    check(strcasestr("[ps3net] Game (USA)", "ps3net") && strcasestr("[ps3net] Game (USA)", "PS3NET") &&
              strcasestr("[ps3net] Game (USA)", "[ps3net]") && !strcasestr("Alpha", "ps3net"),
          "a search for ps3net finds the marked labels, with or without the brackets, in any case");
    free(own);
    free(none);
    free(a);
    free(b);
    free(c);
    free(no_games);
    free(mixed);
    free(again);
    free(renamed);
    free(later);
    free(gone);
    free(fresh);
    free(lone);
    free(carried);
    #undef USB
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    setvbuf(stdout, NULL, _IOLBF, 0);
    test_names();
    ps3_net_share_configure("127.0.0.1", (unsigned)atoi(argv[1]), 5);
    test_share();
    ps3_net_share_configure("", 0, 0);
    test_lists();
    printf("%d failed (the names of the share's folders, the joining of lists)\n", failed);
    return failed != 0;
}
