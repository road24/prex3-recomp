/* vfs.h: virtual filesystem (rebuild). Every file the game reads or writes
   goes through here, so where the data lives (a directory today; a disc image
   such as bin/cue or CHD, a console's romfs later) is decided only by what is
   mounted at startup.

   Paths are the game's own: '\' or '/' separators, any letter case, relative
   to the VFS current directory (vfs_chdir) or absolute from the VFS root with
   a leading separator. The VFS never changes the process directory.

   Mount points (multiplatform-support.md, section 2): every mount is a
   top-level folder, /data (the game data, read-only), /save (eeprom.bin) and
   /dev (developer and test files). A path's first part selects the mount; a
   folder under the root that is not mounted does not resolve. A mount point
   may have several backends: reads look from the last mounted to the first,
   writes, removes, renames and mkdir go to the last writable one (and fail
   if there is none). */
#ifndef VFS_H
#define VFS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

#ifdef PIU_ORIGINAL
typedef int vfs_off;          /* the original passes 32-bit file offsets (matching build only) */
#else
typedef long long vfs_off;
#endif

/* A backend: one source of files. open returns a backend handle and sets
   *ops, or returns NULL. path is normalized ('/' separators, no leading
   separator, no "." or ".." parts) but keeps the game's letter case. */
typedef struct VfsFileOps {
  size_t (*read)(void *handle,void *buf,size_t size);
  size_t (*write)(void *handle,const void *buf,size_t size);   /* NULL if read-only */
  int (*seek)(void *handle,vfs_off offset);                     /* absolute; 0 on success */
  vfs_off (*size)(void *handle);
  void (*close)(void *handle);
  void (*flush)(void *handle);                                  /* may be NULL */
} VfsFileOps;

typedef struct VfsBackend {
  void *(*open)(void *ctx,const char *path,int write,const VfsFileOps **ops);
  int (*remove)(void *ctx,const char *path);                    /* 0 on success; NULL if read-only */
  int (*rename)(void *ctx,const char *from,const char *to);     /* 0 on success; NULL if read-only */
  int (*mkdir)(void *ctx,const char *path);                     /* 0 on success; NULL if read-only */
  void (*unmount)(void *ctx);
  void *ctx;
} VfsBackend;

typedef struct VfsFile VfsFile;

/* Mounting (the platform, at startup). name is the mount point without
   slashes ("data"). Returns 1 on success. */
int vfs_mount(const char *name,const VfsBackend *backend,int writable);
int vfs_mount_host(const char *name,const char *directory,int writable);   /* vfs_host.c */
int vfs_is_mounted(const char *name);
void vfs_unmount_all(void);

/* Files. mode as fopen: "r", "rb", "rt" read; "w", "wb" create or truncate
   on the writable mount; "a", "ab" append to it. 't' (text) makes vfs_gets
   drop the '\r' of "\r\n", as the original's text-mode fgets did. */
VfsFile *vfs_open(const char *path,const char *mode);
size_t vfs_read(void *buf,size_t size,size_t count,VfsFile *file);
size_t vfs_write(const void *buf,size_t size,size_t count,VfsFile *file);
int vfs_seek(VfsFile *file,vfs_off offset,int whence);   /* SEEK_SET/CUR/END; 0 on success */
vfs_off vfs_tell(VfsFile *file);
vfs_off vfs_size(VfsFile *file);
char *vfs_gets(char *buf,int max,VfsFile *file);         /* as fgets */
int vfs_printf(VfsFile *file,const char *fmt,...);       /* as fprintf (up to 4 KB per call) */
int vfs_eof(VfsFile *file);
void vfs_flush(VfsFile *file);
void vfs_close(VfsFile *file);

/* Whole file into a malloc'ed buffer (one extra 0 byte after the data).
   Returns NULL if it cannot be read. */
void *vfs_load(const char *path,size_t *size);

int vfs_remove(const char *path);                    /* 0 on success */
int vfs_rename(const char *from,const char *to);     /* 0 on success; same mount point only */
int vfs_mkdir(const char *path);                     /* 0 on success or if it exists */

/* The VFS current directory, which relative paths start from: "" is the
   root. vfs_getcwd returns it with a leading '/'. */
int vfs_chdir(const char *path);
const char *vfs_getcwd(void);

/* Normalizes path against the current directory into out (see above).
   Returns 0 if it does not fit or leaves the root. */
int vfs_normalize(const char *path,char *out,size_t out_size);

#ifdef __cplusplus
}
#endif

#ifdef PIU_ORIGINAL
/* The original program has no VFS: stx.c, stage_cfg.c and system.cpp call the C runtime at these sites (fopen ...
   fclose, _chdir). With PIU_ORIGINAL (tools/match, tools/link) the names used in those bodies are the CRT's, so the
   linked EXE calls the CRT directly, as PIU32.EXE does. */
#include <stdio.h>
#include <direct.h>
#define VfsFile FILE
#define vfs_open fopen
#define vfs_read fread
#define vfs_write fwrite
#define vfs_seek fseek
#define vfs_tell ftell
#define vfs_gets fgets
#define vfs_close fclose
#define vfs_chdir chdir
#endif

#endif
