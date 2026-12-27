import SwiftUI
import RealityKit

private func outfitText(_ key: String) -> String {
    Bundle.main.localizedString(forKey: key, value: nil, table: "Outfits")
}

struct SelectedTraveler: View {
    @AppStorage("SAODeveloperMode") private var enabled = false
    @AppStorage("SAOPlayerLook") private var saved = 0
    var body: some View {
        if enabled {
            let look = RoleSelection(saved)
            Text(verbatim: outfitText(look.roleKey) + "  ·  " + outfitText(look.layerKey))
                .font(.headline).foregroundStyle(.secondary)
                .accessibilityIdentifier("SAO.SelectedRole")
        }
    }
}

// The settings button stays outside the entry stack, including while UE loads.
struct EntryGear<Access: View>: View {
    @ViewBuilder var access: () -> Access
    @State private var presented = false
    var body: some View {
        Button { presented = true } label: {
            Image(systemName: "gearshape").font(.title2).frame(width: 44, height: 44)
        }
        .buttonBorderShape(.circle)
        .accessibilityIdentifier("SAO.Settings")
        .accessibilityLabel(Text(verbatim: outfitText("settings")))
        .help(outfitText("settings"))
        .sheet(isPresented: $presented) {
            PlayerSettings(access: access)
        }
        .padding(20)
    }
}

private struct PlayerSettings<Access: View>: View {
    @Environment(\.dismiss) private var dismiss
    @AppStorage("SAODeveloperMode") private var enabled = false
    @AppStorage("SAOPlayerLook") private var saved = 0
    @ViewBuilder var access: () -> Access
    @Environment(\.accessibilityReduceMotion) private var systemReduce
    @AppStorage("SAOReduceMotion") private var reduceMotion = false
    @State private var angle = 0.0
    @GestureState private var turning = 0.0
    @State private var permissions = false
    @State private var gmOpen = false

    private var look: RoleSelection { RoleSelection(saved) }
    private var role: Binding<Int> {
        Binding(get: { look.role }, set: { saved = look.selecting(role: $0).value })
    }
    private var layer: Binding<Int> {
        Binding(get: { look.layer }, set: { saved = look.wearing(layer: $0).value })
    }
    private func rotate(to next: Double) {
        let transition: Animation? = systemReduce || reduceMotion ? nil : .easeOut(duration: 0.205)
        withAnimation(transition) { angle = next }
    }
    private var preview: some View {
        let url = Bundle.main.bundleURL.appendingPathComponent("Showroom/\(look.model).usdz")
        return Model3D(url: url) { phase in
            if let model = phase.model {
                model.resizable().aspectRatio(contentMode: .fit)
                    .rotation3DEffect(.degrees(angle + turning), axis: (x: 0, y: 1, z: 0))
            } else if phase.error != nil {
                Label(outfitText("missing"), systemImage: "exclamationmark.triangle")
            } else {
                ProgressView().accessibilityLabel(Text(verbatim: outfitText("loading")))
            }
        }
        .id(look.value)
        .frame(width: 260, height: 360)
        .contentShape(Rectangle())
        .gesture(DragGesture(minimumDistance: 5)
            .updating($turning) { drag, value, _ in value = Double(drag.translation.width) * 0.9 }
            .onEnded { drag in angle += Double(drag.translation.width) * 0.9 })
        .accessibilityLabel(Text(verbatim: outfitText(look.roleKey) + " " + outfitText(look.layerKey)))
        .accessibilityIdentifier("SAO.ModelPreview")
    }
    private var editor: some View {
        HStack(spacing: 20) {
            VStack(spacing: 6) {
                preview
                HStack(spacing: 16) {
                    Button { rotate(to: angle - 45) } label: { Image(systemName: "rotate.left") }
                        .accessibilityLabel(Text(verbatim: outfitText("left")))
                    Button(outfitText("front")) { rotate(to: (angle / 360).rounded() * 360) }
                    Button { rotate(to: angle + 45) } label: { Image(systemName: "rotate.right") }
                        .accessibilityLabel(Text(verbatim: outfitText("right")))
                }
            }
            VStack(alignment: .leading, spacing: 18) {
                Text(verbatim: outfitText("character")).font(.headline)
                Picker(outfitText("character"), selection: role) {
                    Text(verbatim: outfitText("kirito")).tag(0)
                    Text(verbatim: outfitText("asuna")).tag(1)
                }.pickerStyle(.segmented).accessibilityIdentifier("SAO.Character")
                Text(verbatim: outfitText("layer")).font(.headline)
                Picker(outfitText("layer"), selection: layer) {
                    Text(verbatim: outfitText("cloth")).tag(0)
                    Text(verbatim: outfitText("soft")).tag(1)
                    Text(verbatim: outfitText("plate")).tag(2)
                }.pickerStyle(.segmented).accessibilityIdentifier("SAO.Clothing")
                Text(verbatim: outfitText("tip")).font(.callout).foregroundStyle(.secondary)
                    .fixedSize(horizontal: false, vertical: true)
            }.frame(width: 325)
        }
    }
    var body: some View {
        VStack(spacing: 16) {
            HStack {
                Text(verbatim: outfitText("settings")).font(.title.bold())
                Spacer()
                Button { gmOpen = true } label: {
                    Label(outfitText("gm"), systemImage: "slider.horizontal.3")
                }.accessibilityIdentifier("SAO.GM.SpatialSettings")
                .sheet(isPresented: $gmOpen) { SpatialGM() }
                if Access.self != EmptyView.self {
                    Button { permissions = true } label: {
                        Label(outfitText("access"), systemImage: "hand.raised")
                    }
                    .sheet(isPresented: $permissions) { access() }
                }
                Button(outfitText("done")) { dismiss() }
                    .buttonStyle(.borderedProminent)
            }
            Divider()
            Toggle(outfitText("developer"), isOn: $enabled)
                .accessibilityIdentifier("SAO.DeveloperMode")
            if enabled {
                editor
            } else {
                Text(verbatim: outfitText("explain")).foregroundStyle(.secondary)
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .fixedSize(horizontal: false, vertical: true)
            }
        }
        .padding(32).frame(width: 690)
    }
}

// These keys are also used by StageInput.mm. They belong to the headset,
// independent of the character, outfit, and v6 world file.
private struct SpatialGM: View {
    @Environment(\.dismiss) private var dismiss
    @State private var section = 0
    @Environment(\.accessibilityReduceMotion) private var systemReduce
    @AppStorage("SAOReduceMotion") private var reduceMotion = false
    @AppStorage("SAOTextBlur") private var blur = 3.0
    @AppStorage("SAOTextBlurMix") private var mix = 0.82
    @AppStorage("SAORefraction") private var refraction = 1.0
    @AppStorage("SAOCrown") private var thickness = 1.0
    @AppStorage("SAOFeedback") private var feedback = 1.0
    @AppStorage("SAOGripSensitivity") private var sensitivity = 1.0
    @AppStorage("SAOReach") private var reach = 0.48
    @AppStorage("SAOGuide") private var guide = true
    @AppStorage("SAODirect") private var direct = true
    #if DEBUG
    @AppStorage("SAOBones") private var bones = true
    #else
    @AppStorage("SAOBones") private var bones = UserDefaults.standard.bool(forKey: "SAODeveloperMode")
    #endif
    @AppStorage("SAODiagnostics") private var diagnostics = false
    @AppStorage("SAOItemContacts") private var contacts = false
    @AppStorage("SAORevealTime") private var duration = 2.35
    @AppStorage("SAODeveloperMode") private var developer = false

    private func adjust(_ key: String, _ value: Binding<Double>, _ range: ClosedRange<Double>,
                        _ step: Double, _ unit: String = "%") -> some View {
        let x = value.wrappedValue
        let number = unit == "px" ? String(format: "%.1f", x) :
            unit == "s" ? String(format: "%.2f", x) : String(format: "%.0f", x * 100)
        return GMRange(label: outfitText(key), identifier: key, value: value, bounds: range, step: step,
                       display: number + " " + unit)
    }
    private func resetPage() {
        switch section {
        case 0: blur = 3; mix = 0.82; refraction = 1; thickness = 1; feedback = 1; reduceMotion = false
        case 1:
            guide = true; direct = true; diagnostics = false; reach = 0.48; sensitivity = 1.0
            #if DEBUG
            bones = true
            #else
            bones = developer
            #endif
        case 2: duration = 2.35
        default: contacts = false
        }
    }
    var body: some View {
        VStack(alignment: .leading, spacing: 20) {
            HStack {
                Text(verbatim: outfitText("gm")).font(.title.bold())
                Spacer()
                Button(outfitText("resetPage"), action: resetPage)
                Button(outfitText("done")) { dismiss() }.buttonStyle(.borderedProminent)
            }
            Picker(outfitText("gm"), selection: $section) {
                ForEach(0..<4) { n in
                    Text(verbatim: outfitText(["glass","hands","entry","items"][n])).tag(n)
                }
            }.pickerStyle(.segmented)
            ScrollView {
                VStack(alignment: .leading, spacing: 16) {
                    switch section {
                    case 0:
                        adjust("textBlur", $blur, 0...8, 0.1, "px")
                        adjust("blurMix", $mix, 0...1, 0.01)
                        Text(verbatim: outfitText("blurNote")).font(.callout).foregroundStyle(.secondary)
                        Divider()
                        adjust("refraction", $refraction, 0...1.6, 0.01)
                        adjust("depth", $thickness, 0.55...1.55, 0.01)
                        adjust("response", $feedback, 0.35...1.5, 0.01)
                        Toggle(outfitText(systemReduce ? "reduceSystem" : "reduceMotion"),
                               isOn: systemReduce ? .constant(true) : $reduceMotion)
                            .disabled(systemReduce)
                    case 1:
                        adjust("sensitivity", $sensitivity, 0.5...2, 0.01)
                        adjust("reach", $reach, 0.36...0.58, 0.01, "cm")
                        Toggle(outfitText("bones"), isOn: $bones)
                        Toggle(outfitText("diagnostics"), isOn: $diagnostics)
                        Toggle(outfitText("guide"), isOn: $guide)
                        Toggle(outfitText("direct"), isOn: $direct)
                        Text(verbatim: outfitText("recenter")).font(.callout).foregroundStyle(.secondary)
                    case 2:
                        adjust("duration", $duration, 0.8...4.5, 0.05, "s")
                        Text(verbatim: outfitText("entryNote")).font(.callout).foregroundStyle(.secondary)
                    default:
                        Toggle(outfitText("itemContacts"), isOn: $contacts)
                            .accessibilityIdentifier("SAO.GM.ItemContacts")
                        Text(verbatim: outfitText("contactNote")).font(.callout).foregroundStyle(.secondary)
                    }
                }.padding(.horizontal, 8).padding(.vertical, 6)
            }
        }
        .padding(32).frame(width: 688, height: 558)
    }
}


// The visual track stays slim while the whole 44 pt row accepts a drag.
// The printed number updates from the same binding as the two fine controls.
private struct GMRange: View {
    let label: String
    let identifier: String
    @Binding var value: Double
    let bounds: ClosedRange<Double>
    let step: Double
    let display: String
    private var increment: Double {
        switch identifier {
        case "textBlur": return 0.5
        case "reach": return 0.02
        case "duration": return 0.15
        default: return 0.10
        }
    }
    private func set(_ raw: Double) {
        let n = ((raw - bounds.lowerBound) / step).rounded()
        value = min(bounds.upperBound, max(bounds.lowerBound, bounds.lowerBound + n * step))
    }
    private func nudge(_ sign: Double) -> some View {
        Button { set(value + sign * increment) } label: {
            Image(systemName: sign > 0 ? "plus" : "minus").frame(width: 25, height: 30)
        }
        .buttonBorderShape(.circle)
        .accessibilityLabel(Text(verbatim: label + (sign > 0 ? " +" : " −")))
        .disabled(sign > 0 ? value >= bounds.upperBound : value <= bounds.lowerBound)
    }
    var body: some View {
        HStack(spacing: 14) {
            nudge(-1)
            VStack(spacing: 0) {
                HStack {
                    Text(verbatim: label).font(.body.weight(.medium))
                    Spacer()
                    Text(verbatim: display).monospacedDigit().foregroundStyle(.secondary)
                }
                // System Slider owns both the track and the knob, including
                // direct touch, gaze, focus, and adjustable accessibility.
                Slider(value: $value, in: bounds, step: step)
                    .tint(.blue)
                    .frame(minHeight: 44)
                    .accessibilityLabel(Text(verbatim: label))
                    .accessibilityValue(Text(verbatim: display))
                    .accessibilityIdentifier("SAO.GM." + identifier)
            }
            .padding(.horizontal, 26).padding(.top, 12).padding(.bottom, 6)
            .glassBackgroundEffect(in: Capsule())
            nudge(1)
        }
    }
}
