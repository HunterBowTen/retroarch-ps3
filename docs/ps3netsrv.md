# PS3 Net Server (ps3netsrv)

RetroRSX can browse and play games straight from a [ps3netsrv](https://github.com/aldostools/ps3netsrv)
server on the LAN, over the network, without copying the files to a USB drive or the
PS3's internal disk. It is a built-in `ps3net://` VFS backend, like RetroArch's
`smb://` and `nfs://` backends. ps3netsrv listens on TCP port **38008** by default.

## Settings

Open **Settings → Network → PS3 Net Server Network Settings**:

| Setting | Key | Default | What it does |
| --- | --- | --- | --- |
| PS3 Net Server Address | `ps3net_server` | empty | Hostname or IP address of the ps3netsrv machine, optionally with a path below its share root (`192.168.1.20/Roms`). |
| PS3 Net Server Port | `ps3net_port` | `38008` | TCP port ps3netsrv listens on. |
| PS3 Net Server Timeout | `ps3net_timeout` | `5` | Seconds to wait for the server on each request, so a stopped server does not hang the menu. |

The port is always taken from **PS3 Net Server Port**; it is not part of the URL.

## Address form

A `ps3net://` address is `ps3net://host/path`:

- `host` is the ps3netsrv machine. If the URL carries no host (`ps3net:///path`), the
  configured **PS3 Net Server Address** is used. A host in the URL takes precedence over
  the configured address.
- `path` is relative to the server's share root. For a share rooted at `/games`
  containing `Roms/SNES/`, the URL is `ps3net://192.168.1.20/Roms/SNES/`.
- Paths containing `..` are refused. The backend is read-only.

## Browsing and playing

1. Set **PS3 Net Server Address** (and the port, if not 38008).
2. Open **Load Content → Browse PS3 Net Server**. The same root is added to the file
   browser's drive list.
3. Walk the share and pick a game. Content Scan and playlist refresh can also point at a
   `ps3net://host/path` folder.

Cores that support the VFS stream the file directly from the server. Cores that read files
with their own file I/O are staged automatically into the **Cache Directory** before they
start, and the temporary copy is removed when the content is unloaded. PlayStation `.cue`
sheets open their sibling `.bin` through the same backend, so several files can be open at
once.

Save files and save states stay on the PS3; ps3netsrv is used only for read-only content.
Cloud Sync has no PS3 Net Server driver.

## Notes

- The menu lists a `Browse PS3 Net Server` entry only while **PS3 Net Server Address** is set.
- The client uses one TCP connection per open file or directory, as ps3netsrv keeps one
  active file and one directory per connection.
- The backend is built with `HAVE_PS3NETCLIENT` (`libretro-common/net/net_ps3net.c` and
  `libretro-common/vfs/vfs_implementation_ps3net.c`).
- Verified on the host against a live ps3netsrv server: directory listing (53 entries),
  stat, open/read/seek with SHA-256, multiple open files, errors and closed-port timeouts.
  Verified on a PS3 with custom firmware 4.93: browsing the share and streaming games.
