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
    @State private var angle = 0.0
    @GestureState private var turning = 0.0
    @State private var permissions = false

    private var look: RoleSelection { RoleSelection(saved) }
    private var role: Binding<Int> {
        Binding(get: { look.role }, set: { saved = look.selecting(role: $0).value })
    }
    private var layer: Binding<Int> {
        Binding(get: { look.layer }, set: { saved = look.wearing(layer: $0).value })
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
                    Button { withAnimation { angle -= 45 } } label: { Image(systemName: "rotate.left") }
                        .accessibilityLabel(Text(verbatim: outfitText("left")))
                    Button(outfitText("front")) { withAnimation { angle = 0 } }
                    Button { withAnimation { angle += 45 } } label: { Image(systemName: "rotate.right") }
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
