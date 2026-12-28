/* plat_fs_switch.c: the VFS mounts of the Nintendo Switch build
   (multiplatform-support.md section 3): /data (read-only), /dev and /save are
   all sdmc:/switch/prex3/ on the SD card (user decision); they stay separate
   mount points so they can be split later. */
#include <stdio.h>
#include <sys/stat.h>

#include "plat.h"
#include "vfs.h"

#define PREX3_DIR "sdmc:/switch/prex3"

int plat_mount_filesystems(char *data_dir,unsigned long size)
{
  mkdir(PREX3_DIR,0755);
  snprintf(data_dir,size,"%s",PREX3_DIR "/");
  if (!vfs_mount_host("data",PREX3_DIR,0) || !vfs_mount_host("dev",PREX3_DIR,1) ||
      !vfs_mount_host("save",PREX3_DIR,1)) {
    return 0;
  }
  return vfs_chdir("/data") == 0;
}
