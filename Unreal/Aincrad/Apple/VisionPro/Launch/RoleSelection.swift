import Foundation

// Shared wire value with play::PlayerLook. A single write keeps the character
// and equipment atomic if the game thread starts as the window is dismissed.
struct RoleSelection: Equatable {
    let value: Int
    init(_ saved: Int, enabled: Bool = true) {
        value = enabled && (0..<6).contains(saved) ? saved : 0
    }
    var role: Int { value / 3 }
    var layer: Int { value % 3 }
    var model: String { "Look\(value)" }
    var roleKey: String { role == 0 ? "kirito" : "asuna" }
    var layerKey: String { ["cloth","soft","plate"][layer] }
    func selecting(role: Int) -> Self { Self(role * 3 + layer) }
    func wearing(layer: Int) -> Self { Self(role * 3 + layer) }
}
