// Similarity.swift — voice filtering into the catalog.
// Georges' vision: speak, the app finds the closest preset
// message. Explicit confidence score, never auto-send
// below the high threshold, and never send free text
// he has not validated himself.

import Foundation

struct SimilarityResult: Identifiable {
    let message: PanelMessage
    let score: Double          // 0...1
    var id: Int { message.index }
}

enum Similarity {
    /// Above this: direct send allowed if Georges enabled
    /// voice auto-send (off by default).
    static let directSendThreshold = 0.85
    /// Above this: main proposal is highlighted.
    static let proposalThreshold = 0.55

    /// Stop words removed on both sides before comparing.
    private static let stopWords: Set<String> = [
        "LE", "LA", "LES", "UN", "UNE", "DES", "DE", "DU", "AU", "AUX",
        "ET", "EST", "C'EST", "JE", "TU", "IL", "ON", "CA", "CE",
        "MON", "TON", "SON", "POUR", "SUR", "DANS", "AVEC", "QUE",
        "QUI", "PLUS", "TRES", "VRAIMENT", "EH", "HE",
        // Negations kept: the negated phrase must not match the plain one.
        "DIS", "DIS-LUI", "AFFICHE", "MONTRE", "ENVOIE", "METS",
    ]

    static func tokens(_ text: String) -> [String] {
        Normalization.normalize(text)
            .split(separator: " ")
            .map(String.init)
            .filter { !stopWords.contains($0) }
    }

    /// Bounded Levenshtein distance, short strings.
    static func levenshtein(_ a: String, _ b: String) -> Int {
        let x = Array(a), y = Array(b)
        if x.isEmpty { return y.count }
        if y.isEmpty { return x.count }
        var prev = Array(0...y.count)
        var curr = [Int](repeating: 0, count: y.count + 1)
        for i in 1...x.count {
            curr[0] = i
            for j in 1...y.count {
                let cost = x[i - 1] == y[j - 1] ? 0 : 1
                curr[j] = min(prev[j] + 1, curr[j - 1] + 1, prev[j - 1] + cost)
            }
            swap(&prev, &curr)
        }
        return prev[y.count]
    }

    /// Word similarity: 1 identical, decays with edit distance;
    /// long common prefix = bonus (truncated dictation).
    static func wordSimilarity(_ a: String, _ b: String) -> Double {
        if a == b { return 1 }
        let d = levenshtein(a, b)
        let base = 1.0 - Double(d) / Double(max(a.count, b.count))
        var prefixLength = 0
        for (ca, cb) in zip(a, b) {
            if ca == cb { prefixLength += 1 } else { break }
        }
        let bonus = prefixLength >= 4 ? 0.08 : 0
        return min(1, max(0, base + bonus))
    }

    /// Score of dictated phrase vs catalog message.
    /// Combination: message word coverage (F1 over greedy
    // matching), global string similarity, bonus when all
    /// significant words are present.
    static func score(dictated: String, message: PanelMessage) -> Double {
        let jd = tokens(dictated)
        let jm = tokens(message.phrase)
        guard !jd.isEmpty, !jm.isEmpty else { return 0 }

        // Greedy matching, best first.
        var pairs: [(Int, Int, Double)] = []
        for (i, a) in jd.enumerated() {
            for (j, b) in jm.enumerated() {
                let s = wordSimilarity(a, b)
                if s >= 0.6 { pairs.append((i, j, s)) }
            }
        }
        pairs.sort { $0.2 > $1.2 }
        var usedD = Set<Int>(), usedM = Set<Int>()
        var sum = 0.0
        for (i, j, s) in pairs where !usedD.contains(i) && !usedM.contains(j) {
            usedD.insert(i); usedM.insert(j); sum += s
        }
        let precision = sum / Double(jd.count)
        let recall = sum / Double(jm.count)
        let f1 = (precision + recall) > 0
            ? 2 * precision * recall / (precision + recall) : 0

        let dictatedString = jd.joined(separator: " ")
        let messageString = jm.joined(separator: " ")
        let global = 1.0 - Double(levenshtein(dictatedString, messageString))
            / Double(max(dictatedString.count, messageString.count))

        var total = 0.72 * f1 + 0.28 * global
        if usedM.count == jm.count && jm.count > 1 { total += 0.05 }
        return min(1, total)
    }


    /// Natural aliases per index (voice spec). They change
    /// neither the index nor the displayed phrase.
    static let alias: [Int: [String]] = [
        0: ["merci beaucoup", "merci", "merci bien"],
        1: ["bonne journée", "bon voyage"],
        2: ["passe", "vas-y passe", "après toi"],
        3: ["beau char", "belle voiture"],
        4: ["beau bruit", "beau son de moteur"],
        5: ["chill", "relax", "pas de stress"],
        6: ["respect", "chapeau"],
        8: ["désolé", "pardon", "excuse-moi", "oups"],
        9: ["ma faute", "je m'excuse"],
        10: ["sorry"],
        11: ["let's go", "on y va", "go go go"],
        12: ["enfin", "enfin ça avance"],
        14: ["boss"],
        15: ["bravo"],
        17: ["je chill"],
        18: ["cruising", "je cruise"],
        19: ["prends ton temps", "je suis pas pressé"],
        20: ["on bouge pas", "c'est bloqué"],
        21: ["pas long", "une minute"],
        22: ["moi aussi j'attends", "j'attends aussi"],
        23: ["l'auto devant"],
        24: ["lâche pas", "tiens bon"],
        25: ["le pont encore"],
        26: ["on arrive-tu"],
        27: ["patience", "calme-toi"],
        28: ["ça glisse", "c'est glissant", "chaussée glissante"],
        29: ["nid de poule", "trous dans la rue", "plein de trous"],
        30: ["ça va brasser"],
        31: ["ralentis", "attention ralentis", "roule moins vite"],
        32: ["flat", "tu as un flat", "pneu crevé", "ton pneu est à plat"],
        33: ["police en avant", "la police devant"],
        34: ["tes lumières", "tes phares"],
        35: ["piéton en avant", "quelqu'un traverse"],
        36: ["vélo devant", "cycliste en avant"],
        37: ["vas-y doucement", "roule doucement"],
        38: ["clignotant", "ton flasher"],
        39: ["ton téléphone", "regarde pas ton cell"],
        40: ["véhicule à droite", "auto à droite", "sur ta droite"],
        41: ["radar en avant", "photo radar"],
        42: ["accident en avant", "collision devant"],
        43: ["yeux sur la route"],
    ]

    /// Final score: best of phrase and aliases; tone caps
    /// for M13/M27 on paraphrase only.
    static func scoreFinal(dictated: String, message: PanelMessage) -> Double {
        let phrase = score(dictated: dictated, message: message)
        var best = phrase
        for a in alias[message.index] ?? [] {
            let aliasMessage = PanelMessage(index: message.index, phrase: a,
                lines: message.lines, tier: message.tier,
                condensed: message.condensed, block: message.block,
                level: message.level, smiley: message.smiley,
                smiley3D: message.smiley3D)
            best = max(best, score(dictated: dictated, message: aliasMessage))
        }
        if (message.index == 13 || message.index == 27) && best > phrase {
            best = min(best, 0.84)
        }
        return best
    }

    /// Auto-send decision: threshold + margin over 2nd, raised
    /// for urgent. Never free text here.
    static func autoSendAllowed(_ results: [SimilarityResult]) -> PanelMessage? {
        guard let first = results.first else { return nil }
        let second = results.dropFirst().first?.score ?? 0
        let margin = first.score - second
        if first.message.urgent {
            return (first.score >= 0.90 && margin >= 0.15) ? first.message : nil
        }
        return (first.score >= 0.85 && margin >= 0.12) ? first.message : nil
    }

    /// Best candidates, sorted, low display threshold.
    static func rank(dictated: String, limit: Int = 4) -> [SimilarityResult] {
        Catalog.messages
            .map { SimilarityResult(message: $0, score: scoreFinal(dictated: dictated, message: $0)) }
            .filter { $0.score >= 0.30 }
            .sorted { $0.score > $1.score }
            .prefix(limit)
            .map { $0 }
    }

    /// Brief summary proposed as fallback when no message
    /// matches: first significant words, bounded by panel
    /// limits, ALWAYS validated by Georges before sending.
    static func briefSummary(_ dictated: String) -> String? {
        let words = tokens(dictated)
        guard !words.isEmpty else { return nil }
        var chosen: [String] = []
        var length = 0
        for word in words.prefix(Normalization.maxWords) {
            let added = word.count + (chosen.isEmpty ? 0 : 1)
            if length + added > Normalization.maxCharacters { break }
            chosen.append(word)
            length += added
        }
        guard !chosen.isEmpty else { return nil }
        let text = chosen.joined(separator: " ")
        return Normalization.validate(text) == nil ? text : nil
    }
}

/// Voice-layer content guardrail: the app never proposes
/// an insulting summary aimed at someone. Catalog messages
/// are Georges' own, unchanged; this only covers dictated
/// free text.
enum ContentGuardrail {
    private static let refusedTerms: [String] = [
        "CONNARD", "SALAUD", "ENCULE", "FILS DE PUTE", "PUTE",
        "TUE TOI", "CREVE", "BATARD", "TROU DE CUL",
    ]

    static func acceptable(_ normalizedText: String) -> Bool {
        !refusedTerms.contains { normalizedText.contains($0) }
    }
}
