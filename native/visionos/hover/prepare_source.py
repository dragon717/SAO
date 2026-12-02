"""Install the tracking-area path into a separate Godot 4.8 RC1 source checkout."""
from pathlib import Path
import shutil
import sys

root=Path(sys.argv[1]).resolve()
base=Path(__file__).resolve().parent
module=root/"modules/visionos_xr"
def replace_once(path,old,new):
    text=path.read_text(encoding="utf-8")
    if new in text: return
    if text.count(old)!=1: raise ValueError(f"Unexpected Godot source layout: {path.name}")
    path.write_text(text.replace(old,new),encoding="utf-8")

swift=root/"platform/visionos/app_visionos.swift"
replace_once(swift,"configuration.layout = .layered",'''configuration.layout = .layered
		if #available(visionOS 26.0, *), capabilities.supportedTrackingAreasFormats.contains(.r8Uint) {
			configuration.trackingAreasFormat = .r8Uint
			configuration.trackingAreasUsage = .renderTarget
		}''')
header=module/"visionos_xr_interface.h"
replace_once(header,"static Ref<VisionOSXRInterface> find_interface()",'''void set_menu_hover_regions(const PackedVector3Array &p_points, const PackedInt32Array &p_ids, const PackedVector3Array &p_shapes);
	static Ref<VisionOSXRInterface> find_interface()''')
source=module/"visionos_xr_interface.mm"
replace_once(source,"void VisionOSXRInterface::_bind_methods() {",'''#include "SaoHover.h"
void VisionOSXRInterface::set_menu_hover_regions(const PackedVector3Array &p_points, const PackedInt32Array &p_ids, const PackedVector3Array &p_shapes) {
	const int n = MIN(int(sao_hover::capacity), p_ids.size());
	ERR_FAIL_COND(p_points.size() < n * 3 || p_shapes.size() < n);
	std::array<sao_hover::Region,sao_hover::capacity> data;
	for (int i=0;i<n;i++) {
		Vector3 p=p_points[3*i], x=p_points[3*i+1], y=p_points[3*i+2], s=p_shapes[i];
		data[i]={{float(p.x),float(p.y),float(p.z),float(s.x)},{float(x.x),float(x.y),float(x.z),float(s.y)},{float(y.x),float(y.y),float(y.z),float(s.z)},uint32_t(p_ids[i])};
	}
	sao_hover::submit(data.data(),n);
}
void VisionOSXRInterface::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_menu_hover_regions","points","ids","shapes"), &VisionOSXRInterface::set_menu_hover_regions);''')
replace_once(source,"id<MTLRenderCommandEncoder> command_encoder = [command_buffer renderCommandEncoderWithDescriptor:render_pass_descriptor];",'''bool use_hover=sao_hover::attach(p_drawable,render_pass_descriptor);
	id<MTLRenderCommandEncoder> command_encoder = [command_buffer renderCommandEncoderWithDescriptor:render_pass_descriptor];
	if (use_hover) sao_hover::draw(p_drawable,command_encoder,render_pass_descriptor);''')
for name in ("SaoHover.h","SaoHover.msl.inc"):
    shutil.copyfile(base/name,module/name)
