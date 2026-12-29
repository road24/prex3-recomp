/* text_util.c: string and line helpers
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include <ctype.h>
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static int g_split_path_field_lengths[2];
static char g_split_path_fields[2][300];

/* 0x00402fd0 */
int split_whitespace_tokens(char **out_tokens,char *line)
{
  int in_token = 0;
  int count = 0;
  uint i;

  *out_tokens = line;
  for (i = 0; i < strlen(line); i++) {
    if (line[i] == '\0') break;
    if (!isspace(line[i])) {
      if (!in_token) {
        in_token = 1;
        out_tokens[count++] = &line[i];
      }
    }
    else {
      in_token = 0;
      line[i] = '\0';
    }
  }
  return count;
}

/* 0x00403070 */
int ex_fgets(char *buf,int max_len,int file)
{
  int i;
  char c;

  for (i = 0; i < max_len; ) {
    if (ex_feof(file)) break;
    if (ex_fread(&c,1,1,file)) {
      if (c == '\n') { buf[i] = '\0'; break; }
      buf[i++] = c;
    }
  }
  buf[i] = '\0';
  return i;
}

/* 0x004030f0 */
int split_path_name_ext(char *path,char **out_name,char **out_ext)
{
  int len;
  int i;
  int field;

  if (path == (char *)0x0) return 0;
  len = strlen(path);
  if (len < 1) return 0;
  memset(g_split_path_field_lengths,0,sizeof(g_split_path_field_lengths));
  memset(g_split_path_fields,0,sizeof(g_split_path_fields));
  field = 0;
  for (i = 0; i < len; i++) {
    if (path[i] == '.') {
      g_split_path_fields[field][g_split_path_field_lengths[field]] = '\0';
      field++;
      if (field >= 2) break;
    }
    g_split_path_fields[field][g_split_path_field_lengths[field]] = path[i];
    g_split_path_field_lengths[field]++;
    if (path[i] == '\\') {
      g_split_path_field_lengths[field] = 0;
    }
  }
  *out_name = g_split_path_fields[0];
  *out_ext = g_split_path_fields[1];
  return 1;
}

/* 0x004031a0 */
void str_to_lower_inplace(char *s)
{
  uint i;

  for (i = 0; i < strlen(s); i++) {
    if (isupper(s[i])) {
      s[i] += ' ';
    }
  }
}

/* 0x004031f0 */
int init_stub_returns_1(void)
{
  return 1;
}
