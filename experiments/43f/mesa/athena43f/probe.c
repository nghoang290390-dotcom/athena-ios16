// SPDX-License-Identifier: MIT
// Caller supplies two fresh 256x256 BGRA surfaces. Standalone probe only.
// Paint a nonuniform source. A clipped copy and a translucent area must both
// survive the round trip; a previous all-green test cannot satisfy this check.
extern bool k2_fixture(struct k2_pass *, struct k2_layer *, struct k2_image,
                       struct k2_image, uint64_t, size_t);
static bool k2_trial(IOSurfaceRef src, IOSurfaceRef dst)
{
    if (!src || !dst || IOSurfaceGetID(src)==IOSurfaceGetID(dst)) return false;
    struct k2_image a={src,256,256,K2_BGRA,0},b={dst,256,256,K2_BGRA,0};
    if (!k2_image_valid(&a) || !k2_image_valid(&b)) return false;
    if (IOSurfaceLock(src,0,NULL)) return false;
    size_t stride=IOSurfaceGetBytesPerRow(src);
    uint8_t *mem=IOSurfaceGetBaseAddress(src);
    if (mem) for(unsigned y=0;y<256;y++) for (unsigned x=0;x<256;x++) {
        uint8_t *q=mem+stride*y+4*x;
        q[0]=x%73; q[1]=y%83; q[2]=(x+2*y)%117; q[3]=128;
    }
    if (IOSurfaceUnlock(src,0,NULL) || !mem) return false;
    struct k2_worker *w=k2_create();
    if (!w) return false;
    uint32_t seed=IOSurfaceGetSeed(src);
    struct k2_layer l[2]={0};
    struct k2_pass p={0};
    bool ok=k2_fixture(&p,l,a,b,K2_CLEAR,2) && k2_render(w,&p)==K2_OK && IOSurfaceGetSeed(src)==seed;
    k2_destroy(w);
    if (!ok || IOSurfaceLock(dst,kIOSurfaceLockReadOnly,NULL)) return false;
    stride=IOSurfaceGetBytesPerRow(dst);
    const uint8_t *pixels=IOSurfaceGetBaseAddress(dst);
    ok=pixels!=NULL;
    for(unsigned y=0;ok && y<256;y++) for(unsigned x=0;x<256;x++) {
        unsigned b0=255,g=0,r=0,alpha=255;
        bool copy=x>=5 && x<90 && y>=7 && y<135;
        bool over=x>=128 && y>=1 && y<255;
        if (copy || over) {
            unsigned u=copy?x-4:x-123,v=copy?y-4:y+1;
            b0=u%73+(over?127:0); g=v%83; r=(u+2*v)%117; alpha=over?255:128;
        }
        const uint8_t *q=pixels+stride*y+4*x;
        if (q[0]!=b0 || q[1]!=g || q[2]!=r || q[3]!=alpha) {ok=false;break;}
    }
    if (IOSurfaceUnlock(dst,kIOSurfaceLockReadOnly,NULL)) ok=false;
    return ok;
}
