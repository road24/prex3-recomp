/* glu_mini.c: gluPerspective and gluLookAt for platforms without GLU
   (multiplatform-support.md section 7). They build the same matrices as the
   GLU specification (OpenGL 1.x reference) and multiply them onto the current
   matrix. */
#include <math.h>

#include <GL/glu.h>

void gluPerspective(GLdouble fovy,GLdouble aspect,GLdouble z_near,GLdouble z_far)
{
  GLfloat m[16] = {0};
  double f = 1.0 / tan(fovy * M_PI / 360.0);

  m[0] = (GLfloat)(f / aspect);
  m[5] = (GLfloat)f;
  m[10] = (GLfloat)((z_far + z_near) / (z_near - z_far));
  m[11] = -1.0f;
  m[14] = (GLfloat)(2.0 * z_far * z_near / (z_near - z_far));
  glMultMatrixf(m);
}

static void normalize(double v[3])
{
  double len = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);

  if (len != 0.0) {
    v[0] /= len;
    v[1] /= len;
    v[2] /= len;
  }
}

static void cross(const double a[3],const double b[3],double out[3])
{
  out[0] = a[1] * b[2] - a[2] * b[1];
  out[1] = a[2] * b[0] - a[0] * b[2];
  out[2] = a[0] * b[1] - a[1] * b[0];
}

void gluLookAt(GLdouble eye_x,GLdouble eye_y,GLdouble eye_z,GLdouble center_x,GLdouble center_y,
               GLdouble center_z,GLdouble up_x,GLdouble up_y,GLdouble up_z)
{
  double f[3] = {center_x - eye_x,center_y - eye_y,center_z - eye_z};
  double up[3] = {up_x,up_y,up_z};
  double s[3], u[3];
  GLfloat m[16] = {0};

  normalize(f);
  cross(f,up,s);
  normalize(s);
  cross(s,f,u);
  m[0] = (GLfloat)s[0]; m[4] = (GLfloat)s[1]; m[8] = (GLfloat)s[2];
  m[1] = (GLfloat)u[0]; m[5] = (GLfloat)u[1]; m[9] = (GLfloat)u[2];
  m[2] = (GLfloat)-f[0]; m[6] = (GLfloat)-f[1]; m[10] = (GLfloat)-f[2];
  m[15] = 1.0f;
  glMultMatrixf(m);
  glTranslatef((GLfloat)-eye_x,(GLfloat)-eye_y,(GLfloat)-eye_z);
}
