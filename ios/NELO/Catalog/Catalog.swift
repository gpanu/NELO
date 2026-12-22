// Catalog.swift — generated from firmware v5; do not hand-edit phrases.
// Indexes M0-M43 are stable forever; coherence is checked by tools/verify-coherence.py.

import Foundation

enum Block: Int, CaseIterable, Identifiable {
    case politeness, excuses, humor, patience, winter, urgent
    var id: Int { rawValue }
    var name: String { ["Politesse","Excuses","Humour","Patience","Hiver","Urgent"][rawValue] }
    var screenName: String { name.uppercased() }
}

struct PanelMessage: Identifiable, Hashable {
    let index: Int            // M0-M43, stable forever
    let phrase: String        // Georges' natural phrase, unchanged (product content)
    let lines: [String]      // frozen firmware TFT rendering
    let tier: Int           // 0=22pt 1=18pt 2=15pt 3=12pt
    let condensed: Bool
    let block: Block
    let level: Int           // 0 normal, 1 reminder, 2 alert
    let smiley: Int           // number within its family
    let smiley3D: Bool
    var id: Int { index }
    var command: String { "M\(index)" }
    var globalSmileyIndex: Int { smiley3D ? smiley + 10 : smiley }
    var urgent: Bool { block == .urgent }
}

enum Catalog {
    static let messages: [PanelMessage] = [
        PanelMessage(index: 0, phrase: "gros merci", lines: ["GROS", "MERCI"], tier: 0, condensed: false, block: .politeness, level: 0, smiley: 6, smiley3D: false),
        PanelMessage(index: 1, phrase: "bonne route", lines: ["BONNE", "ROUTE"], tier: 1, condensed: false, block: .politeness, level: 0, smiley: 7, smiley3D: false),
        PanelMessage(index: 2, phrase: "je te laisse passer", lines: ["JE TE", "LAISSE", "PASSER"], tier: 1, condensed: false, block: .politeness, level: 0, smiley: 7, smiley3D: false),
        PanelMessage(index: 3, phrase: "belle auto", lines: ["BELLE", "AUTO"], tier: 0, condensed: false, block: .politeness, level: 0, smiley: 5, smiley3D: false),
        PanelMessage(index: 4, phrase: "beau son", lines: ["BEAU", "SON"], tier: 0, condensed: false, block: .politeness, level: 0, smiley: 5, smiley3D: false),
        PanelMessage(index: 5, phrase: "c'est chill", lines: ["C'EST", "CHILL"], tier: 0, condensed: false, block: .politeness, level: 0, smiley: 6, smiley3D: false),
        PanelMessage(index: 6, phrase: "respect !", lines: ["RESPECT!"], tier: 2, condensed: false, block: .politeness, level: 0, smiley: 5, smiley3D: false),
        PanelMessage(index: 7, phrase: "my bad", lines: ["MY BAD"], tier: 1, condensed: false, block: .excuses, level: 0, smiley: 3, smiley3D: false),
        PanelMessage(index: 8, phrase: "oups désolé", lines: ["OUPS", "DESOLE"], tier: 1, condensed: false, block: .excuses, level: 0, smiley: 3, smiley3D: false),
        PanelMessage(index: 9, phrase: "c'est ma faute", lines: ["C'EST", "MA", "FAUTE"], tier: 1, condensed: false, block: .excuses, level: 0, smiley: 3, smiley3D: false),
        PanelMessage(index: 10, phrase: "sorry man", lines: ["SORRY", "MAN"], tier: 1, condensed: false, block: .excuses, level: 0, smiley: 3, smiley3D: false),
        PanelMessage(index: 11, phrase: "let's gooo", lines: ["LET'S", "GOOO"], tier: 0, condensed: false, block: .humor, level: 0, smiley: 0, smiley3D: false),
        PanelMessage(index: 12, phrase: "enfin !", lines: ["ENFIN!"], tier: 0, condensed: false, block: .humor, level: 0, smiley: 0, smiley3D: false),
        PanelMessage(index: 13, phrase: "skill issue", lines: ["SKILL", "ISSUE"], tier: 0, condensed: false, block: .humor, level: 0, smiley: 2, smiley3D: false),
        PanelMessage(index: 14, phrase: "t'es un boss", lines: ["T'ES UN", "BOSS"], tier: 1, condensed: false, block: .humor, level: 0, smiley: 5, smiley3D: false),
        PanelMessage(index: 15, phrase: "bravo champion", lines: ["BRAVO", "CHAMPION"], tier: 2, condensed: true, block: .humor, level: 0, smiley: 0, smiley3D: false),
        PanelMessage(index: 16, phrase: "tabarnak", lines: ["TABARNAK"], tier: 3, condensed: false, block: .humor, level: 0, smiley: 1, smiley3D: false),
        PanelMessage(index: 17, phrase: "chilling", lines: ["CHILLING"], tier: 2, condensed: false, block: .humor, level: 0, smiley: 3, smiley3D: true),
        PanelMessage(index: 18, phrase: "I am cruising", lines: ["I AM", "CRUISING"], tier: 2, condensed: false, block: .humor, level: 0, smiley: 3, smiley3D: true),
        PanelMessage(index: 19, phrase: "pas pressé", lines: ["PAS", "PRESSE"], tier: 1, condensed: false, block: .patience, level: 0, smiley: 3, smiley3D: true),
        PanelMessage(index: 20, phrase: "ça avance pas", lines: ["CA", "AVANCE", "PAS"], tier: 2, condensed: false, block: .patience, level: 0, smiley: 4, smiley3D: false),
        PanelMessage(index: 21, phrase: "ce sera pas long", lines: ["CE SERA", "PAS", "LONG"], tier: 2, condensed: false, block: .patience, level: 0, smiley: 7, smiley3D: false),
        PanelMessage(index: 22, phrase: "j'attends moi aussi", lines: ["J'ATTENDS", "MOI AUSSI"], tier: 2, condensed: true, block: .patience, level: 0, smiley: 4, smiley3D: false),
        PanelMessage(index: 23, phrase: "auto devant moi", lines: ["AUTO", "DEVANT", "MOI"], tier: 1, condensed: false, block: .patience, level: 0, smiley: 4, smiley3D: false),
        PanelMessage(index: 24, phrase: "on lâche pas", lines: ["ON", "LACHE", "PAS"], tier: 1, condensed: false, block: .patience, level: 0, smiley: 7, smiley3D: true),
        PanelMessage(index: 25, phrase: "Maudit pont", lines: ["MAUDIT", "PONT"], tier: 1, condensed: false, block: .patience, level: 0, smiley: 2, smiley3D: false),
        PanelMessage(index: 26, phrase: "on est-tu rendus ?", lines: ["ON", "EST-TU", "RENDUS?"], tier: 2, condensed: false, block: .patience, level: 0, smiley: 4, smiley3D: false),
        PanelMessage(index: 27, phrase: "patience mon grand", lines: ["PATIENCE", "MON", "GRAND"], tier: 2, condensed: true, block: .patience, level: 0, smiley: 4, smiley3D: false),
        PanelMessage(index: 28, phrase: "ça glisse en maudit", lines: ["CA GLISSE", "EN MAUDIT"], tier: 2, condensed: true, block: .winter, level: 0, smiley: 8, smiley3D: false),
        PanelMessage(index: 29, phrase: "nids de poule", lines: ["NIDS DE", "POULE"], tier: 1, condensed: false, block: .winter, level: 0, smiley: 8, smiley3D: false),
        PanelMessage(index: 30, phrase: "attache ta tuque", lines: ["ATTACHE", "TA", "TUQUE"], tier: 2, condensed: false, block: .winter, level: 0, smiley: 8, smiley3D: false),
        PanelMessage(index: 31, phrase: "attention ! ralentis !", lines: ["ATTENTION!", "RALENTIS!"], tier: 3, condensed: false, block: .urgent, level: 2, smiley: 9, smiley3D: false),
        PanelMessage(index: 32, phrase: "TU AS UN FLAT !", lines: ["TU AS", "UN", "FLAT!"], tier: 1, condensed: false, block: .urgent, level: 2, smiley: 1, smiley3D: false),
        PanelMessage(index: 33, phrase: "police devant !", lines: ["POLICE", "DEVANT!"], tier: 2, condensed: false, block: .urgent, level: 2, smiley: 9, smiley3D: false),
        PanelMessage(index: 34, phrase: "allume tes lumières !", lines: ["ALLUME", "TES", "LUMIERES!"], tier: 2, condensed: true, block: .urgent, level: 1, smiley: 9, smiley3D: false),
        PanelMessage(index: 35, phrase: "piéton devant", lines: ["PIETON", "DEVANT"], tier: 1, condensed: false, block: .urgent, level: 2, smiley: 9, smiley3D: false),
        PanelMessage(index: 36, phrase: "cycliste devant", lines: ["CYCLISTE", "DEVANT"], tier: 2, condensed: false, block: .urgent, level: 2, smiley: 9, smiley3D: false),
        PanelMessage(index: 37, phrase: "doucement", lines: ["DOUCEMENT"], tier: 3, condensed: true, block: .urgent, level: 2, smiley: 8, smiley3D: false),
        PanelMessage(index: 38, phrase: "ton clignotant !", lines: ["TON", "CLIGNOTANT!"], tier: 3, condensed: true, block: .urgent, level: 1, smiley: 9, smiley3D: false),
        PanelMessage(index: 39, phrase: "lâche ton cell !", lines: ["LACHE", "TON", "CELL!"], tier: 1, condensed: false, block: .urgent, level: 1, smiley: 9, smiley3D: false),
        PanelMessage(index: 40, phrase: "véhicule sur la droite !", lines: ["VEHICULE", "A DROITE!"], tier: 2, condensed: true, block: .urgent, level: 2, smiley: 9, smiley3D: false),
        PanelMessage(index: 41, phrase: "radar devant", lines: ["RADAR", "DEVANT"], tier: 1, condensed: false, block: .urgent, level: 2, smiley: 9, smiley3D: false),
        PanelMessage(index: 42, phrase: "accident devant", lines: ["ACCIDENT", "DEVANT"], tier: 2, condensed: true, block: .urgent, level: 2, smiley: 1, smiley3D: false),
        PanelMessage(index: 43, phrase: "regarde la route", lines: ["REGARDE", "LA", "ROUTE"], tier: 2, condensed: false, block: .urgent, level: 1, smiley: 9, smiley3D: false),
    ]

    static func message(_ index: Int) -> PanelMessage? {
        messages.indices.contains(index) ? messages[index] : nil
    }
    static func messages(in block: Block) -> [PanelMessage] {
        messages.filter { $0.block == block }
    }
}

struct PanelSmiley: Identifiable, Hashable {
    let index: Int      // S0-S19
    let name: String
    let is3D: Bool
    var id: Int { index }
    var command: String { "S\(index)" }
}

enum Smileys {
    static let all: [PanelSmiley] = [
        PanelSmiley(index: 0, name: "WOW", is3D: false),
        PanelSmiley(index: 1, name: "CHOC", is3D: false),
        PanelSmiley(index: 2, name: "MDR", is3D: false),
        PanelSmiley(index: 3, name: "OUPS", is3D: false),
        PanelSmiley(index: 4, name: "POKER", is3D: false),
        PanelSmiley(index: 5, name: "BOSS", is3D: false),
        PanelSmiley(index: 6, name: "POUCE", is3D: false),
        PanelSmiley(index: 7, name: "SALUT", is3D: false),
        PanelSmiley(index: 8, name: "FRETTE", is3D: false),
        PanelSmiley(index: 9, name: "ALERTE", is3D: false),
        PanelSmiley(index: 10, name: "WOW", is3D: true),
        PanelSmiley(index: 11, name: "CHOC", is3D: true),
        PanelSmiley(index: 12, name: "MDR", is3D: true),
        PanelSmiley(index: 13, name: "CHILL", is3D: true),
        PanelSmiley(index: 14, name: "COEUR", is3D: true),
        PanelSmiley(index: 15, name: "BOSS", is3D: true),
        PanelSmiley(index: 16, name: "ETOURDI", is3D: true),
        PanelSmiley(index: 17, name: "GO", is3D: true),
        PanelSmiley(index: 18, name: "PARTY", is3D: true),
        PanelSmiley(index: 19, name: "ALERTE", is3D: true),
    ]
    static var twoD: [PanelSmiley] { all.filter { !$0.is3D } }
    static var is3D: [PanelSmiley] { all.filter { $0.is3D } }
}
