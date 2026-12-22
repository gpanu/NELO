// Store.swift — learning base: favorites, counts,
// most popular, custom messages. Persisted as local JSON,
// no account, no data leaves the phone.

import Foundation
import Combine

struct CustomMessage: Identifiable, Codable, Hashable {
    var id: UUID = UUID()
    var normalizedText: String
    var urgent: Bool = false
    var smiley: Int? = nil
    var count: Int = 0
    var isFavorite: Bool = false
}

@MainActor
final class Store: ObservableObject {
    @Published private(set) var favorites: Set<Int> = []
    @Published private(set) var counts: [Int: Int] = [:]
    @Published private(set) var customMessages: [CustomMessage] = []
    @Published var voiceAutoSend: Bool = false {
        didSet { save() }
    }

    private struct PersistedState: Codable {
        var favorites: [Int] = []
        var counts: [String: Int] = [:]
        var customMessages: [CustomMessage] = []
        var voiceAutoSend: Bool = false
    }

    private var fileURL: URL {
        let folder = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        return folder.appendingPathComponent("nelo-store.json")
    }

    init() { load() }

    // MARK: - Favorites and counts

    func isFavorite(_ index: Int) -> Bool { favorites.contains(index) }

    func toggleFavorite(_ index: Int) {
        if favorites.contains(index) { favorites.remove(index) }
        else { favorites.insert(index) }
        save()
    }

    func count(for index: Int) -> Int { counts[index] ?? 0 }

    func recordSend(_ index: Int) {
        counts[index, default: 0] += 1
        save()
    }

    /// Favorites first, then most used, stable catalog order
    /// on ties. This is the learning base.
    var sortedFavorites: [PanelMessage] {
        Catalog.messages
            .filter { favorites.contains($0.index) }
            .sorted { (count(for: $0.index), -$0.index) > (count(for: $1.index), -$1.index) }
    }

    var mostPopular: [PanelMessage] {
        Catalog.messages
            .filter { count(for: $0.index) > 0 }
            .sorted { (count(for: $0.index), -$0.index) > (count(for: $1.index), -$1.index) }
            .prefix(8)
            .map { $0 }
    }

    func resetCounts() {
        counts = [:]
        save()
    }

    // MARK: - Custom messages

    func addCustom(normalizedText: String, urgent: Bool, smiley: Int?) {
        if let i = customMessages.firstIndex(where: {
            $0.normalizedText == normalizedText && $0.urgent == urgent
        }) {
            customMessages[i].count += 1
        } else {
            customMessages.insert(
                CustomMessage(normalizedText: normalizedText,
                                    urgent: urgent, smiley: smiley, count: 1),
                at: 0)
        }
        save()
    }

    func deleteCustom(_ p: CustomMessage) {
        customMessages.removeAll { $0.id == p.id }
        save()
    }

    // MARK: - Persistence

    private func load() {
        guard let data = try? Data(contentsOf: fileURL),
              let state = try? JSONDecoder().decode(PersistedState.self, from: data) else { return }
        favorites = Set(state.favorites)
        counts = Dictionary(uniqueKeysWithValues:
            state.counts.compactMap { k, v in Int(k).map { ($0, v) } })
        customMessages = state.customMessages
        voiceAutoSend = state.voiceAutoSend
    }

    private func save() {
        let state = PersistedState(
            favorites: Array(favorites).sorted(),
            counts: Dictionary(uniqueKeysWithValues: counts.map { (String($0.key), $0.value) }),
            customMessages: customMessages,
            voiceAutoSend: voiceAutoSend)
        if let data = try? JSONEncoder().encode(state) {
            try? data.write(to: fileURL, options: .atomic)
        }
    }
}
