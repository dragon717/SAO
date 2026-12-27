import SwiftUI
import Speech
import AVFoundation
import ARKit
import CompositorServices
import Foundation

// This name, selector and module (LaunchSwift) are the ObjC ABI used by the
// installed UE Launch module's SwiftMainBridge.cpp.
@MainActor @objc final class SwiftMainBridge: NSObject {
    @objc(configureImmersiveSpaceInImmersiveStyle:inUpperLimbVisibility:)
    static func configureImmersiveSpace(inImmersiveStyle style: Int32, inUpperLimbVisibility limbs: Int32) {
        let session = LaunchSession.shared
#if SAO_SYSTEM_HOVER
        // Keep the same tracking origin while the drawable opens into the field.
        session.style = .mixed
#else
        session.style = style == 1 ? .mixed : .full
#endif
        session.limbs = limbs == 0 ? .hidden : (limbs == 1 ? .visible : .automatic)
        session.gate.configure()
        NSLog("[SAO] launch.configured style=%d limbs=%d", style, limbs)
    }
}

@MainActor final class LaunchSession: ObservableObject {
    static let shared = LaunchSession()
    @Published var style: any ImmersionStyle = .full
    @Published var limbs: Visibility = .automatic
    @Published var characterHands = false
    private var limbObserver: NSObjectProtocol?
    private init() {
        limbObserver = NotificationCenter.default.addObserver(forName: .init("SAOAvatarHands"), object: nil, queue: .main) { [weak self] note in
            let shown = (note.object as? NSNumber)?.boolValue ?? false
            Task { @MainActor in self?.characterHands = shown }
        }
    }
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
#if DEBUG
    private static let buildDigits: String? = {
        guard let url = Bundle.main.url(forResource: "SAOBuild", withExtension: "txt") else { return nil }
        return try? String(contentsOf: url, encoding: .utf8)
    }()
#endif
    @ObservedObject var session: LaunchSession
    @Environment(\.openImmersiveSpace) private var openSpace
    @Environment(\.dismissWindow) private var dismiss
    @Environment(\.scenePhase) private var phase
    @State private var settings = false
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
                .onChange(of: spellVoice) { _, on in
                    if on { settings = true }
                }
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
        .overlay(alignment: .topTrailing) { EntryGear { AccessPanel() } }
#if DEBUG
        .overlay(alignment: .bottomLeading) {
            if let digits = Self.buildDigits {
                Text(verbatim: digits)
                    .font(.system(size: 11, weight: .regular, design: .monospaced))
                    .foregroundStyle(.white.opacity(0.38))
                    .lineLimit(1).fixedSize()
                    .padding(.leading, 29).padding(.bottom, 13)
                    .allowsHitTesting(false).accessibilityHidden(true)
            }
        }
#endif
        .sheet(isPresented: $settings) { AccessPanel() }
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
            .defaultSize(width: 520, height: 580)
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
        .upperLimbVisibility(session.characterHands ? .hidden : session.limbs)
    }
}

private struct AccessPanel: View {
    @Environment(\.dismiss) private var dismiss
    @Environment(\.scenePhase) private var phase
    @AppStorage("SAODisableHover") private var disableHover = false
    @AppStorage("SAOAllowServerSpeech") private var online = false
    @State private var world = ARKitSession()
    @State private var sensing: ARKitSession.AuthorizationStatus = .notDetermined
    @State private var speech = SFSpeechRecognizer.authorizationStatus()
    @State private var mic = AVAudioApplication.shared.recordPermission
    @State private var busy = false
    @State private var testing = false
    @State private var preview = ""

    private func label(_ key: String) -> String { localized("access." + key) }
    private func refresh() async {
        speech = SFSpeechRecognizer.authorizationStatus()
        mic = AVAudioApplication.shared.recordPermission
        sensing = await world.queryAuthorization(for: [.worldSensing])[.worldSensing] ?? .notDetermined
    }
    private func stop() {
        if testing { XRVoice(0); testing = false }
    }
    private func permission(_ title: String, _ granted: Bool, _ pending: Bool,
                            request: @escaping @MainActor () async -> Void) -> some View {
        HStack {
            Text(verbatim: label(title))
            Spacer()
            if granted {
                Label(label("allowed"), systemImage: "checkmark.circle").foregroundStyle(.green)
            } else if pending {
                Button(label("ask")) {
                    busy = true
                    Task { await request(); await refresh(); busy = false }
                }
            } else {
                Text(verbatim: label("denied")).foregroundStyle(.orange)
            }
        }
    }
    var body: some View {
        VStack(spacing: 16) {
            HStack {
                Text(verbatim: label("title")).font(.title2.bold())
                Spacer()
                Button(label("done")) { dismiss() }.disabled(busy)
            }
            ScrollView {
                VStack(alignment: .leading, spacing: 16) {
#if SAO_SYSTEM_HOVER
                    Toggle(label("hover"), isOn: Binding(get: { !disableHover }, set: { disableHover = !$0 }))
                    Text(verbatim: label("eyes")).font(.callout).foregroundStyle(.secondary)
                    Divider()
#endif
                    Group {
                        permission("mic", mic == .granted, mic == .undetermined) {
                            _ = await AVAudioApplication.requestRecordPermission()
                        }
                        permission("speech", speech == .authorized, speech == .notDetermined) {
                            _ = await withCheckedContinuation { continuation in
                                SFSpeechRecognizer.requestAuthorization { continuation.resume(returning: $0) }
                            }
                        }
                        permission("world", sensing == .allowed, sensing == .notDetermined) {
                            _ = await world.requestAuthorization(for: [.worldSensing])
                        }
                        Button(label("system")) {
                            if let url = URL(string: UIApplication.openSettingsURLString) {
                                UIApplication.shared.open(url)
                            }
                        }
                        Divider()
                        Toggle(label("online"), isOn: $online)
                        Text(verbatim: label("privacy")).font(.callout).foregroundStyle(.secondary)
                    }.disabled(busy || testing)
                    Button(label(testing ? "stop" : "test")) {
                        if testing { stop(); preview = "" }
                        else { testing = true; preview = label("listening"); XRVoice(3) }
                    }
                    .disabled(busy || speech != .authorized || mic != .granted)
                    Text(verbatim: preview.isEmpty ? label("hint") : preview)
                        .fixedSize(horizontal: false, vertical: true)
                }.padding(.horizontal, 6)
            }
        }
        .padding(32).frame(width: 560, height: 620)
        .interactiveDismissDisabled(busy)
        .task(id: phase) {
            if phase == .active { await refresh() }
            else { stop(); preview = "" }
        }
        .onReceive(NotificationCenter.default.publisher(for: Notification.Name("SAO.VoicePreview"))) { note in
            guard testing, let text = note.object as? String else { return }
            preview = text.hasPrefix("=") ? String(text.dropFirst()) : label(text)
            if note.userInfo?["done"] as? Bool == true { testing = false }
        }
        .onDisappear { stop() }
    }
}
