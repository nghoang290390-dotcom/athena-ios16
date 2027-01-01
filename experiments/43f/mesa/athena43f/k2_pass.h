// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <IOSurface/IOSurfaceRef.h>

// Inputs are borrowed until return. This is a private, serialized worker.
// No guest pointer, shader, SG buffer handle or GPU address crosses into Linux.
enum { K2_LOAD=1, K2_CLEAR=2, K2_STORE=1, K2_BGRA=80, K2_MAX_LAYERS=32 };
struct k2_image {
    IOSurfaceRef surface;
    uint64_t width, height, format, plane;
};
struct k2_layer {
    struct k2_image src;
    uint64_t sx,sy,dx,dy,w,h;
    unsigned over; // 0 = copy texels, 1 = premultiplied source over
};
struct k2_pass {
    struct k2_image dst;
    uint64_t load, store;
    double rgba[4];
    const struct k2_layer *layers;
    size_t count;
};
struct k2_worker;
enum k2_result { K2_OK, K2_UNSUPPORTED, K2_STATE, K2_DRAW, K2_WRITEBACK };
struct k2_worker *k2_create(void);
enum k2_result k2_render(struct k2_worker *, const struct k2_pass *);
void k2_destroy(struct k2_worker *);
