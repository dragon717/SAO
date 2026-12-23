import Foundation

@main struct LaunchTests {
    static func main() throws {
        var boot = Startup()
        precondition(!boot.request())
        boot.receivedLayer()
        precondition(!boot.attached)
        boot.slowStart()
        precondition(boot.phase == .delayed && !boot.request())
        boot.configure()
        precondition(boot.phase == .ready && boot.request())
        boot.configure()
        precondition(boot.phase == .opening && !boot.request())
        boot.finish(opened: false, cancelled: true)
        precondition(boot.phase == .cancelled && boot.request())
        boot.finish(opened: false)
        precondition(boot.phase == .failed && boot.request())
        var other = boot
        boot.finish(opened: true)
        precondition(!boot.canOpen && boot.phase == .attaching)
        boot.receivedLayer()
        boot.receivedLayer()
        precondition(boot.phase == .entered && !boot.request())
        other.receivedLayer()
        precondition(!other.canOpen && other.phase == .attaching)
        other.finish(opened: true)
        precondition(other == boot)
        var late = Startup()
        late.configure()
        precondition(late.request())
        late.slowStart()
        precondition(late.phase == .reconnect && !late.request())
        late.finish(opened: true)
        late.receivedLayer()
        precondition(late.phase == .entered)
        print("PASS startup: configure, duplicate tap, cancel, error, retry, both callback orders, late layer")
        let root = URL(fileURLWithPath: CommandLine.arguments[1])
        let languages = ["en","zh-Hans","zh-Hant"]
        func dictionary(_ file: URL) throws -> [String:String] {
            let data = try Data(contentsOf:file)
            let values = try PropertyListSerialization.propertyList(from:data, options:[], format:nil)
            return values as! [String:String]
        }
        var catalogs = [String:[String:String]]()
        for lang in languages {
            let locale = root.appendingPathComponent(lang + ".lproj")
            for name in ["Localizable","InfoPlist","HUD"] {
                let table = try dictionary(locale.appendingPathComponent(name + ".strings"))
                precondition(name == "HUD" ? table.count >= 50 : table.count >= (name == "InfoPlist" ? 5 : 12))
                precondition(table.values.allSatisfy {!$0.isEmpty && !$0.contains("SwiftMain") && !$0.contains("Waiting for configuration")})
                if name == "Localizable" {
                    for key in ["title","hover","mic","speech","world","ask","system","online","privacy","test","local","empty"] {
                        precondition(table["access." + key] != nil, "Missing access.\(key) in \(lang)")
                    }
                } else if name == "InfoPlist" {
                    for key in ["Microphone","SpeechRecognition","WorldSensing"] {
                        precondition(table["NS" + key + "UsageDescription"] != nil)
                    }
                }
                if let english = catalogs["en/"+name] {
                    precondition(Set(table.keys) == Set(english.keys))
                    for (key,value) in table {
                        precondition(value.components(separatedBy:"%d").count == english[key]!.components(separatedBy:"%d").count)
                    }
                }
                catalogs[lang + "/" + name] = table
            }
        }
        for (pref,expected) in [("zh-Hans-CN","zh-Hans"),("zh-CN","zh-Hans"),("zh-Hant-TW","zh-Hant"),("zh-HK","zh-Hant"),("en-GB","en"),("fr-FR","en")] {
            let chosen = Bundle.preferredLocalizations(from: languages, forPreferences:[pref]).first!
            precondition(chosen == expected, "\(pref) chose \(chosen) instead of \(expected)")
            print("PASS \(pref) → \(chosen)   \(catalogs[chosen+"/Localizable"]!["launch.enter"]!) / \(catalogs[chosen+"/HUD"]!["术式手册"]!)")
        }
    }
}
