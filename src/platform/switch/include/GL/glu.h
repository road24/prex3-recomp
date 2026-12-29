/* GL/glu.h: the two GLU functions the game calls, for platforms without GLU
   (multiplatform-support.md section 7); implemented in glu_mini.c. */
#ifndef PIU_GLU_H
#define PIU_GLU_H

#include <GL/gl.h>

#ifdef __cplusplus
extern "C" {   /* vsl_scene.cpp calls these; glu_mini.c is C */
#endif

void gluPerspective(GLdouble fovy,GLdouble aspect,GLdouble z_near,GLdouble z_far);
void gluLookAt(GLdouble eye_x,GLdouble eye_y,GLdouble eye_z,GLdouble center_x,GLdouble center_y,
               GLdouble center_z,GLdouble up_x,GLdouble up_y,GLdouble up_z);

#ifdef __cplusplus
}
#endif

#endif
