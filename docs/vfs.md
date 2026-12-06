# Calix VFS

Calix currently mounts a volatile RAMFS root. The VFS exposes path resolution, directory creation/listing, regular file creation, open/read/write/seek/close, and stat metadata. Initial locations include `/dev`, `/etc`, `/home`, `/tmp`, `/var`, `/system`, and `/usr`.

Files are lost at shutdown. A persistent filesystem needs a block-device abstraction, storage controller driver, on-disk format, and mount/recovery logic; these are not yet implemented.
