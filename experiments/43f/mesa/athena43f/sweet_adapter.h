// SPDX-License-Identifier: MIT
#pragma once
#include <stdbool.h>
#include "k2_pass.h"
#if defined(__APPLE__)
#import <Metal/Metal.h>
typedef id<MTLTexture> K2Texture;
typedef MTLRenderPassColorAttachmentDescriptor *K2Attachment;
#else
#import <objc/objc.h>
typedef struct { double red, green, blue, alpha; } MTLClearColor;
typedef struct { uint64_t x,y,z; } MTLOrigin;
typedef struct { uint64_t width,height,depth; } MTLSize;
@protocol K2TextureFields
- (uint64_t)width;
- (uint64_t)height;
- (uint64_t)depth;
- (uint64_t)sampleCount;
- (uint64_t)arrayLength;
- (uint64_t)mipmapLevelCount;
- (uint64_t)textureType;
- (uint64_t)pixelFormat;
- (uint64_t)iosurfacePlane;
- (IOSurfaceRef)iosurface;
@end
typedef id<K2TextureFields> K2Texture;
@protocol K2AttachmentFields
- (K2Texture)texture;
- (K2Texture)resolveTexture;
- (uint64_t)level;
- (uint64_t)slice;
- (uint64_t)depthPlane;
- (uint64_t)loadAction;
- (uint64_t)storeAction;
- (MTLClearColor)clearColor;
@end
typedef id<K2AttachmentFields> K2Attachment;
#endif

// Caller owns the attachments until completion. Only a single color target,
// no depth, stencil, resolve, MSAA, texture view, or concurrent command buffer.
// Each helper describes work. k2_render is the only submission point.
bool k2_sweet_color(K2Attachment attachment,struct k2_pass *out);
bool k2_sweet_copy(K2Texture src, uint64_t slice, uint64_t level, MTLOrigin from,
                   MTLSize size, MTLOrigin to, struct k2_layer *out);
