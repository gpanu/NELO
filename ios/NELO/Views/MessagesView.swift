// MessagesView.swift — catalog of 44 in 6 blocks, search,
// block chips, preview of the selected message before sending.

import SwiftUI

struct MessagesView: View {
    @EnvironmentObject var ble: PanelBLE
    @EnvironmentObject var store: Store
    @State private var searching = ""
    @State private var selectedBlock: Block? = nil
    @State private var selection: PanelMessage? = nil

    var body: some View {
        NavigationStack {
        ScrollView {
            VStack(spacing: DS.spaceL) {
                header
                if let selection {
                    VStack(spacing: DS.spaceM) {
                        TFTPreview(message: selection)
                        StopButton { ble.send(.stop) }
                    }
                }
                chips
                ForEach(displayedBlocks) { block in
                    let messages = displayedMessages(in: block)
                    if !messages.isEmpty {
                        VStack(spacing: DS.spaceM) {
                            SectionTitle(text: block.name)
                            ForEach(messages) { m in
                                MessageButton(
                                    message: m,
                                    isFavorite: store.isFavorite(m.index),
                                    count: store.count(for: m.index),
                                    action: {
                                        selection = m
                                        ble.send(.message(m.index))
                                        store.recordSend(m.index)
                                    },
                                    toggleFavorite: { store.toggleFavorite(m.index) })
                            }
                        }
                    }
                }
                if noResults {
                    Text("Aucun message pour « \(searching) ».")
                        .font(DS.secondary)
                        .foregroundStyle(DS.secondaryText)
                        .padding(.top, DS.spaceXL)
                }
            }
            .padding(DS.margin)
        }
        .background(DS.background)
        .searchable(text: $searching, prompt: "Chercher un message")
        .navigationBarHidden(true)
        }
    }

    private var header: some View {
        HStack {
            Text("Messages")
                .font(DS.screenTitle)
                .foregroundStyle(DS.text)
            Spacer()
            ConnectionBadge(state: ble.connection)
        }
    }

    private var chips: some View {
        ScrollView(.horizontal, showsIndicators: false) {
            HStack(spacing: DS.spaceS) {
                chip(title: "Tous", isActive: selectedBlock == nil) { selectedBlock = nil }
                ForEach(Block.allCases) { block in
                    chip(title: block.name, isActive: selectedBlock == block) {
                        selectedBlock = selectedBlock == block ? nil : block
                    }
                }
            }
            .padding(.vertical, DS.spaceXS)
        }
    }

    private func chip(title: String, isActive: Bool, action: @escaping () -> Void) -> some View {
        Button {
            Haptics.tap()
            action()
        } label: {
            Text(title)
                .font(DS.buttonPhrase)
                .foregroundStyle(isActive ? .black : DS.text)
                .padding(.horizontal, DS.spaceL)
                .frame(height: 44)
                .background(isActive ? DS.amber : DS.surface)
                .clipShape(Capsule())
        }
        .accessibilityAddTraits(isActive ? .isSelected : [])
    }

    private var displayedBlocks: [Block] {
        selectedBlock.map { [$0] } ?? Block.allCases
    }

    private func displayedMessages(in block: Block) -> [PanelMessage] {
        let base = Catalog.messages(in: block)
        let q = Normalization.normalize(searching)
        guard !q.isEmpty else { return base }
        return base.filter {
            Normalization.normalize($0.phrase).contains(q)
                || $0.lines.joined(separator: " ").contains(q)
        }
    }

    private var noResults: Bool {
        displayedBlocks.allSatisfy { displayedMessages(in: $0).isEmpty }
    }
}
