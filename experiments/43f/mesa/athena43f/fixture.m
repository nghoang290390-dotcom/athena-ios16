// SPDX-License-Identifier: MIT
// Private descriptor fixtures for both standalone tests. These only implement
// the selectors consumed below. They never escape into Metal or Core Animation.
#import <objc/runtime.h>
#import "sweet_adapter.h"
__attribute__((objc_root_class))
@interface K2GLI43EFixture
#ifndef __APPLE__
    <K2TextureFields,K2AttachmentFields>
#endif
{
@public
    Class isa;
    struct k2_image im;
    uint64_t load;
}
@end
@implementation K2GLI43EFixture
- (uint64_t)width {return im.width;}
- (uint64_t)height {return im.height;}
- (uint64_t)depth {return 1;}
- (uint64_t)sampleCount {return 1;}
- (uint64_t)arrayLength {return 1;}
- (uint64_t)mipmapLevelCount {return 1;}
- (uint64_t)textureType {return 2;}
- (uint64_t)pixelFormat {return im.format;}
- (uint64_t)iosurfacePlane {return im.plane;}
- (IOSurfaceRef)iosurface {return im.surface;}
- (K2Texture)texture {return (K2Texture)self;}
- (K2Texture)resolveTexture {return nil;}
- (uint64_t)level {return 0;}
- (uint64_t)slice {return 0;}
- (uint64_t)depthPlane {return 0;}
- (uint64_t)loadAction {return load;}
- (uint64_t)storeAction {return K2_STORE;}
- (MTLClearColor)clearColor {return (MTLClearColor){0,0,1,1};}
@end

bool k2_fixture(struct k2_pass *pass,struct k2_layer *layers,struct k2_image a,
                struct k2_image b,uint64_t load,size_t count)
{
    if (!layers || !pass || count>2) return false;
    K2GLI43EFixture *x=class_createInstance(objc_getClass("K2GLI43EFixture"),0);
    if (!x) return false;
    x->im=b; x->load=load;
    bool ok=!k2_sweet_color(nil,pass) && k2_sweet_color((K2Attachment)x,pass);
    K2Texture src=(K2Texture)x;
    x->im=a;
    MTLOrigin zero={0,0,0};
    MTLSize unit={1,1,1};
    ok=ok && !k2_sweet_copy(src,1,0,zero,unit,zero,layers)
          && !k2_sweet_copy(src,0,1,zero,unit,zero,layers);
    x->im.format=81;
    ok=ok && !k2_sweet_copy(src,0,0,zero,unit,zero,layers);
    x->im=a;
    if (count>=1) ok=ok && k2_sweet_copy(src,0,0,(MTLOrigin){1,3,0},(MTLSize){a.width/3,a.height/2,1},
                                           (MTLOrigin){5,7,0},layers);
    if (count>=2) {
        ok=ok && k2_sweet_copy(src,0,0,(MTLOrigin){5,2,0},(MTLSize){a.width/2,a.height-2,1},
                                (MTLOrigin){a.width/2,1,0},layers+1);
        layers[1].over=1; // Our compositor operation, not an MTLBlit blend.
    }
    object_dispose(x);
    pass->layers=layers;
    pass->count=count;
    return ok;
}
