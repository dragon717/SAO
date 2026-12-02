import ARKit
import Foundation
import Metal
import simd

// Godot 4.8 RC1 exposes head and hand trackers, but does not publish ARKit plane anchors.
// Exchange only changed plane snapshots in the app's private temporary directory.
@MainActor
private final class RoomPlanes {
    static let shared = RoomPlanes()
    let folder = FileManager.default.temporaryDirectory.appendingPathComponent("sao-room", isDirectory: true)
    private var runID = ""
    private var session: ARKitSession?
    private var tracking: Task<Void, Never>?
    private var polling: Task<Void, Never>?
    private var planes: [String: Plane] = [:]
    private var dirty = false
    private var revision = 0

    struct Plane: Encodable {
        let vertices: [Float]
        let indices: [UInt32]
        let floor: Bool
    }

    func start() {
        try? FileManager.default.removeItem(at: folder)
        try? FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        polling = Task {
            while !Task.isCancelled {
                let token = (try? String(contentsOf: folder.appendingPathComponent("request"), encoding: .utf8)) ?? ""
                if token != runID {
                    stopTracking()
                    runID = token
                    if !token.isEmpty { begin(token) }
                }
                if dirty { publish() }
                try? await Task.sleep(nanoseconds: 250_000_000)
            }
        }
    }

    func stop() {
        polling?.cancel()
        stopTracking()
        try? FileManager.default.removeItem(at: folder)
    }

    private func stopTracking() {
        tracking?.cancel()
        session?.stop()
        session = nil
        planes.removeAll()
        dirty = false
        for name in ["planes", "revision", "status"] {
            try? FileManager.default.removeItem(at: folder.appendingPathComponent(name))
        }
    }

    private func status(_ value: String) {
        try? value.write(to: folder.appendingPathComponent("status"), atomically: true, encoding: .utf8)
    }

    private func begin(_ token: String) {
        guard PlaneDetectionProvider.isSupported else { status("unavailable"); return }
        let ar = ARKitSession()
        let provider = PlaneDetectionProvider(alignments: [.horizontal, .vertical])
        session = ar
        tracking = Task {
            let grants = await ar.requestAuthorization(for: [.worldSensing])
            guard !Task.isCancelled, runID == token else { return }
            guard grants[.worldSensing] == .allowed else { status("denied"); return }
            do {
                try await ar.run([provider])
                guard !Task.isCancelled, runID == token else { return }
                status("tracking")
                for await update in provider.anchorUpdates {
                    guard !Task.isCancelled, runID == token else { return }
                    let anchor = update.anchor
                    let key = anchor.id.uuidString
                    if update.event == .removed {
                        planes.removeValue(forKey: key)
                    } else {
                        planes[key] = geometry(anchor)
                    }
                    dirty = true
                }
            } catch {
                if runID == token && !Task.isCancelled { status("unavailable") }
            }
        }
    }

    private func geometry(_ plane: PlaneAnchor) -> Plane {
        let source = plane.geometry.meshVertices
        let faces = plane.geometry.meshFaces
        let base = source.buffer.contents()
        var vertices = [Float]()
        vertices.reserveCapacity(source.count * 3)
        for i in 0..<source.count {
            let p = base.advanced(by: source.offset + i * source.stride).assumingMemoryBound(to: Float.self)
            let w = plane.originFromAnchorTransform * SIMD4(p[0],p[1],p[2],1)
            vertices.append(contentsOf: [w.x,w.y,w.z])
        }
        let indices = (0..<(faces.count * faces.primitive.indexCount)).map { i -> UInt32 in
            let ptr = faces.buffer.contents().advanced(by: i * faces.bytesPerIndex)
            return faces.bytesPerIndex == 2 ? UInt32(ptr.load(as: UInt16.self)) : ptr.load(as: UInt32.self)
        }
        return Plane(vertices: vertices, indices: indices, floor: plane.surfaceClassification == .floor)
    }

    private func publish() {
        do {
            try JSONEncoder().encode(planes).write(to: folder.appendingPathComponent("planes"), options: .atomic)
            revision += 1
            try "\(runID)-\(revision)".write(to: folder.appendingPathComponent("revision"), atomically: true, encoding: .utf8)
            dirty = false
        } catch { status("unavailable") }
    }
}

@_cdecl("sao_room_start")
public func startRoomTrackingService() { Task { @MainActor in RoomPlanes.shared.start() } }
@_cdecl("sao_room_stop")
public func stopRoomTrackingService() { Task { @MainActor in RoomPlanes.shared.stop() } }
