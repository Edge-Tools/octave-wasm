


















#include <algorithm>
#include <string>

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include "dMatrix.h"
#include "oct-inttypes.h"

#include "graphics.h"
#include "graphics-toolkit.h"
#include "gtk-manager.h"
#include "gl-render.h"
#include "oct-opengl.h"
#include "interpreter.h"
#include "error.h"

#include <GL/gl.h>










extern "C" {





void glColor3dv (const GLdouble *v) { glColor3f (v[0], v[1], v[2]); }
void glColor4d (GLdouble r, GLdouble g, GLdouble b, GLdouble a)
{ glColor4f (r, g, b, a); }
void glNormal3d (GLdouble x, GLdouble y, GLdouble z) { glNormal3f (x, y, z); }
void glNormal3dv (const GLdouble *v) { glNormal3f (v[0], v[1], v[2]); }
void glVertex2d (GLdouble x, GLdouble y) { glVertex2f (x, y); }
void glVertex3d (GLdouble x, GLdouble y, GLdouble z) { glVertex3f (x, y, z); }
void glVertex3dv (const GLdouble *v) { glVertex3f (v[0], v[1], v[2]); }
void glTexCoord2d (GLdouble s, GLdouble t) { glTexCoord2f (s, t); }
void glRotated (GLdouble a, GLdouble x, GLdouble y, GLdouble z)
{ glRotatef (a, x, y, z); }
void glScaled (GLdouble x, GLdouble y, GLdouble z) { glScalef (x, y, z); }
void glTranslated (GLdouble x, GLdouble y, GLdouble z)
{ glTranslatef (x, y, z); }
void glMultMatrixd (const GLdouble *m)
{ GLfloat f[16]; for (int i = 0; i < 16; i++) f[i] = (GLfloat) m[i]; glMultMatrixf (f); }
void glGetDoublev (GLenum pname, GLdouble *params)
{ GLfloat f[16] = {0}; glGetFloatv (pname, f);
  for (int i = 0; i < 16; i++) params[i] = f[i]; }
void glMaterialf (GLenum face, GLenum pname, GLfloat p)
{ glMaterialfv (face, pname, &p); }
void glClipPlane (GLenum, const GLdouble *) { }


void glInitNames (void) { }
void glPushName (GLuint) { }
void glPopName (void) { }
void glSelectBuffer (GLsizei, GLuint *) { }
GLint glRenderMode (GLenum) { return 0; }


void glPushAttrib (GLbitfield) { }
void glPopAttrib (void) { }


GLuint glGenLists (GLsizei) { return 1; }
void glNewList (GLuint, GLenum) { }
void glEndList (void) { }
void glCallList (GLuint) { }
void glDeleteLists (GLuint, GLsizei) { }


void glRasterPos3d (GLdouble, GLdouble, GLdouble) { }
void glLineStipple (GLint, GLushort) { }
void glEdgeFlag (GLboolean) { }
void glPixelZoom (GLfloat, GLfloat) { }
void glBitmap (GLsizei, GLsizei, GLfloat, GLfloat, GLfloat, GLfloat,
               const GLubyte *) { }
void glDrawPixels (GLsizei, GLsizei, GLenum, GLenum, const void *) { }

}  

OCTAVE_BEGIN_NAMESPACE (octave)




static const char *WEBGL_CANVAS = "#octave-canvas";

class webgl_graphics_toolkit : public base_graphics_toolkit
{
public:

  webgl_graphics_toolkit (interpreter& interp)
    : base_graphics_toolkit ("webgl"), m_interpreter (interp),
      m_glfcns (), m_renderer (m_glfcns), m_ctx (0), m_cw (0), m_ch (0)
  { }

  OCTAVE_DISABLE_CONSTRUCT_COPY_MOVE (webgl_graphics_toolkit)

  ~webgl_graphics_toolkit () = default;

  bool is_valid () const { return true; }

  bool initialize (const graphics_object& go)
  {
    return go.isa ("figure");
  }

  void finalize (const graphics_object&) { }

  void update (const graphics_object&, int) { }

  void redraw_figure (const graphics_object& go) const
  {
    int w = 0, h = 0;
    figure_pixsize (go, w, h);

    if (! make_context_current (w, h))
      return;

    m_renderer.set_viewport (w, h);
    m_renderer.draw (go);
    m_renderer.finish ();

    m_last_pixels = m_renderer.get_pixels (w, h);
  }

  void show_figure (const graphics_object& go) const
  {
    redraw_figure (go);
  }

  uint8NDArray get_pixels (const graphics_object& go) const
  {
    redraw_figure (go);
    return m_last_pixels;
  }

  Matrix get_canvas_size (const graphics_handle& fh) const
  {
    gh_manager& gh_mgr = m_interpreter.get_gh_manager ();
    graphics_object go = gh_mgr.get_object (fh);

    int w = 0, h = 0;
    figure_pixsize (go, w, h);

    Matrix sz (1, 2, 0.0);
    sz(0) = w;
    sz(1) = h;
    return sz;
  }

  double get_screen_resolution () const { return 96.0; }

  Matrix get_screen_size () const
  {
    Matrix sz (1, 2, 0.0);
    sz(0) = 1920;
    sz(1) = 1080;
    return sz;
  }

  void close () { }

private:

  
  static void figure_pixsize (const graphics_object& go, int& w, int& h)
  {
    w = h = 0;

    if (! (go && go.isa ("figure")))
      return;

    const figure::properties& fp
      = dynamic_cast<const figure::properties&> (go.get_properties ());

    Matrix bb = fp.get_boundingbox (true);
    if (bb.numel () >= 4)
      {
        w = std::max (1, static_cast<int> (bb(2) + 0.5));
        h = std::max (1, static_cast<int> (bb(3) + 0.5));
      }
  }

  
  
  
  bool make_context_current (int w, int h) const
  {
    if (w <= 0 || h <= 0)
      return false;

    if (! m_ctx)
      {
        
        
        
        
        int have_canvas = EM_ASM_INT ({
          return (typeof document !== 'undefined'
                  && document.getElementById ('octave-canvas')) ? 1 : 0;
        });

        if (! have_canvas)
          {
            static bool warned = false;
            if (! warned)
              {
                warning_with_id
                  ("Octave:webgl-no-canvas",
                   "webgl toolkit: no <canvas id=\"octave-canvas\"> "
                   "(headless host); figures will not render");
                warned = true;
              }
            return false;
          }

        EmscriptenWebGLContextAttributes attrs;
        emscripten_webgl_init_context_attributes (&attrs);
        
        
        attrs.majorVersion = 1;
        attrs.minorVersion = 0;
        attrs.alpha = EM_TRUE;
        attrs.depth = EM_TRUE;
        attrs.antialias = EM_TRUE;

        m_ctx = emscripten_webgl_create_context (WEBGL_CANVAS, &attrs);

        if (! m_ctx)
          {
            static bool warned = false;
            if (! warned)
              {
                warning_with_id
                  ("Octave:webgl-no-context",
                   "webgl toolkit: no WebGL context (expected headless); "
                   "figures will not render");
                warned = true;
              }
            return false;
          }
      }

    if (emscripten_webgl_make_context_current (m_ctx) != EMSCRIPTEN_RESULT_SUCCESS)
      return false;

    
    
    
    
    
    
    
    EM_ASM ({
      if (typeof Browser !== 'undefined') Browser.useWebGL = true;
      if (typeof GLImmediate !== 'undefined' && ! GLImmediate.initted)
        GLImmediate.init ();
    });

    if (w != m_cw || h != m_ch)
      {
        emscripten_set_canvas_element_size (WEBGL_CANVAS, w, h);
        m_cw = w;
        m_ch = h;
      }

    return true;
  }

  interpreter& m_interpreter;

  
  
  mutable opengl_functions m_glfcns;
  mutable opengl_renderer m_renderer;
  mutable EMSCRIPTEN_WEBGL_CONTEXT_HANDLE m_ctx;
  mutable int m_cw;
  mutable int m_ch;
  mutable uint8NDArray m_last_pixels;
};




void install_webgl_graphics_toolkit (interpreter& interp)
{
  gtk_manager& gtk_mgr = interp.get_gtk_manager ();

  gtk_mgr.register_toolkit ("webgl");
  gtk_mgr.load_toolkit (graphics_toolkit (new webgl_graphics_toolkit (interp)));
}

OCTAVE_END_NAMESPACE (octave)
