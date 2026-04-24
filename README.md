# extmap

Dump a file's extent map via `FS_IOC_FIEMAP`. Linux only.

Decodes the extent flags that matter on modern kernels: `shared` (reflinks on
xfs/btrfs), `unwritten` (fallocate), `delalloc`, `inline`, `tail`, and the
rest. Unknown flags fall through as raw hex.

## Build

```
make
```

## Use

```
$ ./extmap ~/.bash_history
../.bash_history (74882 bytes):
#       Logical          Physical         Length           Flags
0       0                366f347000       e000             -
1       e000             ee7bcc000        1000             -
2       f000             3214f5e000       1000             -
3       10000            3309754000       2000             -
4       12000            3a5d236000       1000             last
```

All columns are bytes, hex. To cross-check against `debugfs` (which prints
filesystem blocks), shift physical right by 12 for 4K blocks:

```
$ sudo debugfs -R "dump_extents <INODE>" /dev/DEVICE
```

## Notes

- Sets `FIEMAP_FLAG_SYNC`, so recently-written files report their true on-disk
  layout rather than delalloc placeholders. Can be slow on large dirty files.
- Uses a bounded 32-extent buffer and loops until `FIEMAP_EXTENT_LAST`, so
  memory is constant regardless of file size.
- Refuses non-regular files.

## Prior art

Colin Ian King's 2010 fiemap(1) demo.
