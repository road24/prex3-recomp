/* VC6 has no <stdbool.h>; match harness only (tools/match/build.sh). */
#ifndef MATCH_STDBOOL_H
#define MATCH_STDBOOL_H
#ifndef __cplusplus
typedef unsigned char bool;
#define true 1
#define false 0
#endif
#endif
