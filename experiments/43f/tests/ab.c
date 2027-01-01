// SPDX-License-Identifier: MIT
// Feed identical public GLI calls to the base and changed Mesa paths. No timing claims.
#define main upstream_main
#include "oneios_gl_test.c"
#undef main
#include <stdlib.h>
#include <string.h>
#define REQUIRE(x) do { if (!(x)) {fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(2);} } while(0)
extern void k2_ui_ready_after_tests(void);
enum { W=1080, H=1700 };
static uint32_t ref[H][W];
static void region(int x, int y, int w, int h, uint32_t colour, GLuint shader)
{
    S("glScissor",v_iiii)(rctx,x,y,w,h);
    if(colour==RED) quad(shader,true);
    else {
        S("glClearColor",v_ffff)(rctx,0,colour==GREEN,colour==BLUE,1);
        S("glClear",v_b)(rctx,GL_COLOR_BUFFER_BIT);
    }
    for(int j=y;j<y+h;j++)
        for(int i=x;i<x+w;i++)ref[j][i]=colour;
}
int main(void)
{
    setbuf(stdout,NULL);
    int control=getenv("BASELINE") && !strcmp(getenv("BASELINE"),"1");
    REQUIRE(ngl_init() && ngl_soft() && !ngl_in_place());
    IOSurfaceRef s=host_iosurface_create(W,H,'BGRA');
    REQUIRE(s);
    size_t row=IOSurfaceGetBytesPerRow(s);
    REQUIRE(row >= 4*W);
    memset(IOSurfaceGetBaseAddress(s),0xcd,row*H);
    fill(s,BLUE);
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) ref[y][x]=BLUE;
    void *pf=NULL;
    static void *a[NGL_SLOTS],*b[NGL_SLOTS];
    REQUIRE(!gliChoosePixelFormat(&pf,NULL) && pf);
    REQUIRE(!gliCreateContextWithShared(&rctx,pf,(void*)0x5ea,a,b,0x40) && rctx);
    disp=a;
    GLuint tex=0,fb=0;
    S("glGenFramebuffers",v_iu)(rctx,1,&fb);
    S("glBindFramebuffer",v_eu)(rctx,GL_FRAMEBUFFER,fb);
    S("glGenTextures",v_iu)(rctx,1,&tex);
    S("glBindTexture",v_eu)(rctx,GL_TEXTURE_2D,tex);
    int32_t p[9]={(int32_t)IOSurfaceGetID(s),GL_TEXTURE_2D,GL_RGBA,W,H,GL_BGRA_EXT,GL_UNSIGNED_BYTE,0,0};
    REQUIRE(!gliSetInteger(rctx,0x38e,p));
    S("glFramebufferTexture2D",v_eeeui)(rctx,GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    REQUIRE(S("glCheckFramebufferStatus",e_e)(rctx,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    S("glViewport",v_iiii)(rctx,0,0,W,H);
    GLuint red=program_of(red_vs,red_fs); REQUIRE(red);
    uint64_t total=0;
    for(int i=0;i<12;i++) {
        struct ngl_surf_stats old,now;
        ngl_surf_stats(&old);
        uint64_t changed=0;
        S("glEnable",v_e)(rctx,GL_SCISSOR_TEST);
        switch(i%4) {
        case 0:
            region(0,60+i*100,W,80,GREEN,red);
            changed=W*80;
            break;
        case 1:
            region(90+i,82,88,96,RED,red);
            region(190+i,140,24,48,BLUE,red);
            changed=124*106;
            break;
        case 2:
            region(133,50+i*90,512,670,RED,red);
            changed=512*670;
            break;
        default:
            S("glDisable",v_e)(rctx,GL_SCISSOR_TEST);
            region(0,0,W,H,BLUE,red);
            changed=W*H;
            break;
        }
        S("glFlush",v_)(rctx);
        ngl_surf_stats(&now);
        uint64_t bytes=now.write_back_bytes-old.write_back_bytes;
        printf("frame=%u write_bytes=%llu\n",i,(unsigned long long)bytes);
        REQUIRE(bytes==4*(control?W*H:changed));
        REQUIRE(now.write_backs==old.write_backs+1 && glGetError()==GL_NO_ERROR);
        REQUIRE(!IOSurfaceLock(s,kIOSurfaceLockReadOnly,NULL));
        const uint8_t *src=IOSurfaceGetBaseAddress(s);
        for(int j=0;j<H;j++){
            REQUIRE(!memcmp(src+row*j,ref[j],4*W));
            for(size_t k=4*W;k<row;k++) REQUIRE(src[row*j+k]==0xcd);
        }
        REQUIRE(!IOSurfaceUnlock(s,kIOSurfaceLockReadOnly,NULL));
        total+=bytes;
    }
    REQUIRE(!gliDestroyContext(rctx));
    CFRelease(s);
    printf("PASS control=%d GLI requests=12 pixels=%d bytes=%llu stride=%zu physical_GPU=0\n",
        control,12*W*H,(unsigned long long)total,row);
    return 0;
}
