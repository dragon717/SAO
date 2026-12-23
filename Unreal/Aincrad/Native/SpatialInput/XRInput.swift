import SwiftUI
import CompositorServices
import ARKit
import GameController
import Speech
import AVFoundation

public typealias Sink = @convention(c) (Int32, UInt64, Int32, UnsafePointer<Float>?) -> Void
@available(visionOS 26.0, *)
@MainActor private enum SpatialAccess {
private static var sink: Sink?
private static weak var layer: LayerRenderer?
private static var ids = [SpatialEventCollection.Event.ID:(UInt64,Int32)]()
private static var serial: UInt64 = 0
private static var session: ARKitSession?
private static var provider: AccessoryTrackingProvider?
private static var devices = [GCController]()
private static var active = Set<UInt64>()
private static var tracking: Task<Void,Never>?

static func start(_ ptr: UnsafeMutableRawPointer, _ callback: Sink) {
    stop()
    sink = callback
    let renderer = Unmanaged<LayerRenderer>.fromOpaque(ptr).takeUnretainedValue()
    layer = renderer
    renderer.onSpatialEvent = { events in
        for e in events {
            let kind: Int32
            switch e.kind {
            case .indirectPinch: kind = 1
            case .directPinch: kind = 2
            case .touch: kind = 3
            default: continue
            }
            let old = ids[e.id]
            let phase: Int32
            switch e.phase {
            case .active: phase = old == nil ? 1 : 2
            case .ended: phase = 3
            case .cancelled: phase = 4
            @unknown default: continue
            }
            if old == nil {
                guard phase == 1 else { continue }
                serial &+= 1
                ids[e.id] = (serial,kind)
            }
            let (id,k) = ids[e.id]!
            if phase >= 3 { ids.removeValue(forKey:e.id) }
            let p = e.location3D
            let r = e.selectionRay
            var data = [Float(p.x), Float(p.y), Float(p.z)]
            if let r {
                let o = r.origin, d = r.direction
                data += [Float(o.x), Float(o.y), Float(o.z), Float(d.x), Float(d.y), Float(d.z), 1]
            } else { data += Array(repeating:0,count:7) }
            // location3D is the target. During an indirect pinch the hand can
            // move while the original target and selection ray remain fixed.
            if let hand = e.inputDevicePose?.pose3D.position {
                data += [Float(hand.x),Float(hand.y),Float(hand.z),1]
            } else {
                data += [0,0,0,0]
            }
            let target = e.trackingAreaIdentifier.rawValue
            data.append(target > 0 && target <= 132 ? Float(target) : 0)
            data.append(e.chirality == .left ? 1 : e.chirality == .right ? 2 : 0)
            sink?(k,id,phase,data)
        }
    }
    poll()
}

private static func resetControllers() {
    tracking?.cancel()
    tracking = nil
    session?.stop()
    session = nil
    provider = nil
    devices = []
    for id in active { sink?(4,id,4,nil) }
    active.removeAll()
}

static func poll() {
    guard sink != nil else { return }
    let current = GCController.controllers().filter { $0.productCategory == GCProductCategorySpatialController }
    if Set(current.map(ObjectIdentifier.init)) != Set(devices.map(ObjectIdentifier.init)) {
        resetControllers()
        devices = current
        guard !current.isEmpty, AccessoryTrackingProvider.isSupported else { return }
        tracking = Task { @MainActor in
            var list = [Accessory]()
            for c in current {
                if let a = try? await Accessory(device:c) { list.append(a) }
            }
            guard !Task.isCancelled, !list.isEmpty else { return }
            let s = ARKitSession(), p = AccessoryTrackingProvider(accessories:list)
            session = s
            do {
                try await s.run([p])
                if !Task.isCancelled { provider = p }
            } catch { if !Task.isCancelled { sink?(6,0,4,nil) } }
        }
    }
    var seen = Set<UInt64>()
    for a in provider?.latestAnchors ?? [] where a.isTracked {
        guard case .device(let device) = a.accessory.source, let c = device as? GCController else { continue }
        let side = a.accessory.inherentChirality
        let id: UInt64 = side == .left ? 1 : side == .right ? 2 : 0
        guard id != 0, seen.insert(id).inserted else { continue }
        var data = [Float]()
        for name in [Accessory.LocationName.aim,.grip] {
            let m = a.coordinateSpace(for:name,correction:.none).ancestorFromSpaceTransformFloat().matrix
            for i in 0..<4 { for j in 0..<4 { data.append(m[i][j]) } }
        }
        let buttons = c.physicalInputProfile.buttons
        for key: __GCInputButtonName in [.trigger,.gripButton,.a,.b,.x,.y] {
            data.append(buttons[key.rawValue]?.value ?? 0)
        }
        let stick = c.physicalInputProfile.dpads[GCInputDirectionPad]
            ?? c.physicalInputProfile.dpads[GCInputLeftThumbstick]
            ?? c.physicalInputProfile.dpads[GCInputRightThumbstick]
            ?? c.physicalInputProfile.dpads.values.first
        data.append(stick?.xAxis.value ?? 0)
        data.append(stick?.yAxis.value ?? 0)
        sink?(4,id,active.contains(id) ? 2 : 1,data)
    }
    for id in active.subtracting(seen) { sink?(4,id,4,nil) }
    active = seen
}

static func stop() {
    voice(0)
    layer?.onSpatialEvent = { _ in }
    layer = nil
    for (id,k) in ids.values { sink?(k,id,4,nil) }
    ids.removeAll()
    resetControllers()
    sink = nil
}

private static var microphone: AVAudioEngine?
private static var recognizer: SFSpeechRecognizer?
private static var recognition: SFSpeechRecognitionTask?
private static var generation: UInt64 = 0

private static var mode: Int32 = 0
private static var grammar = StaffGrammar()
private static var timeout: Task<Void,Never>?
private static var expiry: Task<Void,Never>?

private static func closeStream() {
    generation &+= 1
    timeout?.cancel()
    timeout = nil
    microphone?.stop()
    microphone?.inputNode.removeTap(onBus:0)
    microphone = nil
    recognition?.cancel()
    recognition = nil
    recognizer = nil
}

private static func preview(_ text: String, done: Bool) {
    NotificationCenter.default.post(name:Notification.Name("SAO.VoicePreview"), object:text, userInfo:["done":done])
}

private static func failed(_ reason: String = "error") {
    if mode == 3 {
        voice(0)
        preview(reason, done:true)
        return
    }
    closeStream()
    expiry?.cancel()
    grammar = StaffGrammar()
    if mode == 2 { mode = 0; sink?(6,4,1,nil) }
    else { mode = 0; sink?(5,0,4,nil) }
}

static func voice(_ enabled: Int32) {
    if mode == enabled && enabled != 0 { return }
    closeStream()
    expiry?.cancel()
    grammar = StaffGrammar()
    mode = 0
    guard enabled == 3 || ((enabled == 1 || enabled == 2) && sink != nil) else { return }
    mode = enabled
    let token = generation
    Task { @MainActor in
        var auth = SFSpeechRecognizer.authorizationStatus()
        if auth == .notDetermined {
            auth = await withCheckedContinuation { continuation in
                SFSpeechRecognizer.requestAuthorization { continuation.resume(returning:$0) }
            }
        }
        guard generation == token else { return }
        guard auth == .authorized, AVAudioApplication.shared.recordPermission != .denied else { failed(); return }
        let granted = await AVAudioApplication.requestRecordPermission()
        guard generation == token else { return }
        guard granted else { failed(); return }
        if mode == 2 {
            expiry = Task { @MainActor in
                while !Task.isCancelled {
                    do { try await Task.sleep(nanoseconds:250_000_000) } catch { return }
                    for id in grammar.expire(ProcessInfo.processInfo.systemUptime) { sink?(6,id,1,nil) }
                }
            }
        }
        listen()
    }
}

private static func listen(announce: Bool = true) {
    let testing = mode == 3
    let staff = mode == 2 || testing
    let token = generation
    guard let r = SFSpeechRecognizer(locale:Locale(identifier:staff ? "zh-CN" : "en-US")),
          r.isAvailable else { failed("unavailable"); return }
    let local = !UserDefaults.standard.bool(forKey:"SAOAllowServerSpeech")
    guard !local || r.supportsOnDeviceRecognition else { failed("local"); return }
    do {
        let audio = AVAudioSession.sharedInstance()
        try audio.setCategory(.playAndRecord, mode:.default)
        try audio.setActive(true)
    } catch { failed("audio"); return }
    let started = ProcessInfo.processInfo.systemUptime
    let engine = AVAudioEngine()
    let request = SFSpeechAudioBufferRecognitionRequest()
    request.requiresOnDeviceRecognition = local
    request.contextualStrings = staff ? StaffGrammar.hints : ["Link Start"]
    request.shouldReportPartialResults = staff
    let node = engine.inputNode
    let format = node.outputFormat(forBus:0)
    guard format.channelCount > 0, format.sampleRate > 0 else { failed("audio"); return }
    node.installTap(onBus:0,bufferSize:1024,format:format) { buffer,_ in request.append(buffer) }
    microphone = engine
    recognizer = r
    do { try engine.start() } catch { failed("audio"); return }
    recognition = r.recognitionTask(with:request) { result,error in
        DispatchQueue.main.async {
            guard token == generation else { return }
            guard let result else {
                // A silent utterance can end without a result. Never spin on an immediate service failure.
                if mode == 2, (error as NSError?)?.code == 1110,
                   ProcessInfo.processInfo.systemUptime - started > 1 {
                    closeStream()
                    grammar = StaffGrammar()
                    sink?(6,3,1,nil)
                    listen(announce:false)
                } else { failed("empty") }
                return
            }
            let text = result.bestTranscription.formattedString
            if testing {
                if result.isFinal { voice(0) }
                preview(text.isEmpty ? "empty" : "="+text, done:result.isFinal)
            } else if staff {
                let ids = grammar.read(text,final:result.isFinal,now:ProcessInfo.processInfo.systemUptime)
                for id in ids where token == generation { sink?(6,id,1,nil) }
                if result.isFinal && token == generation {
                    closeStream()
                    listen(announce:false)
                }
            } else if result.isFinal {
                let words = text.lowercased().split { !$0.isLetter && !$0.isNumber }
                voice(0)
                sink?(5,0,words == ["link","start"] ? 1 : 4,nil)
            }
        }
    }
    timeout = Task { @MainActor in
        do { try await Task.sleep(nanoseconds:staff && !testing ? 45_000_000_000 : 10_000_000_000) } catch { return }
        guard generation == token else { return }
        engine.stop()
        request.endAudio()
        do { try await Task.sleep(nanoseconds:3_000_000_000) } catch { return }
        guard generation == token else { return }
        if mode == 2 {
            closeStream()
            grammar = StaffGrammar()
            sink?(6,3,1,nil)
            listen(announce:false)
        } else { failed("empty") }
    }
    if staff && !testing && announce { sink?(6,5,1,nil) }
}

}
@MainActor @_cdecl("XRStart") public func start(_ ptr: UnsafeMutableRawPointer, _ callback: @escaping Sink) {
    if #available(visionOS 26.0, *) { SpatialAccess.start(ptr,callback) }
}
@MainActor @_cdecl("XRPoll") public func poll() {
    if #available(visionOS 26.0, *) { SpatialAccess.poll() }
}
@MainActor @_cdecl("XRStop") public func stop() {
    if #available(visionOS 26.0, *) { SpatialAccess.stop() }
}
@MainActor @_cdecl("XRVoice") public func voice(_ enabled: Int32) {
    if #available(visionOS 26.0, *) { SpatialAccess.voice(enabled) }
}
// BEGIN StaffGrammar
struct StaffGrammar {
    static let wake = ["妈妈咪妈咪哄","妈咪妈咪哄","妈妈咪妈咪轰","妈咪妈咪轰","妈咪妈咪洪","妈咪妈咪吽"]
    static let spells = [["流火"],["霜凝"],["风压"],["繁花"],["炎爆","流星","陨石"],["奇点"],["龙卷","龙卷风"],["时溯"],["雷闪"],["凝水","水球","豪雷积雨云"]]
    static let hints = wake + spells.flatMap { $0 } + ["发射","取消"]
    private var deadline: Double = 0
    private var chosen: UInt64?
    private var announced: UInt64?
    private var preview = false

    mutating func expire(_ now: Double) -> [UInt64] {
        guard deadline > 0 && now >= deadline else { return [] }
        self = Self()
        return [3]
    }

    mutating func read(_ text: String, final: Bool, now: Double) -> [UInt64] {
        var events = expire(now)
        var s = text.filter { $0.isLetter || $0.isNumber }
        let waking = Self.wake.first { s.hasPrefix($0) }
        if let waking { s.removeFirst(waking.count) }
        if ["取消","停止","取消施法"].contains(where: { s.hasSuffix($0) }) {
            if final {
                self = Self()
                events.append(3)
            }
            return events
        }
        // The player has already opted in and is holding the staff. An exact
        // spell name arms it too. Substrings in conversation never qualify.
        var bare = s
        if bare.hasSuffix("发射") { bare.removeLast(2) }
        let direct = !bare.isEmpty && Self.spells.contains { $0.contains(bare) }
        guard waking != nil || direct || deadline > 0 && !preview else {
            if final && preview { self = Self(); events.append(3) }
            return events
        }
        let fire = s.hasSuffix("发射")
        if fire { s.removeLast(2) }
        let index = Self.spells.firstIndex { $0.contains(s) }
        guard s.isEmpty || index != nil else {
            if final && deadline > 0 { self = Self(); events.append(3) }
            return events
        }
        if (waking != nil || direct) && deadline == 0 {
            events.append(1)
            preview = true
            deadline = now + 15
        }
        let spell = index.map { UInt64(10 + $0) }
        if let spell, spell != announced {
            events.append(spell)
            announced = spell
        }
        guard final else { return events }
        preview = false
        if waking != nil { chosen = nil }
        if let spell { chosen = spell }
        if fire {
            events.append(chosen == announced ? 2 : 3)
            self = Self()
        } else if chosen != announced {
            events.append(3)
            self = Self()
        } else { deadline = now + 15 }
        return events
    }
}
// END StaffGrammar
