/* Which files a scan for games leaves out of a list (RetroArch's retrorsx/scan_rules.h, used by its scan in
 * tasks/task_database.c): run it only through scripts/playlists-test.sh, which does so in a container.
 *   scan_rules_test EXTS FILE...     EXTS: the scan's extensions, "gdi|cue", or "" for every file
 * Prints one line for each file: "skip" or "list". */
#include <stdio.h>

#include <lists/string_list.h>
#include <scan_rules.h>

int main(int argc, char **argv)
{
   int i;
   struct string_list *exts = argc > 1 && *argv[1] ? string_split(argv[1], "|") : NULL;
   for (i = 2; i < argc; i++)
      puts(retrorsx_scan_cue_has_gdi(argv[i], exts) ? "skip" : "list");
   if (exts)
      string_list_free(exts);
   return 0;
}
