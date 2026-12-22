// Normalization.swift — exact mirror of firmware v5.
// The panel only knows A-Z 0-9 ' ! ? - and space.
// The app normalizes before sending to show the real preview;
// firmware re-normalizes on its side; the STATE echo is truth.

import Foundation

enum Normalization {
    static let maxCharacters = 32
    static let maxWords = 5

    enum Problem: Equatable {
        case empty
        case tooLong(characters: Int)
        case tooManyWords(words: Int)
        case wordTooLong(word: String)
    }

    /// Folds accents and case like the firmware.
    /// Example (French input): accented phrase -> DESOLE CA GLISSE
    static func normalize(_ text: String) -> String {
        var s = text
        // Ligatures and apostrophes before accent folding.
        s = s.replacingOccurrences(of: "œ", with: "oe")
             .replacingOccurrences(of: "Œ", with: "OE")
             .replacingOccurrences(of: "æ", with: "ae")
             .replacingOccurrences(of: "Æ", with: "AE")
             .replacingOccurrences(of: "\u{2019}", with: "'")
             .replacingOccurrences(of: "\u{2018}", with: "'")
             .replacingOccurrences(of: "`", with: "'")
        // Diacritic folding (e-acute -> e, c-cedilla -> c, ...).
        s = s.folding(options: [.diacriticInsensitive], locale: Locale(identifier: "fr_CA"))
        s = s.uppercased()
        // Keep only the panel alphabet; the rest becomes space.
        let allowed = Set<Character>("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'!?-")
        var output: [Character] = []
        for c in s {
            if allowed.contains(c) {
                output.append(c)
            } else if c.isWhitespace || c == "," || c == "." || c == ";" || c == ":" {
                output.append(" ")
            }
            // Any other character is dropped, as in the firmware.
        }
        // Spaces merged, edges trimmed.
        let words = String(output).split(separator: " ").map(String.init)
        return words.joined(separator: " ")
    }

    /// Validates already-normalized text against firmware limits.
    /// No silent truncation: refuse and explain.
    static func validate(_ normalized: String) -> Problem? {
        if normalized.isEmpty { return .empty }
        let words = normalized.split(separator: " ")
        if words.count > maxWords { return .tooManyWords(words: words.count) }
        if normalized.count > maxCharacters {
            return .tooLong(characters: normalized.count)
        }
        // A single word must fit one 148 px line at the 12 pt tier:
        // firmware refuses with ERR MOT_LONG beyond that.
        // Prudent app-side threshold: 12 characters.
        if let long = words.first(where: { $0.count > 12 }) {
            return .wordTooLong(word: String(long))
        }
        return nil
    }

    static func problemMessage(_ p: Problem) -> String {
        switch p {
        case .empty:
            return "Écris un texte avant d'envoyer."
        case .tooLong(let n):
            return "\(n) caractères, maximum \(maxCharacters) sur le panneau."
        case .tooManyWords(let n):
            return "\(n) mots, maximum \(maxWords) sur le panneau."
        case .wordTooLong(let word):
            return "« \(word) » est trop long pour une ligne du panneau."
        }
    }

    /// Preview composition: balanced lines, 3 maximum, same
    /// spirit as the firmware composer. The STATE echo after
    /// sending remains the truth; this is only a preview.
    static func compose(_ normalized: String) -> [String] {
        let words = normalized.split(separator: " ").map(String.init)
        guard !words.isEmpty else { return [] }
        // Try 1, 2, 3 lines; keep the composition whose longest
        // line is shortest (balance), preferring fewer lines
        // on ties.
        var best: [String] = [normalized]
        var bestScore = normalized.count
        for lineCount in 2...3 where words.count >= lineCount {
            // Splits at spaces only, bounded exhaustive search:
            // 5 words max, so at most 6 compositions.
            for lines in compositions(words: words, en: lineCount) {
                let score = lines.map(\.count).max() ?? 0
                if score < bestScore {
                    bestScore = score
                    best = lines
                }
            }
        }
        return best
    }

    private static func compositions(words: [String], en n: Int) -> [[String]] {
        if n == 1 { return [[words.joined(separator: " ")]] }
        var result: [[String]] = []
        for splitPoint in 1...(words.count - n + 1) {
            let head = words[..<splitPoint].joined(separator: " ")
            for rest in compositions(words: Array(words[splitPoint...]), en: n - 1) {
                result.append([head] + rest)
            }
        }
        return result
    }

    /// Estimated tier from the longest line, v4 scale.
    /// Preview approximation only.
    static func estimatedTier(lines: [String]) -> Int {
        let maxLen = lines.map(\.count).max() ?? 0
        switch maxLen {
        case ...6: return 0    // 22 pt
        case ...8: return 1    // 18 pt
        case ...10: return 2   // 15 pt
        default: return 3      // 12 pt
        }
    }
}
