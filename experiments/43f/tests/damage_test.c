// SPDX-License-Identifier: MIT
// Exercise the GLI dispatch slots the compositor uses, with a host IOSurface.
#define main upstream_main
#include "oneios_gl_test.c"
#undef main
#include "pipe/p_context.h"
#include "pipe/p_state.h"
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL damage_test:%d: %s\n",__LINE__,#x); exit(2); } } while (0)
static bool sw, refuse_map, refuse_lock, race_lock;
static IOSurfaceRef focus;
static struct pipe_box observed;
static unsigned maps;
static __typeof__(((struct pipe_context *)0)->texture_map) original_map;
static void *map_read(struct pipe_context *pipe, struct pipe_resource *r, unsigned level,
                      unsigned usage, const struct pipe_box *box, struct pipe_transfer **transfer)
{
    if (usage == PIPE_MAP_READ && r->width0 == IOSurfaceGetWidth(focus)) {
        observed = *box;
        ++maps;
        if (refuse_map) { refuse_map = false; return NULL; }
    }
    return original_map(pipe,r,level,usage,box,transfer);
}
extern int __real_IOSurfaceLock(IOSurfaceRef, uint32_t, uint32_t *);
int __wrap_IOSurfaceLock(IOSurfaceRef s, uint32_t f, uint32_t *seed)
{
    if (s == focus && !(f & kIOSurfaceLockReadOnly)) {
        if (refuse_lock) {refuse_lock=false; return 1;}
        if (race_lock) {race_lock=false; fill(s, BLUE);}
    }
    return __real_IOSurfaceLock(s, f, seed);
}
static void scissor(int x, int y, int w, int h)
{
    S("glEnable",v_e)(rctx,GL_SCISSOR_TEST);
    S("glScissor",v_iiii)(rctx,x,y,w,h);
}
static void green(void)
{
    S("glClearColor",v_ffff)(rctx,0,1,0,1);
    S("glClear",v_b)(rctx,GL_COLOR_BUFFER_BIT);
}
static void flush_check(int x,int y,int w,int h)
{
    struct ngl_surf_stats a,b;
    ngl_surf_stats(&a);
    unsigned before=maps;
    S("glFlush",v_)(rctx);
    ngl_surf_stats(&b);
    CHECK(!host_iosurface_locks(focus));
    CHECK(glGetError()==GL_NO_ERROR);
    if (!w) { CHECK(before==maps && a.write_backs==b.write_backs); return; }
    printf("box %d,%d %dx%d bytes=%llu\n",observed.x,observed.y,observed.width,observed.height,
           (unsigned long long)(b.write_back_bytes-a.write_back_bytes));
    CHECK(maps==before+1 && observed.x==x && observed.y==y && observed.width==w && observed.height==h);
    CHECK(b.write_backs==a.write_backs+1 && b.write_back_bytes-a.write_back_bytes==(uint64_t)w*h*4);
}
static void attach(IOSurfaceRef s,int w,int h,bool invert)
{
    GLuint tex=0;
    S("glGenTextures",v_iu)(rctx,1,&tex);
    S("glBindTexture",v_eu)(rctx,GL_TEXTURE_2D,tex);
    int32_t p[9]={(int32_t)IOSurfaceGetID(s),GL_TEXTURE_2D,GL_RGBA,w,h,GL_BGRA_EXT,GL_UNSIGNED_BYTE,0,0};
    int32_t q[2]={GL_TEXTURE_2D,invert};
    CHECK(!gliSetInteger(rctx,0x38e,p) && !gliSetInteger(rctx,0x399,q));
    S("glFramebufferTexture2D",v_eeeui)(rctx,GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    CHECK(S("glCheckFramebufferStatus",e_e)(rctx,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    S("glViewport",v_iiii)(rctx,0,0,w,h);
}
static void exercise(int w,int h,bool inv)
{
    focus=host_iosurface_create(w,h,'BGRA');
    CHECK(focus);
    const size_t pitch=IOSurfaceGetBytesPerRow(focus);
    memset(IOSurfaceGetBaseAddress(focus),0xcd,pitch*h);
    fill(focus,BLUE);
    attach(focus,w,h,inv);
    printf("GLI %dx%d invert=%d stride=%zu\n",w,h,inv,pitch);
    struct pipe_context *pipe=ngl_pipe();
    CHECK(pipe);
    original_map=pipe->texture_map;
    pipe->texture_map=map_read;
    scissor(4,5,20,10); green();
    scissor(12,26,9,8);
    GLuint red=program_of(red_vs,red_fs);
    CHECK(red); quad(red,true);
    flush_check(4,5,20,29);
    CHECK(!IOSurfaceLock(focus,kIOSurfaceLockReadOnly,NULL));
    const uint8_t *data=IOSurfaceGetBaseAddress(focus);
    for(int y=0;y<h;y++) {
        const uint8_t *row=data+(inv?h-1-y:y)*pitch;
        if(sw) for(int x=0;x<w;x++) {
            uint32_t expected=(x>=4 && x<24 && y>=5 && y<15)?GREEN:
                              (x>=12 && x<21 && y>=26 && y<34)?RED:BLUE, actual;
            memcpy(&actual,row+x*4,4);
            if(actual!=expected) fprintf(stderr,"pixel %d %d: %08x vs %08x\n",x,y,actual,expected);
            CHECK(actual==expected);
        }
        for(size_t i=4*w;i<pitch;i++) CHECK(row[i]==0xcd);
    }
    CHECK(!IOSurfaceUnlock(focus,kIOSurfaceLockReadOnly,NULL));
    scissor(-3,h-5,13,100); green(); flush_check(0,h-5,10,5);
    if(sw) CHECK(mem_px(focus,9,inv?4:h-5)==GREEN);
    scissor(w+1,12,10,8); green(); flush_check(0,0,0,0);
    scissor(3,1,0,10); green(); flush_check(0,0,0,0);
    scissor(0,11,w,80); green(); flush_check(0,11,w,80);
    scissor(w-1,h-1,127,112); green(); flush_check(w-1,h-1,1,1);
    if(sw) CHECK(mem_px(focus,w-1,inv?0:h-1)==GREEN);
    scissor(6,4,7,3); green();
    S("glDisable",v_e)(rctx,GL_SCISSOR_TEST); green();
    scissor(10,10,12,7); green();
    flush_check(0,0,w,h);
    if(sw) CHECK(mem_px(focus,w-1,h-1)==GREEN);

    fill(focus,YELLOW);
    scissor(1,2,11,5); green(); scissor(50,50,4,4); green();
    flush_check(1,2,53,52);
    if(sw) CHECK(mem_px(focus,22,inv?h-21:20)==YELLOW);
    puts("Injecting failed read map, failed destination lock, another failed map and a stale generation.");
    scissor(3,4,9,6); green(); refuse_map=true;
    S("glFlush",v_)(rctx); CHECK(!refuse_map);
    refuse_lock=true;
    S("glFlush",v_)(rctx); CHECK(!refuse_lock);
    flush_check(3,4,9,6);
    scissor(1,2,4,4); green(); refuse_map=true;
    S("glFlush",v_)(rctx); CHECK(!refuse_map);
    fill(focus,BLUE);
    flush_check(0,0,0,0);
    CHECK(mem_px(focus,2,inv?h-4:3)==BLUE);
    scissor(5,4,11,7); green(); race_lock=true;
    S("glFlush",v_)(rctx); CHECK(!race_lock && !host_iosurface_locks(focus));
    CHECK(mem_px(focus,6,inv?h-7:6)==BLUE);
    scissor(2,4,4,4); green(); flush_check(2,4,4,4);
    if(sw) CHECK(mem_px(focus,3,inv?h-6:5)==GREEN);
    CHECK(mem_px(focus,6,inv?h-7:6)==BLUE);
    pipe->texture_map=original_map;
    CHECK(!host_iosurface_locks(focus));
    CFRelease(focus);
    focus=NULL;
}
static void other_context(void *pf)
{
    static void *a[NGL_SLOTS], *b[NGL_SLOTS];
    void *other=NULL;
    GLuint rb=0;
    focus=host_iosurface_create(127,96,'BGRA');
    CHECK(focus);
    fill(focus,BLUE);
    S("glGenRenderbuffers",v_iu)(rctx,1,&rb);
    S("glBindRenderbuffer",v_eu)(rctx,GL_RENDERBUFFER,rb);
    CHECK(ngl_bind_surface(focus,GL_RENDERBUFFER,0,0,0,false,"renderbufferStorage"));
    S("glFramebufferRenderbuffer",v_eeeu)(rctx,GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
    CHECK(S("glCheckFramebufferStatus",e_e)(rctx,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    scissor(10,14,20,30); green();
    uint32_t seed=IOSurfaceGetSeed(focus);
    CHECK(!gliCreateContextWithShared(&other,pf,(void*)0x5eb,a,b,0x40) && other);
    S("glFlush",v_)(other);
    CHECK(IOSurfaceGetSeed(focus)==seed && mem_px(focus,11,20)==BLUE);
    NGL_CUR(rctx);
    struct pipe_context *pipe=ngl_pipe();
    CHECK(pipe);
    original_map=pipe->texture_map;
    pipe->texture_map=map_read;
    flush_check(10,14,20,30);
    pipe->texture_map=original_map;
    if(sw) CHECK(mem_px(focus,11,20)==GREEN);
    CHECK(mem_px(focus,30,20)==BLUE);
    CHECK(!gliDestroyContext(other));
    CHECK(!host_iosurface_locks(focus));
    CFRelease(focus);
    focus=NULL;
    puts("PASS unrelated context flush left the renderbuffer pending for the drawing context");
}
int main(void)
{
    setbuf(stdout,NULL);
    CHECK(ngl_init() && !ngl_in_place());
    sw=ngl_soft();
    CHECK(sw==(getenv("ONEIOS_GL_SOFTPIPE")[0]=='1'));
    void *pf=NULL;
    static void *a[NGL_SLOTS], *b[NGL_SLOTS];
    CHECK(!gliChoosePixelFormat(&pf,NULL) && pf);
    CHECK(!gliCreateContextWithShared(&rctx,pf,(void*)0x5ea,a,b,0x40) && rctx);
    disp=a;
    GLuint fb=0;
    S("glGenFramebuffers",v_iu)(rctx,1,&fb);
    S("glBindFramebuffer",v_eu)(rctx,GL_FRAMEBUFFER,fb);
    exercise(127,96,false);
    exercise(127,96,true);
    if(sw) exercise(1080,1700,false);
    other_context(pf);
    CHECK(!gliDestroyContext(rctx));
    printf("PASS GLI damage %s physical_GPU=0 pixels_checked=%d\n",sw?"softpipe":"mock FD512",sw);
    return 0;
}
