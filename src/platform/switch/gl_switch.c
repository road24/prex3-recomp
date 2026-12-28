/* gl_switch.c: the OpenGL 1.x functions the game calls, for the Nintendo
   Switch (plat_gl_init in plat.h).

   devkitPro's mesa has no libGL that exports the fixed-function entry points
   (its glad loader is core profile only), but mesa implements the
   compatibility profile and hands out every entry point through
   eglGetProcAddress. Each function below forwards to a pointer loaded once
   the context exists (multiplatform-support.md section 7: only what the game
   calls; the list is what the game objects import).

   4:3 presentation (section 8): the game draws a 640x480 frame stretched to
   the size plat_create_window reports. Here that size is reduced to the
   largest 4:3 area of the screen, and glViewport/glReadPixels are moved right
   by the side bar, so the frame is centered with black bars. */
#include <EGL/egl.h>
#include <GL/gl.h>

#include "plat.h"

static int g_bar_x;   /* left bar width in pixels (letterbox) */

#define GLV(name,params,args) \
  static void (APIENTRY *p_##name) params; \
  void APIENTRY name params { p_##name args; }
#define GLR(ret,name,params,args) \
  static ret (APIENTRY *p_##name) params; \
  ret APIENTRY name params { return p_##name args; }

GLV(glBegin,(GLenum mode),(mode))
GLV(glBindTexture,(GLenum target,GLuint texture),(target,texture))
GLV(glBlendFunc,(GLenum s,GLenum d),(s,d))
GLV(glClear,(GLbitfield mask),(mask))
GLV(glClearColor,(GLclampf r,GLclampf g,GLclampf b,GLclampf a),(r,g,b,a))
GLV(glColor3f,(GLfloat r,GLfloat g,GLfloat b),(r,g,b))
GLV(glColor3fv,(const GLfloat *v),(v))
GLV(glColor4f,(GLfloat r,GLfloat g,GLfloat b,GLfloat a),(r,g,b,a))
GLV(glColor4fv,(const GLfloat *v),(v))
GLV(glColor4ubv,(const GLubyte *v),(v))
GLV(glCullFace,(GLenum mode),(mode))
GLV(glDeleteTextures,(GLsizei n,const GLuint *textures),(n,textures))
GLV(glDepthFunc,(GLenum func),(func))
GLV(glDisable,(GLenum cap),(cap))
GLV(glDrawBuffer,(GLenum mode),(mode))
GLV(glDrawPixels,(GLsizei w,GLsizei h,GLenum format,GLenum type,const GLvoid *pixels),
    (w,h,format,type,pixels))
GLV(glEnable,(GLenum cap),(cap))
GLV(glEnd,(void),())
GLV(glFinish,(void),())
GLV(glFlush,(void),())
GLV(glGenTextures,(GLsizei n,GLuint *textures),(n,textures))
GLV(glGetIntegerv,(GLenum pname,GLint *params),(pname,params))
GLR(const GLubyte *,glGetString,(GLenum name),(name))
GLV(glLineWidth,(GLfloat width),(width))
GLV(glLoadIdentity,(void),())
GLV(glMaterialf,(GLenum face,GLenum pname,GLfloat param),(face,pname,param))
GLV(glMaterialfv,(GLenum face,GLenum pname,const GLfloat *params),(face,pname,params))
GLV(glMatrixMode,(GLenum mode),(mode))
GLV(glMultMatrixf,(const GLfloat *m),(m))
GLV(glOrtho,(GLdouble l,GLdouble r,GLdouble b,GLdouble t,GLdouble n,GLdouble f),(l,r,b,t,n,f))
GLV(glPixelStorei,(GLenum pname,GLint param),(pname,param))
GLV(glPixelZoom,(GLfloat xfactor,GLfloat yfactor),(xfactor,yfactor))
GLV(glPopMatrix,(void),())
GLV(glPushMatrix,(void),())
GLV(glRotatef,(GLfloat angle,GLfloat x,GLfloat y,GLfloat z),(angle,x,y,z))
GLV(glScaled,(GLdouble x,GLdouble y,GLdouble z),(x,y,z))
GLV(glScalef,(GLfloat x,GLfloat y,GLfloat z),(x,y,z))
GLV(glShadeModel,(GLenum mode),(mode))
GLV(glTexCoord2f,(GLfloat s,GLfloat t),(s,t))
GLV(glTexEnvf,(GLenum target,GLenum pname,GLfloat param),(target,pname,param))
GLV(glTexEnvi,(GLenum target,GLenum pname,GLint param),(target,pname,param))
GLV(glTexImage2D,(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLint border,
                  GLenum format,GLenum type,const GLvoid *pixels),
    (target,level,internal,w,h,border,format,type,pixels))
GLV(glTexParameterf,(GLenum target,GLenum pname,GLfloat param),(target,pname,param))
GLV(glTexParameteri,(GLenum target,GLenum pname,GLint param),(target,pname,param))
GLV(glTranslatef,(GLfloat x,GLfloat y,GLfloat z),(x,y,z))
GLV(glVertex2f,(GLfloat x,GLfloat y),(x,y))
GLV(glVertex2i,(GLint x,GLint y),(x,y))
GLV(glVertex3f,(GLfloat x,GLfloat y,GLfloat z),(x,y,z))
GLV(glVertex3i,(GLint x,GLint y,GLint z),(x,y,z))

/* the letterbox: the game's viewport and reads start after the left bar */
static void (APIENTRY *p_glViewport)(GLint,GLint,GLsizei,GLsizei);
void APIENTRY glViewport(GLint x,GLint y,GLsizei w,GLsizei h)
{
  p_glViewport(x + g_bar_x,y,w,h);
}

static void (APIENTRY *p_glReadPixels)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,GLvoid *);
void APIENTRY glReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum format,GLenum type,GLvoid *pixels)
{
  p_glReadPixels(x + g_bar_x,y,w,h,format,type,pixels);
}

/* glRasterPos2i: mesa's glRasterPos faults (a call through address 0) in the
   Ryujinx emulator. Its one caller, show_fullscreen_rgb_640x480, passes
   (0,0) under the 2D projection (glOrtho 0..640, 0..480), which is the
   viewport's bottom-left corner: glWindowPos2i sets that window position
   directly, moved right by the side bar like glViewport. */
static void (APIENTRY *p_glWindowPos2i)(GLint,GLint);
void APIENTRY glRasterPos2i(GLint x,GLint y)
{
  p_glWindowPos2i(x + g_bar_x,y);
}

#define LOAD(name) (*(void **)&p_##name = (void *)eglGetProcAddress(#name))

void plat_gl_init(int *width,int *height)
{
  int w43;

  LOAD(glBegin); LOAD(glBindTexture); LOAD(glBlendFunc); LOAD(glClear); LOAD(glClearColor);
  LOAD(glColor3f); LOAD(glColor3fv); LOAD(glColor4f); LOAD(glColor4fv); LOAD(glColor4ubv);
  LOAD(glCullFace); LOAD(glDeleteTextures); LOAD(glDepthFunc); LOAD(glDisable);
  LOAD(glDrawBuffer); LOAD(glDrawPixels); LOAD(glEnable); LOAD(glEnd); LOAD(glFinish);
  LOAD(glFlush); LOAD(glGenTextures); LOAD(glGetIntegerv); LOAD(glGetString);
  LOAD(glLineWidth); LOAD(glLoadIdentity); LOAD(glMaterialf); LOAD(glMaterialfv);
  LOAD(glMatrixMode); LOAD(glMultMatrixf); LOAD(glOrtho); LOAD(glPixelStorei); LOAD(glPixelZoom); LOAD(glWindowPos2i);
  LOAD(glPopMatrix); LOAD(glPushMatrix); LOAD(glReadPixels); LOAD(glRotatef);
  LOAD(glScaled); LOAD(glScalef); LOAD(glShadeModel); LOAD(glTexCoord2f); LOAD(glTexEnvf);
  LOAD(glTexEnvi); LOAD(glTexImage2D); LOAD(glTexParameterf); LOAD(glTexParameteri);
  LOAD(glTranslatef); LOAD(glVertex2f); LOAD(glVertex2i); LOAD(glVertex3f); LOAD(glVertex3i);
  LOAD(glViewport);

  /* the largest 4:3 area, centered horizontally (the Switch screen is 16:9) */
  w43 = *height * 4 / 3;
  if (w43 < *width) {
    g_bar_x = (*width - w43) / 2;
    *width = w43;
  }
}
