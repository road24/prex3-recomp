/* plat_fs_desktop.c: the VFS mounts of the desktop builds (Linux, Windows),
   multiplatform-support.md section 3:
     /data  the executable's folder (read-only), or PIU_DATA
     /dev   the same folder as /data (writable), or PIU_DEV
     /save  ~/.prex3/ on Linux, %APPDATA%\prex3\ on Windows, or PIU_SAVE
   PIU_DATA, PIU_DEV and PIU_SAVE come from the real environment only: /dev/.env
   is not readable before the mounts exist. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "plat.h"
#include "vfs.h"

static void make_dir(const char *path)
{
#ifdef _WIN32
  mkdir(path);
#else
  mkdir(path,0755);
#endif
}

static void default_save_dir(char *out,size_t size)
{
#ifdef _WIN32
  const char *base = getenv("APPDATA");
  snprintf(out,size,"%s\\prex3",base != NULL ? base : ".");
#else
  const char *base = getenv("HOME");
  snprintf(out,size,"%s/.prex3",base != NULL ? base : ".");
#endif
}

int plat_mount_filesystems(char *data_dir,unsigned long size)
{
  char save_dir[1024];
  const char *data = getenv("PIU_DATA");
  const char *dev = getenv("PIU_DEV");
  const char *save = getenv("PIU_SAVE");

  if (data == NULL) {
    data = plat_base_path();
  }
  if (dev == NULL) {
    dev = data;
  }
  if (save == NULL) {
    default_save_dir(save_dir,sizeof(save_dir));
    save = save_dir;
  }
  make_dir(save);
  snprintf(data_dir,size,"%s",data);
  if (!vfs_mount_host("data",data,0) || !vfs_mount_host("dev",dev,1) ||
      !vfs_mount_host("save",save,1)) {
    return 0;
  }
  return vfs_chdir("/data") == 0;
}
