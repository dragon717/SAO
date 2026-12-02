// Included by the dedicated Godot visionOS renderer only. Gaze never leaves the system compositor.
#pragma once
#import <ARKit/ARKit.h>
#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>
#import <simd/simd.h>
#include <algorithm>
#include <array>
#include <mutex>

namespace sao_hover {
struct Region {
	simd_float4 corner, across, down; // tracking-space meters; W stores width, height and corner radius
	uint32_t id;
};
constexpr unsigned capacity=32;
inline std::mutex guard;
inline std::array<Region,capacity> regions;
inline unsigned count=0;

inline void submit(const Region *data, unsigned n) {
	std::lock_guard<std::mutex> lock(guard);
	count=std::min(n,capacity);
	std::copy_n(data,count,regions.data());
}

inline bool attach(cp_drawable_t drawable, MTLRenderPassDescriptor *pass) {
	if (cp_drawable_get_tracking_areas_texture_count(drawable)==0) return false;
	id<MTLTexture> texture=cp_drawable_get_tracking_areas_texture(drawable,0);
	if (!texture || texture.pixelFormat!=MTLPixelFormatR8Uint) return false;
	auto target=pass.colorAttachments[1];
	target.texture=texture;
	target.loadAction=MTLLoadActionClear;
	target.clearColor=MTLClearColorMake(0,0,0,0);
	target.storeAction=MTLStoreActionStore;
	return true;
}

inline void draw(cp_drawable_t drawable, id<MTLRenderCommandEncoder> encoder, MTLRenderPassDescriptor *pass) {
	std::array<Region,capacity> items;
	unsigned n;
	{
		std::lock_guard<std::mutex> lock(guard);
		n=count;
		std::copy_n(regions.data(),n,items.data());
	}
	const size_t eyes=cp_drawable_get_view_count(drawable);
	ar_device_anchor_t head=cp_drawable_get_device_anchor(drawable);
	if (!n || !head || !eyes || eyes>2) return;
	static id<MTLRenderPipelineState> pipeline=nil;
	static id<MTLDepthStencilState> depth=nil;
	static bool attempted=false;
	if (!attempted) {
		attempted=true;
		id<MTLDevice> device=encoder.device;
		NSError *error=nil;
		NSString *source=[NSString stringWithUTF8String:
#include "SaoHover.msl.inc"
		];
		id<MTLLibrary> library=[device newLibraryWithSource:source options:nil error:&error];
		if (!library) { NSLog(@"SAO tracking-area shader: %@",error); return; }
		auto desc=[[MTLRenderPipelineDescriptor alloc] init];
		desc.vertexFunction=[library newFunctionWithName:@"sao_vertex"];
		desc.fragmentFunction=[library newFunctionWithName:@"sao_fragment"];
		desc.colorAttachments[0].pixelFormat=pass.colorAttachments[0].texture.pixelFormat;
		desc.colorAttachments[0].writeMask=MTLColorWriteMaskNone;
		desc.colorAttachments[1].pixelFormat=MTLPixelFormatR8Uint;
		desc.depthAttachmentPixelFormat=pass.depthAttachment.texture.pixelFormat;
		desc.stencilAttachmentPixelFormat=pass.stencilAttachment.texture.pixelFormat;
		desc.maxVertexAmplificationCount=eyes;
		pipeline=[device newRenderPipelineStateWithDescriptor:desc error:&error];
		if (!pipeline) { NSLog(@"SAO tracking-area pipeline: %@",error); return; }
		auto z=[[MTLDepthStencilDescriptor alloc] init];
		z.depthCompareFunction=MTLCompareFunctionGreaterEqual;
		z.depthWriteEnabled=NO;
		depth=[device newDepthStencilStateWithDescriptor:z];
	}
	if (!pipeline) return;
	simd_float4x4 projection[2];
	MTLViewport viewports[2];
	MTLVertexAmplificationViewMapping mappings[2];
	for (size_t i=0;i<eyes;i++) {
		auto view=cp_drawable_get_view(drawable,i);
		auto map=cp_view_get_view_texture_map(view);
		auto world_from_eye=simd_mul(ar_anchor_get_origin_from_anchor_transform(head),cp_view_get_transform(view));
		projection[i]=simd_mul(cp_drawable_compute_projection(drawable,cp_axis_direction_convention_right_up_back,i),simd_inverse(world_from_eye));
		viewports[i]=cp_view_texture_map_get_viewport(map);
		mappings[i]={uint32_t(i),uint32_t(cp_view_texture_map_get_slice_index(map))};
	}
	unsigned valid=0;
	for (unsigned i=0;i<n;i++) {
		auto area=cp_drawable_add_tracking_area(drawable,items[i].id);
		if (!area) continue;
		cp_tracking_area_add_automatic_hover_effect(area);
		items[valid]=items[i];
		items[valid++].id=cp_tracking_area_get_render_value(area);
	}
	if (!valid) return;
	[encoder setRenderPipelineState:pipeline];
	[encoder setDepthStencilState:depth];
	[encoder setViewports:viewports count:eyes];
	[encoder setVertexAmplificationCount:eyes viewMappings:mappings];
	[encoder setVertexBytes:items.data() length:valid*sizeof(Region) atIndex:0];
	[encoder setVertexBytes:projection length:eyes*sizeof(simd_float4x4) atIndex:1];
	[encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:valid];
}
}
