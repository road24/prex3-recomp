/* autotest.h: scripted input driver for automated tests, see autotest.c */
#ifndef AUTOTEST_H
#define AUTOTEST_H

#ifdef __cplusplus
extern "C" {
#endif

/* Called once per game frame; does nothing unless PIU_SCRIPT is set. */
void autotest_frame(void);

#ifdef __cplusplus
}
#endif

#endif
