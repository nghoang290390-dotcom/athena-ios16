// SPDX-License-Identifier: MIT
// Same color/load/store and texture-copy coordinates as SweetMetal.
// This subset re-encodes work with OneiOS GLI and Mesa, before SG emits PM4.
#include "k2_pass.h"
#include "oneios_gl.h"
#include <math.h>
#include <stdlib.h>

extern int gliDestroyContext(void *);
struct k2_worker {
    struct ngl_gli *g;
    GLuint prog, fbo, tex[2];
    GLint delta;
    bool failed;
};
static bool k2_image_valid(const struct k2_image *i)
{
    IOSurfaceRef s=i->surface;
    if (!s || i->format!=K2_BGRA || i->plane || !i->width || !i->height ||
        i->width>4096 || i->height>4096 || !IOSurfaceGetID(s) ||
        IOSurfaceGetWidth(s)!=i->width || IOSurfaceGetHeight(s)!=i->height ||
        IOSurfaceGetPixelFormat(s)!=0x42475241 || IOSurfaceGetPlaneCount(s) ||
        IOSurfaceGetBytesPerElement(s)!=4) return false;
    size_t pitch=IOSurfaceGetBytesPerRow(s);
    return pitch>=i->width*4 && pitch<=IOSurfaceGetAllocSize(s)/i->height;
}
static bool k2_box(const struct k2_image *im,uint64_t x,uint64_t y,uint64_t w,uint64_t h)
{
    return w && h && w<=im->width && h<=im->height && x<=im->width-w && y<=im->height-h;
}
static bool k2_valid(const struct k2_pass *p)
{
    if (!p || !k2_image_valid(&p->dst) || p->store!=K2_STORE ||
        (p->load!=K2_CLEAR && p->load!=K2_LOAD) ||
        (p->load==K2_LOAD && !p->count) || p->count>K2_MAX_LAYERS ||
        (p->count && !p->layers)) return false;
    if (p->load==K2_CLEAR) for (unsigned i=0;i<4;i++)
        if (!(p->rgba[i]>=0 && p->rgba[i]<=1)) return false;
    for (size_t j=0;j<p->count;j++) {
        const struct k2_layer *l=p->layers+j;
        if (l->over>1 || !k2_image_valid(&l->src) ||
            IOSurfaceGetID(l->src.surface)==IOSurfaceGetID(p->dst.surface) ||
            !k2_box(&l->src,l->sx,l->sy,l->w,l->h) ||
            !k2_box(&p->dst,l->dx,l->dy,l->w,l->h)) return false;
    }
    return true;
}
static GLuint k2_program(void)
{
    // The same row order at input and output. No normalized coordinates or filtering.
    const char *source[]={
        "#version 300 es\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
        "gl_Position=vec4(p*2.-1.,0.,1.);}",
        "#version 300 es\nprecision highp float;precision highp int;"
        "uniform highp sampler2D src;uniform ivec2 delta;out vec4 color;"
        "void main(){color=texelFetch(src,ivec2(gl_FragCoord.xy)+delta,0);}"};
    GLuint program=glCreateProgram();
    if (!program) return 0;
    for (int i=0;i<2;i++) {
        GLuint sh=glCreateShader(i ? GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
        if (!sh) {glDeleteProgram(program);return 0;}
        glShaderSource(sh,1,source+i,NULL);
        glCompileShader(sh);
        GLint ok=0;
        glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
        if (ok) glAttachShader(program,sh);
        glDeleteShader(sh);
        if (!ok) {glDeleteProgram(program);return 0;}
    }
    glLinkProgram(program);
    GLint ok=0;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) {glDeleteProgram(program);return 0;}
    return program;
}
void k2_destroy(struct k2_worker *w)
{
    if (!w) return;
    NGL_CUR(w->g);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glDeleteFramebuffers(1,&w->fbo);
    ngl_h_DeleteTextures(w->g,2,w->tex);
    glUseProgram(0);
    if (w->prog) glDeleteProgram(w->prog);
    gliDestroyContext(w->g);
    free(w);
}
struct k2_worker *k2_create(void)
{
    // Standalone probe only. Never borrow the display compositor's context.
    if (ngl_cur || !ngl_init() || ngl_in_place()) return NULL;
    struct k2_worker *w=calloc(1,sizeof(*w));
    if (!w) return NULL;
    w->g=ngl_gli_new(3,NULL);
    if (!w->g) {free(w);return NULL;}
    NGL_CUR(w->g);
    glGenTextures(2,w->tex);
    glGenFramebuffers(1,&w->fbo);
    glDisable(GL_DITHER);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    if (!w->fbo || !w->tex[0] || !w->tex[1] || glGetError()!=GL_NO_ERROR) {
        k2_destroy(w);return NULL;
    }
    return w;
}
extern bool k2_bind_clear_target(IOSurfaceRef);
static bool k2_attach(GLuint tex,IOSurfaceRef s,bool discard)
{
    glBindTexture(GL_TEXTURE_2D,tex);
    bool bound=discard ? k2_bind_clear_target(s)
                       : ngl_bind_surface(s,GL_TEXTURE_2D,GL_BGRA_EXT,GL_UNSIGNED_BYTE,0,false,"key2-pass");
    if (!bound) return false;
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    return glGetError()==GL_NO_ERROR;
}
enum k2_result k2_render(struct k2_worker *w,const struct k2_pass *p)
{
    if (!w || w->failed || ngl_cur!=w->g) return K2_STATE;
    if (!k2_valid(p)) return K2_UNSUPPORTED;
    // Poison the worker on any partial draw. Never present it or silently fall back.
    w->failed=true;
    if (p->count && !w->prog) {
        w->prog=k2_program();
        if (!w->prog) return K2_DRAW;
        w->delta=glGetUniformLocation(w->prog,"delta");
        if (w->delta<0) return K2_DRAW;
    }
    if (!k2_attach(w->tex[0],p->dst.surface,p->load==K2_CLEAR)) return K2_DRAW;
    glBindFramebuffer(GL_FRAMEBUFFER,w->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,w->tex[0],0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) return K2_DRAW;
    if (p->load==K2_CLEAR) {
        glClearColor((float)p->rgba[0],(float)p->rgba[1],(float)p->rgba[2],(float)p->rgba[3]);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    if (p->count) glUseProgram(w->prog);
    for (size_t j=0;j<p->count;j++) {
        const struct k2_layer *l=p->layers+j;
        if (!k2_attach(w->tex[1],l->src.surface,false)) return K2_DRAW;
        if (l->over) glEnable(GL_BLEND); else glDisable(GL_BLEND);
        glViewport((GLint)l->dx,(GLint)l->dy,(GLsizei)l->w,(GLsizei)l->h);
        glUniform2i(w->delta,(GLint)l->sx-(GLint)l->dx,(GLint)l->sy-(GLint)l->dy);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    if (glGetError()!=GL_NO_ERROR) return K2_DRAW;
    uint32_t seed=IOSurfaceGetSeed(p->dst.surface);
    ngl_surf_note_write(w->g->st);
    // Only one write-back for the entire batch. This probe requires exclusive
    // use of the copy backend (its dirty list is process-wide).
    unsigned written=ngl_surf_write_back();
    glFlush();
    if (written!=1 || glGetError()!=GL_NO_ERROR || IOSurfaceGetSeed(p->dst.surface)==seed)
        return K2_WRITEBACK;
    w->failed=false;
    return K2_OK;
}
