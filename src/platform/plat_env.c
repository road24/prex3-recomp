/* plat_env.c: developer options (plat_getenv, multiplatform-support.md
   section 5). The real process environment wins where there is one; then
   /dev/.env, lines of NAME=value ('#' starts a comment), read once /dev is
   mounted. */
#include <stdlib.h>
#include <string.h>

#include "plat.h"
#include "vfs.h"

#define ENV_MAX 64

static struct {
  char *name;
  char *value;
} g_env[ENV_MAX];
static int g_env_count;
static int g_env_loaded;

static char *trim(char *s)
{
  char *end;

  while (*s == ' ' || *s == '\t') s++;
  end = s + strlen(s);
  while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) end--;
  *end = '\0';
  return s;
}

static void load_env_file(void)
{
  char *text, *line, *next, *eq, *hash;

  g_env_loaded = 1;
  text = vfs_load("/dev/.env",NULL);
  if (text == NULL) {
    return;
  }
  for (line = text; line != NULL && g_env_count < ENV_MAX; line = next) {
    next = strchr(line,'\n');
    if (next != NULL) *next++ = '\0';
    hash = strchr(line,'#');
    if (hash != NULL) *hash = '\0';
    eq = strchr(line,'=');
    if (eq == NULL) continue;
    *eq = '\0';
    line = trim(line);
    if (line[0] == '\0') continue;
    g_env[g_env_count].name = strdup(line);
    g_env[g_env_count].value = strdup(trim(eq + 1));
    g_env_count++;
  }
  free(text);
}

const char *plat_getenv(const char *name)
{
  const char *value = getenv(name);
  int i;

  if (value != NULL) {
    return value;
  }
  if (!g_env_loaded && vfs_is_mounted("dev")) {
    load_env_file();
  }
  for (i = 0; i < g_env_count; i++) {
    if (strcmp(g_env[i].name,name) == 0) return g_env[i].value;
  }
  return NULL;
}
