#ifndef __GLUT_H__
#define __GLUT_H__

/* Minimal GLUT/freeglut header for this lab folder.
   Matches the exports of libfreeglut.dll that ships here and the
   subset of GLUT used by the programs in this repo. */

#include <GL/gl.h>
#include <GL/glu.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Display mode bit masks */
#define GLUT_RGB            0x0000
#define GLUT_RGBA           0x0000
#define GLUT_INDEX          0x0001
#define GLUT_SINGLE         0x0000
#define GLUT_DOUBLE         0x0002
#define GLUT_ACCUM          0x0040
#define GLUT_ALPHA          0x0008
#define GLUT_DEPTH          0x0010
#define GLUT_STENCIL        0x0020
#define GLUT_MULTISAMPLE    0x0080
#define GLUT_STEREO         0x0100
#define GLUT_LUMINANCE      0x0200

/* Mouse buttons and button state */
#define GLUT_LEFT_BUTTON    0
#define GLUT_MIDDLE_BUTTON  1
#define GLUT_RIGHT_BUTTON   2
#define GLUT_DOWN           0
#define GLUT_UP             1

/* Key modifiers returned by glutGetModifiers */
#define GLUT_ACTIVE_SHIFT   1
#define GLUT_ACTIVE_CTRL    2
#define GLUT_ACTIVE_ALT     4

/* glutGet enums (subset) */
#define GLUT_WINDOW_X           0x0064
#define GLUT_WINDOW_Y           0x0065
#define GLUT_WINDOW_WIDTH       0x0066
#define GLUT_WINDOW_HEIGHT      0x0067
#define GLUT_WINDOW_BUFFER_SIZE 0x0068
#define GLUT_WINDOW_STENCIL_SIZE 0x0069
#define GLUT_WINDOW_DEPTH_SIZE  0x006A
#define GLUT_WINDOW_RED_SIZE    0x006B
#define GLUT_WINDOW_GREEN_SIZE  0x006C
#define GLUT_WINDOW_BLUE_SIZE   0x006D
#define GLUT_WINDOW_ALPHA_SIZE  0x006E
#define GLUT_WINDOW_ACCUM_RED_SIZE  0x006F
#define GLUT_WINDOW_ACCUM_GREEN_SIZE 0x0070
#define GLUT_WINDOW_ACCUM_BLUE_SIZE  0x0071
#define GLUT_WINDOW_ACCUM_ALPHA_SIZE 0x0072
#define GLUT_WINDOW_DOUBLEBUFFER 0x0073
#define GLUT_WINDOW_RGBA        0x0074
#define GLUT_ELAPSED_TIME       0x02BC
#define GLUT_SCREEN_WIDTH       0x00C8
#define GLUT_SCREEN_HEIGHT      0x00C9

/* Initialization and window management */
void glutInit(int *argcp, char **argv);
void glutInitDisplayMode(unsigned int displayMode);
void glutInitWindowPosition(int x, int y);
void glutInitWindowSize(int width, int height);
int  glutCreateWindow(const char *title);
int  glutCreateSubWindow(int window, int x, int y, int width, int height);
void glutDestroyWindow(int window);
void glutSetWindow(int window);
int  glutGetWindow(void);
void glutSetWindowTitle(const char *title);
void glutFullScreen(void);

/* Callbacks */
void glutDisplayFunc(void (*func)(void));
void glutReshapeFunc(void (*func)(int width, int height));
void glutKeyboardFunc(void (*func)(unsigned char key, int x, int y));
void glutSpecialFunc(void (*func)(int key, int x, int y));
void glutMouseFunc(void (*func)(int button, int state, int x, int y));
void glutMotionFunc(void (*func)(int x, int y));
void glutIdleFunc(void (*func)(void));

/* Main loop and redraw */
void glutMainLoop(void);
void glutPostRedisplay(void);
void glutSwapBuffers(void);

/* Misc */
int  glutGet(unsigned int state);
int  glutGetModifiers(void);
void glutPositionWindow(int x, int y);
void glutReshapeWindow(int width, int height);
void glutIconifyWindow(void);

#ifdef __cplusplus
}
#endif

#endif /* __GLUT_H__ */
