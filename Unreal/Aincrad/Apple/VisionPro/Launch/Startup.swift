/// One transition per process. The compositor callback and the async open
/// result can arrive in either order. Neither one alone closes the window.
struct Startup: Equatable {
    enum Phase: String {
        case preparing, delayed, ready, opening, attaching, cancelled, failed, entered, reconnect
    }
    private(set) var phase = Phase.preparing
    private(set) var configured = false
    private(set) var attached = false
    private(set) var opened = false
    var canOpen: Bool {
        configured && !attached && [.ready, .failed, .cancelled].contains(phase)
    }
    mutating func configure() {
        guard !configured else { return }
        configured = true
        phase = .ready
    }
    mutating func slowStart() {
        if phase == .preparing { phase = .delayed }
        else if phase == .attaching || phase == .opening { phase = .reconnect }
    }
    mutating func request() -> Bool {
        guard canOpen else { return false }
        phase = .opening
        return true
    }
    mutating func receivedLayer() {
        guard !attached && [.opening, .attaching, .reconnect].contains(phase) else { return }
        attached = true
        phase = opened ? .entered : .attaching
    }
    mutating func finish(opened success: Bool, cancelled: Bool = false) {
        guard [.opening, .attaching, .reconnect].contains(phase) else { return }
        opened = success
        if success { phase = attached ? .entered : .attaching }
        else if attached { phase = .reconnect }
        else { phase = cancelled ? .cancelled : .failed }
    }
}
