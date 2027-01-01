// SPDX-License-Identifier: MIT
#import "sweet_adapter.h"
#ifdef __APPLE__
_Static_assert(MTLPixelFormatBGRA8Unorm==K2_BGRA && MTLTextureType2D==2 &&
    MTLLoadActionClear==K2_CLEAR && MTLLoadActionLoad==K2_LOAD &&
    MTLStoreActionStore==K2_STORE,"Metal layout changed");
#endif
static bool texture_image(K2Texture t,struct k2_image *out)
{
    if (!t || [t textureType]!=2 || [t pixelFormat]!=K2_BGRA ||
        [t arrayLength]!=1 || [t sampleCount]!=1 || [t mipmapLevelCount]!=1 ||
        [t depth]!=1 || [t iosurfacePlane]!=0) return false;
    IOSurfaceRef surface=[t iosurface];
    if (!surface) return false;
    *out=(struct k2_image){surface,[t width],[t height],K2_BGRA,0};
    return true;
}
bool k2_sweet_color(K2Attachment a,struct k2_pass *out)
{
    struct k2_pass p={0};
    if (!a || !out || [a resolveTexture] || [a slice] || [a level] ||
        [a depthPlane] || !texture_image([a texture],&p.dst)) return false;
    p.load=[a loadAction]; p.store=[a storeAction];
    if ((p.load!=K2_LOAD && p.load!=K2_CLEAR) || p.store!=K2_STORE) return false;
    if (p.load==K2_CLEAR) {
        MTLClearColor c=[a clearColor];
        p.rgba[0]=c.red; p.rgba[1]=c.green; p.rgba[2]=c.blue; p.rgba[3]=c.alpha;
    }
    *out=p;
    return true;
}
bool k2_sweet_copy(K2Texture src,uint64_t slice,uint64_t level,MTLOrigin from,
                   MTLSize size,MTLOrigin to,struct k2_layer *out)
{
    struct k2_layer l={.sx=from.x,.sy=from.y,.dx=to.x,.dy=to.y,.w=size.width,.h=size.height};
    if (!out || slice || level || from.z || to.z || size.depth!=1 || !l.w || !l.h ||
        !texture_image(src,&l.src)) return false;
    *out=l;
    return true;
}
