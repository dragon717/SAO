import Foundation
import CompositorServices
import Metal
@available(visionOS 26.0, *)
func configureHover(_ capabilities: LayerRenderer.Capabilities, _ configuration: inout LayerRenderer.Configuration) {
    guard !UserDefaults.standard.bool(forKey:"SAODisableHover") else { return }
    for format in [MTLPixelFormat.r8Uint, .r16Uint] where capabilities.supportedTrackingAreasFormats.contains(format) {
        configuration.trackingAreasFormat = format
        // Metal draws the IDs and CompositorServices reads them (-22 without shaderRead).
        configuration.trackingAreasUsage = [.renderTarget, .shaderRead]
        return
    }
}
