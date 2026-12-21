import SwiftUI
import CompositorServices
import Foundation

// This name, selector and module (LaunchSwift) are the ObjC ABI used by the
// installed UE Launch module's SwiftMainBridge.cpp.
@MainActor @objc final class SwiftMainBridge: NSObject {
    @objc(configureImmersiveSpaceInImmersiveStyle:inUpperLimbVisibility:)
    static func configureImmersiveSpace(inImmersiveStyle style: Int32, inUpperLimbVisibility limbs: Int32) {
        let session = LaunchSession.shared
        session.style = style == 1 ? .mixed : .full
        session.limbs = limbs == 0 ? .hidden : (limbs == 1 ? .visible : .automatic)
        session.gate.configure()
        NSLog("[SAO] launch.configured style=%d limbs=%d", style, limbs)
    }
}

@MainActor final class LaunchSession: ObservableObject {
    static let shared = LaunchSession()
    @Published var style: any ImmersionStyle = .full
    @Published var limbs: Visibility = .automatic
    @Published var gate = Startup()
    private var began = false
    private var attempt = 0
    func start() {
        guard !began else { return }
        NSLog("[SAO] launch.window language=%@ status=%@", Bundle.main.preferredLocalizations.first ?? "-", localized("launch.preparing"))
        began = SAOStartEngine()
        guard began else { gate.slowStart(); return }
        watch()
    }
    func watch() {
        attempt += 1
        let ticket = attempt
        Task {
            try? await Task.sleep(for: .seconds(25))
            if attempt == ticket { gate.slowStart() }
        }
    }
    func receive(_ layer: LayerRenderer) {
        guard !gate.attached, [.opening, .attaching, .reconnect].contains(gate.phase) else { return }
        SAOAttachLayer(layer)
        gate.receivedLayer()
    }
}

private func localized(_ key: String) -> String {
    Bundle.main.localizedString(forKey: key, value: nil, table: "Localizable")
}

struct EntryWindow: View {
    @ObservedObject var session: LaunchSession
    @Environment(\.openImmersiveSpace) private var openSpace
    @Environment(\.dismissWindow) private var dismiss
    @Environment(\.scenePhase) private var phase
    @State private var dismissed = false
    @AppStorage("SAOSpellVoice") private var spellVoice = false
    @AppStorage("SAOCharacterName") private var nickname = "木鸟"
    func enter() {
        guard session.gate.request() else { return }
        session.watch()
        Task { @MainActor in
            let result = await openSpace(id: "SAO.Field")
            NSLog("[SAO] launch.open result=%@", String(describing: result))
            switch result {
            case .opened: session.gate.finish(opened: true)
            case .userCancelled: session.gate.finish(opened: false, cancelled: true)
            case .error: session.gate.finish(opened: false)
            @unknown default: session.gate.finish(opened: false)
            }
        }
    }
    func advance() {
        if session.gate.phase == .entered, !dismissed {
            dismissed = true
            NSLog("[SAO] launch.entered")
            dismiss(id: "SAO.Entrance")
        }
    }
    var body: some View {
        let gate = session.gate
        VStack(spacing: 14) {
            Image("Crest").resizable().scaledToFit().frame(width: 90, height: 90)
                .accessibilityHidden(true)
            Text(verbatim: "SAO").font(.system(size: 35, weight: .medium, design: .rounded)).tracking(5)
            Text(verbatim: localized("launch." + gate.phase.rawValue))
                .multilineTextAlignment(.center).foregroundStyle(.secondary)
                .fixedSize(horizontal: false, vertical: true)
            if gate.canOpen {
                TextField(localized("launch.nickname"), text: $nickname)
                    .textFieldStyle(.roundedBorder)
                    .multilineTextAlignment(.center)
                    .frame(maxWidth: 220)
                    .onChange(of: nickname) { _, value in
                        let clean = String(value.filter { !$0.isNewline }.prefix(12))
                        if clean != value { nickname = clean }
                    }
                Toggle(isOn: $spellVoice) {
                    Text(verbatim: localized("launch.voiceSpells"))
                }
                .frame(maxWidth: 325)
                SelectedTraveler()
                Button(action: enter) {
                    Label(localized(gate.phase == .ready ? "launch.enter" : "launch.retry"),
                          systemImage: "vision.pro")
                    .frame(minWidth: 185)
                }
                .buttonStyle(.borderedProminent)
                .accessibilityIdentifier("SAO.OpenImmersive")
            } else if gate.phase == .delayed || gate.phase == .reconnect {
                Button(localized("launch.close")) { dismiss(id: "SAO.Entrance") }
            } else {
                ProgressView().accessibilityLabel(Text(verbatim: localized("launch.preparing")))
            }
        }
        .padding(.horizontal, 38).padding(.vertical, 28)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .overlay(alignment: .topTrailing) { EntryGear { EmptyView() } }
        .onAppear { session.start(); advance() }
        .onChange(of: session.gate.phase) { _, _ in advance() }
        .onChange(of: phase) { _, _ in advance() }
    }
}

struct FieldConfiguration: CompositorLayerConfiguration {
    func makeConfiguration(capabilities: LayerRenderer.Capabilities,
                           configuration: inout LayerRenderer.Configuration) {
        // UE's OXRVisionOS expects two viewports in one shared color target.
        configuration.layout = .shared
#if SAO_SYSTEM_HOVER
        if #available(visionOS 26.0, *) { configureHover(capabilities, &configuration) }
#endif
        configuration.isFoveationEnabled = false
        configuration.colorFormat = .bgra8Unorm_srgb
        configuration.depthFormat = .depth32Float_stencil8
        configuration.defaultDepthRange = [Float.greatestFiniteMagnitude, 0.1]
    }
}

// UIKit queries the SwiftUI window before EntryWindow starts UE. A spatial
// window has no phone rotation policy and must never depend on GConfig.
final class SAOVisionDelegate: IOSAppDelegate {
    override func application(_ application: UIApplication,
                     supportedInterfaceOrientationsFor window: UIWindow?) -> UIInterfaceOrientationMask {
        .all
    }
}

@main struct SAOApp: App {
    @UIApplicationDelegateAdaptor(SAOVisionDelegate.self) var delegate
    @StateObject private var session = LaunchSession.shared
    @Environment(\.scenePhase) private var phase
    var body: some Scene {
        WindowGroup(id: "SAO.Entrance") { EntryWindow(session: session) }
            .defaultSize(width: 520, height: 510)
            .windowResizability(.contentMinSize)
            .onChange(of: phase) { _, scene in
                SAOSceneChanged(scene == .active ? 0 : (scene == .inactive ? 1 : 2))
            }
        ImmersiveSpace(id: "SAO.Field") {
            CompositorLayer(configuration: FieldConfiguration()) { renderer in
                Task { @MainActor in
                    // UE assumes a valid first frame. Let the scene activate without
                    // blocking UIKit while the compositor is still paused.
                    while renderer.state == .paused {
                        try? await Task.sleep(for: .milliseconds(10))
                        if Task.isCancelled { return }
                    }
                    guard renderer.state == .running else { return }
                    LaunchSession.shared.receive(renderer)
                }
            }
        }
        .immersionStyle(selection: $session.style, in: .mixed, .full)
        .upperLimbVisibility(session.limbs)
    }
}
