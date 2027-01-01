// SPDX-License-Identifier: MIT
// Exercise the actual GLI and Mesa implementation using host IOSurfaces.
#define main upstream_main
#include "oneios_gl_test.c"
#undef main
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"FAIL %d %s\n",__LINE__,#x); exit(2); } } while (0)
static void paint(float r,float g,float b)
{
    S("glClearColor",v_ffff)(rctx,r,g,b,1);
    S("glClear",v_b)(rctx,GL_COLOR_BUFFER_BIT);
    REQUIRE(S("glGetError",u_)(rctx)==GL_NO_ERROR);
}

static void run_case(int retained,int invalid,int sw,int control)
{
    IOSurfaceRef a=host_iosurface_create(127,63,'BGRA');
    IOSurfaceRef b=host_iosurface_create(127,63,'BGRA');
    IOSurfaceRef c=host_iosurface_create(127,63,'BGRA');
    IOSurfaceRef bad=host_iosurface_create(127,63,'FAKE');
    REQUIRE(a && b && c && bad);
    struct fake_nw nw={.version=5,.attach=nw_attach,.detach=nw_detach,.begin_iosurface=nw_begin,
        .swap=nw_swap,.begin_properties=nw_props,.drawables={a,invalid?bad:NULL,c}};
    GLuint rb[2]={0},fb=0;
    S("glGenRenderbuffers",v_iu)(rctx,2,rb);
    S("glBindRenderbuffer",v_eu)(rctx,GL_RENDERBUFFER,rb[0]);
    REQUIRE(gliBindViewES(rctx,&nw,retained,0x8058)==1);
    S("glGenFramebuffers",v_iu)(rctx,1,&fb);
    S("glBindFramebuffer",v_eu)(rctx,GL_FRAMEBUFFER,fb);
    S("glFramebufferRenderbuffer",v_eeeu)(rctx,GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb[0]);
    REQUIRE(S("glCheckFramebufferStatus",e_e)(rctx,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    // Preserve a caller binding other than the current drawable.
    S("glBindRenderbuffer",v_eu)(rctx,GL_RENDERBUFFER,rb[1]);
    paint(1,0,0);
    REQUIRE(gliPresentViewES(rctx,0,0.0)==1);
    REQUIRE(nw.swaps==1 && nw.swapped[0]==a);
    GLint saved=0;
    glGetIntegerv(GL_RENDERBUFFER_BINDING,&saved);
    REQUIRE((GLuint)saved==rb[1]);
    REQUIRE(!sw || mem_px(a,5,5)==RED);
    uint32_t seed=IOSurfaceGetSeed(a), seed_b=IOSurfaceGetSeed(b);
    unsigned before=ngl_frames(), presents_before=ngl_presents();
    paint(0,1,0);
    S("glFinish",v_)(rctx);
    REQUIRE(S("glGetError",u_)(rctx)==GL_NO_ERROR);
    if (control) {
        REQUIRE(IOSurfaceGetSeed(a)!=seed && mem_px(a,5,5)==GREEN);
        printf("CONTROL: reproduced queued drawable overwrite after %s, retained=%d\n",invalid?"bind error":"NULL",retained);
    } else {
        REQUIRE(IOSurfaceGetSeed(a)==seed && (!sw || mem_px(a,5,5)==RED));
        REQUIRE(!gliPresentViewES(rctx,0,0.0));
        REQUIRE(ngl_frames()==before && nw.swaps==1);
        // No drawable for one more frame. Recovery acquires but cannot present
        // any frame rendered before the buffer was available.
        paint(0,0,1);
        nw.drawables[1]=b;
        REQUIRE(!gliPresentViewES(rctx,0,0.0));
        REQUIRE(nw.swaps==1 && ngl_presents()==presents_before && ngl_frames()==before);
        REQUIRE(IOSurfaceGetSeed(a)==seed && IOSurfaceGetSeed(b)==seed_b);
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&saved);
        REQUIRE((GLuint)saved==rb[1]);
        paint(0,0,1);
        REQUIRE(gliPresentViewES(rctx,1,0.02)==1 && nw.swapped[1]==b);
        REQUIRE(IOSurfaceGetSeed(b)!=seed_b && (!sw || mem_px(b,50,12)==BLUE));
        paint(0,1,0);
        REQUIRE(gliPresentViewES(rctx,0,0.0)==1 && nw.swapped[2]==c);
        REQUIRE(nw.swaps==3 && ngl_presents()==presents_before+2);
        REQUIRE(IOSurfaceGetSeed(a)==seed && (!sw || (mem_px(a,5,5)==RED && mem_px(c,50,12)==GREEN)));
        REQUIRE(ngl_frames()==before+2 && S("glGetError",u_)(rctx)==GL_NO_ERROR);
        printf("PASS: %s retained=%d protected queued seed, recovered, swaps=3 pixels=%s\n",
               invalid?"bind error":"NULL",retained,sw?"softpipe":"FD512 no raster");
    }
    gliBindViewES(rctx,NULL,0,0);
    REQUIRE(!nw.attached && !host_iosurface_locks(a) && !host_iosurface_locks(b) && !host_iosurface_locks(c) && !host_iosurface_locks(bad));
    S("glDeleteRenderbuffers",v_icu)(rctx,2,rb);
    S("glDeleteFramebuffers",v_icu)(rctx,1,&fb);
    CFRelease(a); CFRelease(b); CFRelease(c); CFRelease(bad);
}
int main(void)
{
    setbuf(stdout,NULL);
    int sw=!strcmp(getenv("ONEIOS_GL_SOFTPIPE"),"1");
    int control=getenv("K2VIEW_CONTROL")!=NULL;
    REQUIRE(ngl_init() && ngl_soft()==sw && !ngl_in_place());
    REQUIRE(sw || !strcmp(ngl_screen_name(),"FD512"));
    void *pf=NULL; static void *a[NGL_SLOTS],*b[NGL_SLOTS];
    REQUIRE(!gliChoosePixelFormat(&pf,NULL) && pf);
    REQUIRE(!gliCreateContextWithShared(&rctx,pf,(void*)0x5ea,a,b,0x40) && rctx);
    disp=a;
    for(int fail=0;fail<=1;fail++) {
        for(int retain=0;retain<=1;retain++) run_case(retain,fail,sw,control);
    }
    gliDestroyContext(rctx);
    return 0;
}
