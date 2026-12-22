// BLEProtocol.swift — BLE protocol v1, mirror of the firmware protocol doc.
// Every command goes through here; no magic strings in views.

import Foundation

enum BLEProtocol {
    static let deviceName = "NELO"
    static let serviceUUID = "50414E4E-0001-4000-8000-00805F9B34FB"
    static let cmdUUID = "50414E4E-0002-4000-8000-00805F9B34FB"
    static let stateUUID = "50414E4E-0003-4000-8000-00805F9B34FB"
    static let infoUUID = "50414E4E-0004-4000-8000-00805F9B34FB"

    /// Firmware pacing: 1 state command / 120 ms, except
    /// STOP, rest and urgent commands, always accepted.
    static let pacingMs: UInt64 = 130
    /// Same command repeated < 800 ms is ignored by the firmware.
    static let duplicateMs: UInt64 = 800

    enum Command: Equatable {
        case message(Int)                 // M0-M43
        case smiley(Int)                  // S0-S19
        case text(String, urgent: Bool, smiley: Int?)
        case brightness(Int)              // L0-L2
        case stop                         // X
        case home                      // A
        case rest                        // R
        case next                      // N
        case previous                    // P
        case block(Int)                    // B0-B5
        case state                         // ?

        var text: String {
            switch self {
            case .message(let i): return "M\(i)"
            case .smiley(let i): return "S\(i)"
            case .text(let t, let urgent, let smiley):
                switch (urgent, smiley) {
                case (false, nil): return "T:\(t)"
                case (false, let s?): return "TS\(s):\(t)"
                case (true, nil): return "TU:\(t)"
                case (true, let s?): return "TUS\(s):\(t)"
                }
            case .brightness(let n): return "L\(n)"
            case .stop: return "X"
            case .home: return "A"
            case .rest: return "R"
            case .next: return "N"
            case .previous: return "P"
            case .block(let n): return "B\(n)"
            case .state: return "?"
            }
        }

        /// Exempt from the firmware 120 ms pacing.
        var priority: Bool {
            switch self {
            case .stop, .rest: return true
            case .message(let i): return i >= 31
            case .text(_, let urgent, _): return urgent
            default: return false
            }
        }
    }

    enum Response: Equatable {
        case ok(String)
        case duplicate
        case error(String)
        case event(String)
        case unknown(String)

        static func parse(_ text: String) -> Response {
            if text == "OK DOUBLON" { return .duplicate }
            if text.hasPrefix("OK ") { return .ok(String(text.dropFirst(3))) }
            if text == "OK" { return .ok("") }
            if text.hasPrefix("ERR ") { return .error(String(text.dropFirst(4))) }
            if text.hasPrefix("EVT ") { return .event(String(text.dropFirst(4))) }
            return .unknown(text)
        }

        var errorLabel: String? {
            guard case .error(let code) = self else { return nil }
            switch code {
            case "INDEX": return "Message inconnu du panneau."
            case "FORMAT": return "Commande mal formée."
            case "TEXTE_LONG": return "Texte trop long pour le panneau."
            case "MOT_LONG": return "Un mot est trop long pour une ligne."
            case "CARACTERE": return "Caractère non accepté par le panneau."
            case "TEXTE_VIDE": return "Texte vide."
            case "TROP_LONG": return "Commande trop longue."
            case "TROP_VITE": return "Trop vite, réessaie dans un instant."
            default: return "Refusé par le panneau (\(code))."
            }
        }
    }
}

/// State read from the STATE characteristic, key=value;… format.
struct PanelState: Equatable {
    var state: String = "INCONNU"     // firmware state names, kept verbatim
    var dimmed: Bool = false
    var message: Int = -1            // -1 home, -2 custom, 0-43
    var stage: String = ""           // firmware stage names, kept verbatim
    var brightness: Int = 0          // 0 day, 1 dusk, 2 night
    var ble: Bool = false
    var text: String = ""
    var lines: [String] = []
    var tier: Int = -1

    static func parse(_ raw: String) -> PanelState? {
        var e = PanelState()
        var seen = false
        for part in raw.split(separator: ";") {
            let kv = part.split(separator: "=", maxSplits: 1)
            guard kv.count == 2 else { continue }
            let key = String(kv[0]), value = String(kv[1])
            seen = true
            switch key {
            case "etat": e.state = value
            case "attenue": e.dimmed = value == "1"
            case "msg": e.message = Int(value) ?? -1
            case "etape": e.stage = value
            case "lumin": e.brightness = Int(value) ?? 0
            case "ble": e.ble = value == "1"
            case "texte": e.text = value
            case "lignes":
                e.lines = value.split(separator: "|", omittingEmptySubsequences: false)
                    .map(String.init).filter { !$0.isEmpty }
            case "palier": e.tier = Int(value) ?? -1
            default: break
            }
        }
        return seen ? e : nil
    }

    var label: String {
        switch state {
        case "ACCUEIL": return dimmed ? "Accueil atténué" : "Accueil BONJOUR"
        case "APERCU": return "Aperçu"
        case "DIFFUSION":
            if message >= 0, let m = Catalog.message(message) {
                return "À l'écran : \(m.phrase)"
            }
            if message == -2 { return "À l'écran : \(text)" }
            return "Diffusion"
        case "REPOS": return "Repos, écran noir"
        default: return "État inconnu"
        }
    }
}

enum ConnectionState: Equatable {
    case bluetoothUnavailable(String)
    case searching
    case connecting
    case pairing          // code shown on the TFT, to be entered
    case connected
    case disconnected

    var label: String {
        switch self {
        case .bluetoothUnavailable: return "Bluetooth indisponible"
        case .searching: return "Recherche du panneau"
        case .connecting: return "Connexion"
        case .pairing: return "Code sur le panneau"
        case .connected: return "Panneau connecté"
        case .disconnected: return "Panneau introuvable"
        }
    }
}
