#import <CompositorServices/CompositorServices.h>
#import <Foundation/Foundation.h>

// UE 5.9's prebuilt Launch and OpenXRVisionOS both import the single-drawable
// API. Tracking areas require the visionOS 26 multi-drawable path. Only the
// built-in stereo target belongs to UE's shared viewport.
extern "C" cp_drawable_t SAOQueryDrawable(cp_frame_t frame) {
    if (!frame) return nil;
    // LaunchIOS queries the same frame for viewport discovery and presentation.
    // Keep that drawable until the second call, never across gameplay frames.
    static cp_drawable_t bootstrap;
    static cp_layer_frame_index_t index;
    const bool startup = NSThread.isMainThread;
    if (startup && bootstrap && index == cp_frame_get_frame_index(frame)) {
        cp_drawable_t result = bootstrap;
        bootstrap = nil;
        return result;
    }
    auto targets = cp_frame_query_drawables(frame);
    for (size_t i = 0; i < cp_drawable_array_get_count(targets); ++i) {
        auto target = cp_drawable_array_get_drawable(targets, i);
        if (cp_drawable_get_target(target) != cp_drawable_target_built_in) continue;
        if (startup) {
            index = cp_frame_get_frame_index(frame);
            bootstrap = target;
        }
        return target;
    }
    return nil;
}
