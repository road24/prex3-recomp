/* vfs_host.c: a host directory as a VFS backend (vfs.h). Names are matched
   without regard to case, one path part at a time, as on the original's
   Windows filesystem (the game asks for STAGE.CFG; the data has Stage.cfg). */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "vfs.h"

#ifdef _WIN32
#define host_fseek _fseeki64
#else
#define host_fseek fseeko
#endif

typedef struct {
  char root[1024];   /* with a trailing separator */
} HostCtx;

static int is_dir(const char *path)
{
  struct stat st;
  return stat(path,&st) == 0 && S_ISDIR(st.st_mode);
}

static int exists(const char *path)
{
  struct stat st;
  return stat(path,&st) == 0;
}

/* Builds root + path in out, replacing each part by the name that exists in
   that directory if only the case differs. With for_create, the last part
   may be missing (it keeps the given name). Returns 1 when the result can be
   used. */
static int resolve(const HostCtx *ctx,const char *path,int for_create,char *out,size_t size)
{
  char part[256];
  const char *p = path, *slash;
  size_t len, n;
  DIR *dir;
  struct dirent *e;
  int last, found;

  if (strlen(ctx->root) + strlen(path) + 1 > size) {
    return 0;
  }
  strcpy(out,ctx->root);
  strcat(out,path);
  if (exists(out)) {
    return 1;   /* exact case: the common case, no directory scan */
  }
  strcpy(out,ctx->root);
  len = strlen(out);
  while (*p != '\0') {
    slash = strchr(p,'/');
    n = slash != NULL ? (size_t)(slash - p) : strlen(p);
    last = slash == NULL;
    if (n >= sizeof(part) || len + n + 2 > size) {
      return 0;
    }
    memcpy(part,p,n);
    part[n] = '\0';
    found = 0;
    out[len] = '\0';
    dir = opendir(len > 0 ? out : ".");
    if (dir != NULL) {
      while ((e = readdir(dir)) != NULL) {
        if (strcasecmp(e->d_name,part) == 0) {
          memcpy(part,e->d_name,n);
          found = 1;
          break;
        }
      }
      closedir(dir);
    }
    if (!found && !(last && for_create)) {
      return 0;
    }
    memcpy(out + len,part,n);
    len += n;
    out[len] = '\0';
    if (!last) {
      out[len++] = '/';
      out[len] = '\0';
      p = slash + 1;
    }
    else {
      break;
    }
  }
  return 1;
}

static size_t host_read(void *handle,void *buf,size_t size)
{
  return fread(buf,1,size,(FILE *)handle);
}

static size_t host_write(void *handle,const void *buf,size_t size)
{
  return fwrite(buf,1,size,(FILE *)handle);
}

static int host_seek(void *handle,vfs_off offset)
{
  return host_fseek((FILE *)handle,offset,SEEK_SET) == 0 ? 0 : -1;
}

static vfs_off host_size(void *handle)
{
  struct stat st;
  fflush((FILE *)handle);
  return fstat(fileno((FILE *)handle),&st) == 0 ? (vfs_off)st.st_size : -1;
}

static void host_close(void *handle)
{
  fclose((FILE *)handle);
}

static void host_flush(void *handle)
{
  fflush((FILE *)handle);
}

static const VfsFileOps g_host_ops = {host_read,host_write,host_seek,host_size,host_close,host_flush};

static void *host_open(void *ctx,const char *path,int write,const VfsFileOps **ops)
{
  char full[1400];
  FILE *f;

  if (!resolve(ctx,path,write,full,sizeof(full)) || (!write && is_dir(full))) {
    return NULL;
  }
  f = fopen(full,write == 2 ? "ab" : write ? "wb" : "rb");
  if (f != NULL) {
    *ops = &g_host_ops;
  }
  return f;
}

static int host_remove(void *ctx,const char *path)
{
  char full[1400];
  return resolve(ctx,path,0,full,sizeof(full)) ? remove(full) : -1;
}

static int host_rename(void *ctx,const char *from,const char *to)
{
  char a[1400], b[1400];

  if (!resolve(ctx,from,0,a,sizeof(a)) || !resolve(ctx,to,1,b,sizeof(b))) {
    return -1;
  }
  remove(b);   /* rename does not replace an existing file on Windows */
  return rename(a,b);
}

static int host_mkdir(void *ctx,const char *path)
{
  char full[1400];

  if (!resolve(ctx,path,1,full,sizeof(full))) {
    return -1;
  }
  if (is_dir(full)) {
    return 0;
  }
#ifdef _WIN32
  return mkdir(full);
#else
  return mkdir(full,0777);
#endif
}

static void host_unmount(void *ctx)
{
  free(ctx);
}

int vfs_mount_host(const char *name,const char *directory,int writable)
{
  VfsBackend backend;
  HostCtx *ctx;
  size_t n;

  if (directory == NULL || !is_dir(directory)) {
    return 0;
  }
  ctx = calloc(1,sizeof(HostCtx));
  if (ctx == NULL || strlen(directory) + 2 > sizeof(ctx->root)) {
    free(ctx);
    return 0;
  }
  strcpy(ctx->root,directory);
  n = strlen(ctx->root);
  if (n > 0 && ctx->root[n - 1] != '/' && ctx->root[n - 1] != '\\') {
    strcat(ctx->root,"/");
  }
  backend.open = host_open;
  backend.remove = writable ? host_remove : NULL;
  backend.rename = writable ? host_rename : NULL;
  backend.mkdir = writable ? host_mkdir : NULL;
  backend.unmount = host_unmount;
  backend.ctx = ctx;
  if (!vfs_mount(name,&backend,writable)) {
    free(ctx);
    return 0;
  }
  return 1;
}
