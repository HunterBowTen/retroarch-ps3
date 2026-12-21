/* Game lists that follow a drive whose path changed (patch 0032), with real folders named like the
 * PS3's drives: run it only through scripts/playlists-test.sh, which does so in a container.
 *   follow_drive_test DRIVE...     the NTFS and exFAT drives "mounted", for example /ntfs1a:/ */
#include <stdio.h>
#include <string.h>

#include <ps3_usb_drives.h>
#include "defaults.h"
#include "frontend/drivers/platform_ps3_paths.h"

struct defaults g_defaults;
static struct ps3_usb_drive mounted[PS3_USB_DRIVES_MAX];
static size_t mounted_count;

size_t ps3_usb_drives_list(struct ps3_usb_drive *out, size_t max)
{
   size_t n = mounted_count < max ? mounted_count : max;
   memcpy(out, mounted, n * sizeof(*out));
   return n;
}

int main(int argc, char **argv)
{
   int i;
   for (i = 1; i < argc && mounted_count < PS3_USB_DRIVES_MAX; i++)
      snprintf(mounted[mounted_count++].root, sizeof(mounted[0].root), "%s", argv[i]);
   snprintf(g_defaults.dirs[DEFAULT_DIR_PLAYLIST],
         sizeof(g_defaults.dirs[DEFAULT_DIR_PLAYLIST]), "/lists");
   ps3_user_playlists_seed("/pkg");
   return 0;
}
