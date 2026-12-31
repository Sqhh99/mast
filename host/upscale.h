// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only

// host/upscale.h: MetalFX for a layer's pictures, see host/upscale.m.

#import <QuartzCore/QuartzCore.h>

@interface MastUpscaler : NSObject
@end
BOOL mast_upscale_on(void);
// Gives a drawable that is larger than `wanted` a texture of that size. `which` is the layer's upscaler, made if there is none.
void mast_upscale_begin(MastUpscaler **which, id<CAMetalDrawable> d, id<MTLDevice> device, CGSize wanted);
BOOL mast_upscale_failed(MastUpscaler *u);
// What a drawable shows, which is what MetalFX made, if it did.
id<MTLTexture> mast_upscale_shown(id<CAMetalDrawable> d);
