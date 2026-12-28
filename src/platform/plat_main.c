/* plat_main.c: the program entry outside Windows (rebuild). On Windows the
   entry is the game's own WinMain (winmain.c, linked with -mwindows); other
   platforms start at main, which calls it the same way. */
#ifndef _WIN32

int WinMain(void *instance,void *prev_instance,char *cmd_line,int show_cmd);

int main(int argc,char **argv)
{
  (void)argc;
  (void)argv;
  return WinMain((void *)0,(void *)0,"",0);
}

#endif
