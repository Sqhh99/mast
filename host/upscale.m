// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only

// host/upscale.m: MetalFX for engines that have no switch of their own for it, as Apple's D3DMetal: with the app's switch for MetalFX on, or METALSHARP_METALFX=1, a layer whose
// pictures are smaller than its place on the screen gives the engine a texture of the size that it asked for, and MetalFX makes the
// picture of the screen's size from it, when the engine presents. Without it the window server enlarges, which blurs.
//
// The engine has the layer's own drawable, as Metal takes no other, but the `texture` of that is the small one. What an engine presents with is
// where the enlarging goes in: a command buffer's presentDrawable:, or, in Metal 4, the queue's signalDrawable:, before which all that
// draws in the drawable has to be committed. An engine that does neither gets its own size again after the first picture.
//
// Built without ARC.

#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include "host/upscale.h"

BOOL mast_upscale_on(void) {
    static int on;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        // The app's switch sets one variable for each engine, this among them. An engine that enlarges itself leaves nothing to do here.
        const char *said = getenv("METALSHARP_METALFX");
        if (!said) said = getenv("MULLION_METALFX_SPATIAL_SWAPCHAIN");
        // Not linked, so that programs without it don't load it.
        on = said && atof(said) > 0 && dlopen("/System/Library/Frameworks/MetalFX.framework/MetalFX", RTLD_LAZY) != NULL;
    });
    return on;
}

@implementation MastUpscaler {
@public
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;                  // for Metal 4's presents
    id<MTLEvent> event;
    uint64_t value;
    id<MTLFXSpatialScaler> scaler;
    id<MTLTexture> large;                       // MetalFX writes only what is private, which a drawable needn't be
    id resident;                                // the small textures, for Metal 4
    BOOL off;
}
- (void)dealloc { [device release]; [queue release]; [event release]; [scaler release]; [large release]; [resident release]; [super dealloc]; }
@end

// What the engine draws in instead of a drawable's own texture. It stays with that texture, so the layer's rhythm is its too.
@interface MastSmall : NSObject { @public MastUpscaler *by; id<MTLTexture> texture; _Atomic BOOL done; } @end
@implementation MastSmall
- (void)dealloc { [by release]; [texture release]; [super dealloc]; }
@end

static char small_of_drawable, small_of_texture, resident_in;
static id<MTLTexture> (*own_texture)(id, SEL);
static void (*own_present)(id, SEL), (*own_present_at)(id, SEL, CFTimeInterval), (*own_present_after)(id, SEL, CFTimeInterval);
static void (*buffer_present)(id, SEL, id), (*buffer_present_at)(id, SEL, id, CFTimeInterval), (*buffer_present_after)(id, SEL, id, CFTimeInterval);
static void (*queue_wait)(id, SEL, id), (*queue_signal)(id, SEL, id);

static MastSmall *small_of(id drawable) { return objc_getAssociatedObject(drawable, &small_of_drawable); }

static MTLPixelFormat plain(MTLPixelFormat f) { return f == MTLPixelFormatBGRA8Unorm_sRGB ? MTLPixelFormatBGRA8Unorm : f == MTLPixelFormatRGBA8Unorm_sRGB ? MTLPixelFormatRGBA8Unorm : f; }

// With the upscaler's lock.
static void enlarge(MastUpscaler *u, MastSmall *s, id drawable, id<MTLCommandBuffer> c) {
    id<MTLTexture> to = own_texture(drawable, @selector(texture)), from = s->texture;
    MTLPixelFormat f = plain([from pixelFormat]);
    if (f != [from pixelFormat]) from = [[from newTextureViewWithPixelFormat:f] autorelease];
    if (f != [to pixelFormat]) to = [[to newTextureViewWithPixelFormat:f] autorelease];
    [u->scaler setColorTexture:from];
    [u->scaler setInputContentWidth:[from width]];
    [u->scaler setInputContentHeight:[from height]];
    [u->scaler setOutputTexture:u->large];
    [u->scaler encodeToCommandBuffer:c];
    id<MTLBlitCommandEncoder> e = [c blitCommandEncoder];
    [e copyFromTexture:u->large toTexture:to];
    [e endEncoding];
    s->done = YES;
}

static id<MTLTexture> our_texture(id self, SEL name) {
    MastSmall *s = small_of(self);
    // Metal's HUD draws in it last, when the picture is there already.
    return s && !s->done ? s->texture : own_texture(self, name);
}
// One that comes here without its picture was presented in a way that this doesn't know.
static void late(id drawable) {
    MastSmall *s = small_of(drawable);
    if (!s || s->done || s->by->off) return;
    s->by->off = YES;
    fprintf(stderr, "mast: MetalFX is off, as the engine presents in another way\n");
}
static void our_present(id self, SEL name) { late(self); own_present(self, name); }
static void our_present_at(id self, SEL name, CFTimeInterval t) { late(self); own_present_at(self, name, t); }
static void our_present_after(id self, SEL name, CFTimeInterval t) { late(self); own_present_after(self, name, t); }

static void in_buffer(id<MTLCommandBuffer> c, id drawable) {
    MastSmall *s = small_of(drawable);
    if (!s || s->done) return;
    @synchronized (s->by) { enlarge(s->by, s, drawable, c); }
}
static void our_buffer_present(id self, SEL name, id d) { in_buffer(self, d); buffer_present(self, name, d); }
static void our_buffer_present_at(id self, SEL name, id d, CFTimeInterval t) { in_buffer(self, d); buffer_present_at(self, name, d, t); }
static void our_buffer_present_after(id self, SEL name, id d, CFTimeInterval t) { in_buffer(self, d); buffer_present_after(self, name, d, t); }

API_AVAILABLE(macos(26.0)) static void our_queue_wait(id<MTL4CommandQueue> self, SEL name, id d) {
    MastSmall *s = small_of(d);
    if (s) @synchronized (s->by) {
        if (s->by->resident && objc_getAssociatedObject(self, &resident_in) != s->by->resident) {
            [self addResidencySet:s->by->resident];
            objc_setAssociatedObject(self, &resident_in, s->by->resident, OBJC_ASSOCIATION_RETAIN);
        }
    }
    queue_wait(self, name, d);
}
// The engine's queue says when it is done with the picture, and waits for the enlarging before it says the same of the drawable.
API_AVAILABLE(macos(26.0)) static void our_queue_signal(id<MTL4CommandQueue> self, SEL name, id d) {
    MastSmall *s = small_of(d);
    if (s && !s->done) @autoreleasepool { @synchronized (s->by) {
        MastUpscaler *u = s->by;
        uint64_t drawn = ++u->value, larger = ++u->value;
        [self signalEvent:u->event value:drawn];
        id<MTLCommandBuffer> c = [u->queue commandBuffer];
        [c encodeWaitForEvent:u->event value:drawn];
        enlarge(u, s, d, c);
        [c encodeSignalEvent:u->event value:larger];
        [c commit];
        [self waitForEvent:u->event value:larger];
    } }
    queue_signal(self, name, d);
}

static void *instead(Class of, SEL name, void *ours) {
    Method m = class_getInstanceMethod(of, name);
    if (!m) return NULL;
    void *was = (void *)method_getImplementation(m);
    if (!class_addMethod(of, name, (IMP)ours, method_getTypeEncoding(m))) method_setImplementation(m, (IMP)ours);
    return was;
}
static void step_in(id<MTLDevice> device, id drawable) {
    static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    static BOOL in;
    pthread_mutex_lock(&lock);
    if (!in) @autoreleasepool {
        in = YES;
        id<MTLCommandQueue> q = [device newCommandQueue];
        Class buffer = object_getClass([q commandBuffer]), it = object_getClass(drawable);
        [q release];
        buffer_present = instead(buffer, @selector(presentDrawable:), our_buffer_present);
        buffer_present_at = instead(buffer, @selector(presentDrawable:atTime:), our_buffer_present_at);
        buffer_present_after = instead(buffer, @selector(presentDrawable:afterMinimumDuration:), our_buffer_present_after);
        if (@available(macOS 26.0, *)) if ([device respondsToSelector:@selector(newMTL4CommandQueue)]) {
            id<MTL4CommandQueue> four = [device newMTL4CommandQueue];
            if (four) {
                Class its = object_getClass(four);
                queue_wait = instead(its, @selector(waitForDrawable:), our_queue_wait);
                queue_signal = instead(its, @selector(signalDrawable:), our_queue_signal);
            }
            [four release];
        }
        own_present = instead(it, @selector(present), our_present);
        own_present_at = instead(it, @selector(presentAtTime:), our_present_at);
        own_present_after = instead(it, @selector(presentAfterMinimumDuration:), our_present_after);
        own_texture = instead(it, @selector(texture), our_texture);
    }
    pthread_mutex_unlock(&lock);
}

id<MTLTexture> mast_upscale_shown(id<CAMetalDrawable> d) { return own_texture ? own_texture(d, @selector(texture)) : [d texture]; }
BOOL mast_upscale_failed(MastUpscaler *u) { return u && u->off; }

// With the upscaler's lock: a scaler for these sizes.
static BOOL ready(MastUpscaler *u, id<MTLTexture> to, NSUInteger w, NSUInteger h) {
    MTLPixelFormat f = plain([to pixelFormat]);
    if (u->scaler && [u->scaler inputWidth] == w && [u->scaler inputHeight] == h && [u->scaler outputWidth] == [to width]
        && [u->scaler outputHeight] == [to height] && [u->scaler colorTextureFormat] == f) return YES;
    [u->scaler release];
    [u->large release];
    u->scaler = nil;
    u->large = nil;
    MTLFXSpatialScalerDescriptor *d = [[[NSClassFromString(@"MTLFXSpatialScalerDescriptor") alloc] init] autorelease];
    if (!d || ![[d class] supportsDevice:u->device]) return NO;
    [d setInputWidth:w];
    [d setInputHeight:h];
    [d setOutputWidth:[to width]];
    [d setOutputHeight:[to height]];
    [d setColorTextureFormat:f];
    [d setOutputTextureFormat:f];
    [d setColorProcessingMode:f == MTLPixelFormatRGBA16Float ? MTLFXSpatialScalerColorProcessingModeHDR : MTLFXSpatialScalerColorProcessingModePerceptual];
    u->scaler = [d newSpatialScalerWithDevice:u->device];
    if (!u->scaler) return NO;
    MTLTextureDescriptor *t = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:[to width] height:[to height] mipmapped:NO];
    [t setStorageMode:MTLStorageModePrivate];
    [t setUsage:[u->scaler outputTextureUsage]];
    u->large = [u->device newTextureWithDescriptor:t];
    if (u->large) fprintf(stderr, "mast: MetalFX makes %lux%lu of %lux%lu\n", (unsigned long)[to width], (unsigned long)[to height], (unsigned long)w, (unsigned long)h);
    return u->large != nil;
}

void mast_upscale_begin(MastUpscaler **which, id<CAMetalDrawable> d, id<MTLDevice> device, CGSize wanted) {
    step_in(device, d);
    id<MTLTexture> real = own_texture(d, @selector(texture));
    NSUInteger w = wanted.width, h = wanted.height;
    // The size may have changed since the layer made this one.
    if (!real || !w || !h || ([real width] == w && [real height] == h)) return;
    MastUpscaler *u = *which;
    if (!u || u->device != device) {
        [u release];
        u = *which = [[MastUpscaler alloc] init];
        u->device = [device retain];
        u->queue = [device newCommandQueue];
        u->event = [device newEvent];
        if (@available(macOS 26.0, *)) u->resident = [device newResidencySetWithDescriptor:[[[MTLResidencySetDescriptor alloc] init] autorelease] error:NULL];
    }
    @synchronized (u) {
        if (u->off) return;
        if ([real width] < w || [real height] < h || !ready(u, real, w, h)) { u->off = YES; fprintf(stderr, "mast: MetalFX can't make %lux%lu of %lux%lu\n", (unsigned long)[real width], (unsigned long)[real height], (unsigned long)w, (unsigned long)h); return; }
        id<MTLTexture> t = objc_getAssociatedObject(real, &small_of_texture);
        if (!t || [t width] != w || [t height] != h || [t pixelFormat] != [real pixelFormat]) {
            MTLTextureDescriptor *n = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:[real pixelFormat] width:w height:h mipmapped:NO];
            [n setStorageMode:MTLStorageModePrivate];
            [n setUsage:MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | MTLTextureUsagePixelFormatView | [u->scaler colorTextureUsage]];
            id<MTLTexture> new = [device newTextureWithDescriptor:n];
            if (!new) return;
            if (@available(macOS 15.0, *)) { if (t) [u->resident removeAllocation:t]; [u->resident addAllocation:new]; [u->resident commit]; }
            objc_setAssociatedObject(real, &small_of_texture, new, OBJC_ASSOCIATION_RETAIN);
            [new release];
            t = new;
        }
        MastSmall *s = [[MastSmall alloc] init];
        s->by = [u retain];
        s->texture = [t retain];
        objc_setAssociatedObject(d, &small_of_drawable, s, OBJC_ASSOCIATION_RETAIN);
        [s release];
    }
}
