// SPDX-License-Identifier: MIT
#include "oneios_gl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TEST(x) do { if (!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(2);} } while(0)
int main(void)
{
    TEST(ngl_init());
    IOSurfaceRef s=host_iosurface_create(256,256,'BGRA');
    TEST(s);
    int sw=ngl_soft();
    int passed=ngl_surface_selftest(s);
    TEST(sw==passed);
    if(sw) {
        struct ngl_surf_stats stats;
        ngl_surf_stats(&stats);
        printf("preflight writes=%u bytes=%llu\n",stats.write_backs,(unsigned long long)stats.write_back_bytes);
        TEST(stats.write_backs==3);
        TEST(stats.write_back_bytes==256u*256*8+31u*19*4);
        TEST(!IOSurfaceLock(s,kIOSurfaceLockReadOnly,NULL));
        const uint8_t *base=IOSurfaceGetBaseAddress(s);
        size_t stride=IOSurfaceGetBytesPerRow(s);
        for (int y=0;y<256;y++)for(int x=0;x<256;x++){
            int red=(x>=20 && x<51 && y>=27 && y<46);
            const uint8_t *a=base+stride*y+4*x;
            TEST(a[0]==0 && a[1]==(red?0:255) && a[2]==(red?255:0) && a[3]==255);
        }
        TEST(!IOSurfaceUnlock(s,kIOSurfaceLockReadOnly,NULL));
    }
    TEST(!host_iosurface_locks(s));
    CFRelease(s);
    printf("PASS 43F preflight %s, physical_GPU=0\n",sw?"65536 BGRA pixels matched":"empty FD512 output rejected");
    return 0;
}
