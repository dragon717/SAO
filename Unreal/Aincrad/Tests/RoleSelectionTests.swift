import Foundation
@main enum TestSelection {
    static func main() {
        for i in 0..<6 {
            let v = RoleSelection(i)
            precondition(v.value == i && v.model == "Look\(i)")
            precondition(v.selecting(role: 1 - v.role).layer == v.layer)
            for n in 0..<3 {
                let w = v.wearing(layer: n)
                precondition(w.value == n + 3 * v.role && w.layer == n)
            }
            precondition(RoleSelection(i, enabled: false).value == 0)
        }
        for invalid in [Int.min,-1,6,Int.max] { precondition(RoleSelection(invalid).value == 0) }
        print("PASS six looks, disabled developer mode, invalid preference, equipment carryover")
    }
}
