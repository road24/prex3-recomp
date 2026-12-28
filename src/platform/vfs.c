/* vfs.c: the virtual filesystem's mounts, paths and files (vfs.h). The
   backends (vfs_host.c, later disc images) only open, read and seek. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vfs.h"

#define VFS_MAX_MOUNTS 8
#define VFS_PATH_MAX 512

struct VfsFile {
  const VfsFileOps *ops;
  void *handle;
  vfs_off pos;
  int text;
  int eof;
};

static struct {
  char name[16];   /* mount point: the first path part, e.g. "data" for /data */
  VfsBackend backend;
  int writable;
} g_mounts[VFS_MAX_MOUNTS];
static int g_mount_count;
static char g_cwd[VFS_PATH_MAX];   /* normalized, "" = root */
static char g_cwd_shown[VFS_PATH_MAX + 1];

int vfs_mount(const char *name,const VfsBackend *backend,int writable)
{
  if (g_mount_count == VFS_MAX_MOUNTS || backend == NULL || backend->open == NULL ||
      name == NULL || name[0] == '\0' || strchr(name,'/') != NULL ||
      strlen(name) >= sizeof(g_mounts[0].name)) {
    return 0;
  }
  strcpy(g_mounts[g_mount_count].name,name);
  g_mounts[g_mount_count].backend = *backend;
  g_mounts[g_mount_count].writable = writable;
  g_mount_count++;
  return 1;
}

int vfs_is_mounted(const char *name)
{
  int i;

  for (i = 0; i < g_mount_count; i++) {
    if (strcmp(g_mounts[i].name,name) == 0) return 1;
  }
  return 0;
}

void vfs_unmount_all(void)
{
  while (g_mount_count > 0) {
    g_mount_count--;
    if (g_mounts[g_mount_count].backend.unmount != NULL) {
      g_mounts[g_mount_count].backend.unmount(g_mounts[g_mount_count].backend.ctx);
    }
  }
}

/* ---- paths ---- */

int vfs_normalize(const char *path,char *out,size_t out_size)
{
  char buf[VFS_PATH_MAX * 2];
  char *part, *save, *p;
  size_t len = 0, n;

  if (path == NULL || out_size == 0) {
    return 0;
  }
  if (path[0] == '\\' || path[0] == '/') {
    buf[0] = '\0';
  }
  else {
    snprintf(buf,sizeof(buf),"%s/",g_cwd);
  }
  n = strlen(buf);
  if (n + strlen(path) + 1 > sizeof(buf)) {
    return 0;
  }
  strcpy(buf + n,path);
  for (p = buf; *p != '\0'; p++) {
    if (*p == '\\') *p = '/';
  }
  out[0] = '\0';
  for (part = buf; part != NULL; part = save) {
    save = strchr(part,'/');
    if (save != NULL) *save++ = '\0';
    if (part[0] == '\0' || strcmp(part,".") == 0) {
      continue;
    }
    if (strcmp(part,"..") == 0) {
      if (len == 0) return 0;   /* above the root */
      while (len > 0 && out[len - 1] != '/') len--;
      if (len > 0) len--;
      out[len] = '\0';
      continue;
    }
    n = strlen(part);
    if (len + (len != 0) + n + 1 > out_size) {
      return 0;
    }
    if (len != 0) out[len++] = '/';
    memcpy(out + len,part,n + 1);
    len += n;
  }
  return 1;
}

int vfs_chdir(const char *path)
{
  char norm[VFS_PATH_MAX];

  if (!vfs_normalize(path,norm,sizeof(norm))) {
    return -1;
  }
  strcpy(g_cwd,norm);
  return 0;
}

const char *vfs_getcwd(void)
{
  snprintf(g_cwd_shown,sizeof(g_cwd_shown),"/%s",g_cwd);
  return g_cwd_shown;
}

/* ---- files ---- */

/* Normalizes path and splits it into its mount point name and the rest (the
   path inside the mount). Returns the rest, or NULL if the path cannot be
   normalized or names only a mount point (or the root). */
static const char *split_path(const char *path,char *norm,size_t norm_size,char *name,size_t name_size)
{
  const char *slash;
  size_t n;

  if (!vfs_normalize(path,norm,norm_size) || norm[0] == '\0') {
    return NULL;
  }
  slash = strchr(norm,'/');
  if (slash == NULL || slash[1] == '\0') {
    return NULL;
  }
  n = (size_t)(slash - norm);
  if (n >= name_size) {
    return NULL;
  }
  memcpy(name,norm,n);
  name[n] = '\0';
  return slash + 1;
}

/* The last writable mount with this name, or -1 */
static int writable_mount(const char *name)
{
  int i;

  for (i = g_mount_count - 1; i >= 0; i--) {
    if (g_mounts[i].writable && strcmp(g_mounts[i].name,name) == 0) return i;
  }
  return -1;
}

VfsFile *vfs_open(const char *path,const char *mode)
{
  char norm[VFS_PATH_MAX];
  char name[16];
  const char *rest;
  const VfsFileOps *ops = NULL;
  void *handle = NULL;
  VfsFile *file;
  int write = strchr(mode,'a') != NULL ? 2 : strchr(mode,'w') != NULL ? 1 : 0;
  int i, w;

  rest = split_path(path,norm,sizeof(norm),name,sizeof(name));
  if (rest == NULL) {
    return NULL;
  }
  if (write) {
    w = writable_mount(name);
    if (w < 0) return NULL;   /* not mounted, or read-only */
    handle = g_mounts[w].backend.open(g_mounts[w].backend.ctx,rest,write,&ops);
  }
  else {
    for (i = g_mount_count - 1; handle == NULL && i >= 0; i--) {
      if (strcmp(g_mounts[i].name,name) == 0) {
        handle = g_mounts[i].backend.open(g_mounts[i].backend.ctx,rest,0,&ops);
      }
    }
  }
  if (handle == NULL) {
    return NULL;
  }
  file = calloc(1,sizeof(VfsFile));
  if (file == NULL) {
    ops->close(handle);
    return NULL;
  }
  file->ops = ops;
  file->handle = handle;
  file->text = strchr(mode,'t') != NULL;
  if (write == 2) {
    file->pos = ops->size(handle);   /* append */
  }
  return file;
}

size_t vfs_read(void *buf,size_t size,size_t count,VfsFile *file)
{
  size_t want = size * count, got;

  if (file == NULL || size == 0 || want == 0) {
    return 0;
  }
  if (file->ops->seek(file->handle,file->pos) != 0) {
    return 0;
  }
  got = file->ops->read(file->handle,buf,want);
  file->pos += (vfs_off)got;
  if (got < want) {
    file->eof = 1;
  }
  return got / size;
}

size_t vfs_write(const void *buf,size_t size,size_t count,VfsFile *file)
{
  size_t put;

  if (file == NULL || file->ops->write == NULL || size == 0 || count == 0) {
    return 0;
  }
  if (file->ops->seek(file->handle,file->pos) != 0) {
    return 0;
  }
  put = file->ops->write(file->handle,buf,size * count);
  file->pos += (vfs_off)put;
  return put / size;
}

int vfs_seek(VfsFile *file,vfs_off offset,int whence)
{
  vfs_off base;

  if (file == NULL) {
    return -1;
  }
  base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? file->pos : file->ops->size(file->handle);
  if (base + offset < 0) {
    return -1;
  }
  file->pos = base + offset;
  file->eof = 0;
  return 0;
}

vfs_off vfs_tell(VfsFile *file)
{
  return file != NULL ? file->pos : -1;
}

vfs_off vfs_size(VfsFile *file)
{
  return file != NULL ? file->ops->size(file->handle) : -1;
}

char *vfs_gets(char *buf,int max,VfsFile *file)
{
  int n = 0;
  char c;

  if (file == NULL || max <= 0) {
    return NULL;
  }
  while (n < max - 1 && vfs_read(&c,1,1,file) == 1) {
    if (file->text && c == '\r') {
      char next;
      if (vfs_read(&next,1,1,file) == 1) {
        if (next != '\n') {
          file->pos--;   /* a lone '\r' stays */
        }
        else {
          c = '\n';
        }
      }
      else {
        file->eof = 0;   /* '\r' at the very end: keep it, the next read sets eof */
      }
    }
    buf[n++] = c;
    if (c == '\n') break;
  }
  if (n == 0) {
    return NULL;
  }
  buf[n] = '\0';
  return buf;
}

int vfs_printf(VfsFile *file,const char *fmt,...)
{
  char buf[4096];
  va_list args;
  int n;

  va_start(args,fmt);
  n = vsnprintf(buf,sizeof(buf),fmt,args);
  va_end(args);
  if (n < 0) {
    return n;
  }
  if (n >= (int)sizeof(buf)) {
    n = (int)sizeof(buf) - 1;
  }
  return (int)vfs_write(buf,1,(size_t)n,file);
}

int vfs_eof(VfsFile *file)
{
  return file == NULL || file->eof;
}

void vfs_flush(VfsFile *file)
{
  if (file != NULL && file->ops->flush != NULL) {
    file->ops->flush(file->handle);
  }
}

void vfs_close(VfsFile *file)
{
  if (file != NULL) {
    file->ops->close(file->handle);
    free(file);
  }
}

void *vfs_load(const char *path,size_t *size)
{
  VfsFile *file = vfs_open(path,"rb");
  vfs_off length;
  char *data;

  if (file == NULL) {
    return NULL;
  }
  length = vfs_size(file);
  data = length >= 0 ? malloc((size_t)length + 1) : NULL;
  if (data == NULL || vfs_read(data,1,(size_t)length,file) != (size_t)length) {
    free(data);
    vfs_close(file);
    return NULL;
  }
  data[length] = '\0';
  vfs_close(file);
  if (size != NULL) *size = (size_t)length;
  return data;
}

int vfs_remove(const char *path)
{
  char norm[VFS_PATH_MAX], name[16];
  const char *rest = split_path(path,norm,sizeof(norm),name,sizeof(name));
  int w = rest != NULL ? writable_mount(name) : -1;

  if (w < 0 || g_mounts[w].backend.remove == NULL) {
    return -1;
  }
  return g_mounts[w].backend.remove(g_mounts[w].backend.ctx,rest);
}

int vfs_rename(const char *from,const char *to)
{
  char na[VFS_PATH_MAX], nb[VFS_PATH_MAX], ma[16], mb[16];
  const char *a = split_path(from,na,sizeof(na),ma,sizeof(ma));
  const char *b = split_path(to,nb,sizeof(nb),mb,sizeof(mb));
  int w = (a != NULL && b != NULL && strcmp(ma,mb) == 0) ? writable_mount(ma) : -1;

  if (w < 0 || g_mounts[w].backend.rename == NULL) {
    return -1;   /* also across mount points */
  }
  return g_mounts[w].backend.rename(g_mounts[w].backend.ctx,a,b);
}

int vfs_mkdir(const char *path)
{
  char norm[VFS_PATH_MAX], name[16];
  const char *rest = split_path(path,norm,sizeof(norm),name,sizeof(name));
  int w = rest != NULL ? writable_mount(name) : -1;

  if (w < 0 || g_mounts[w].backend.mkdir == NULL) {
    return -1;
  }
  return g_mounts[w].backend.mkdir(g_mounts[w].backend.ctx,rest);
}
