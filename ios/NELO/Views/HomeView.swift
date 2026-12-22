// HomeView.swift — connection, live preview, STOP,
// favorites and most popular. The first screen opened.

import SwiftUI

struct HomeView: View {
    @EnvironmentObject var ble: PanelBLE
    @EnvironmentObject var store: Store

    var body: some View {
        ScrollView {
            VStack(spacing: DS.spaceL) {
                header
                preview
                if let error = ble.lastError {
                    ErrorBanner(text: error)
                }
                StopButton { ble.send(.stop) }
                quickControls
                if !store.sortedFavorites.isEmpty {
                    section(title: "Favoris", messages: store.sortedFavorites)
                }
                if !store.mostPopular.isEmpty {
                    section(title: "Plus populaires", messages: store.mostPopular)
                }
                if store.sortedFavorites.isEmpty && store.mostPopular.isEmpty {
                    gettingStarted
                }
            }
            .padding(DS.margin)
        }
        .background(DS.background)
    }

    private var header: some View {
        HStack {
            VStack(alignment: .leading, spacing: DS.spaceXS) {
                Text("Panneau Audi")
                    .font(DS.screenTitle)
                    .foregroundStyle(DS.text)
                Text(ble.panelState?.label ?? "En attente du panneau")
                    .font(DS.secondary)
                    .foregroundStyle(DS.secondaryText)
            }
            Spacer()
            ConnectionBadge(state: ble.connection)
        }
    }

    @ViewBuilder
    private var preview: some View {
        if let e = ble.panelState, e.message >= 0,
           let m = Catalog.message(e.message) {
            TFTPreview(message: m)
        } else if let e = ble.panelState, e.message == -2, !e.lines.isEmpty {
            TFTPreview(lines: e.lines, level: 0,
                      tier: e.tier >= 0 ? e.tier : 2)
        } else if ble.panelState?.state == "REPOS" {
            TFTPreview(lines: [], level: 0, tier: 2, dimmed: true)
                .overlay(Text("REPOS").font(DS.caption)
                    .foregroundStyle(DS.secondaryText))
        } else {
            TFTPreview(lines: ["BONJOUR"], level: 0, tier: 2,
                      dimmed: ble.connection != .connected)
        }
    }

    private var quickControls: some View {
        VStack(spacing: DS.spaceM) {
            HStack(spacing: DS.spaceM) {
                quickButton("Accueil", icon: "house.fill") { ble.send(.home) }
                quickButton("Repos", icon: "moon.fill") { ble.send(.rest) }
            }
            VStack(alignment: .leading, spacing: DS.spaceS) {
                SectionTitle(text: "Luminosité")
                HStack(spacing: DS.spaceS) {
                    ForEach(0..<3, id: \.self) { n in
                        Button {
                            Haptics.tap()
                            ble.send(.brightness(n))
                        } label: {
                            Text(["Jour", "Crépuscule", "Nuit"][n])
                                .font(DS.buttonPhrase)
                                .foregroundStyle(isChosen(n) ? .black : DS.text)
                                .frame(maxWidth: .infinity)
                                .frame(height: DS.minTarget)
                                .background(isChosen(n) ? DS.amber : DS.surface)
                                .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
                        }
                        .accessibilityLabel("Luminosité \(["jour", "crépuscule", "nuit"][n])")
                        .accessibilityAddTraits(isChosen(n) ? .isSelected : [])
                    }
                }
            }
            if ble.connection != .connected {
                Button {
                    ble.restartSearch()
                } label: {
                    Label("Rechercher le panneau", systemImage: "antenna.radiowaves.left.and.right")
                        .font(DS.buttonPhrase)
                        .foregroundStyle(.black)
                        .frame(maxWidth: .infinity)
                        .frame(height: DS.minTarget)
                        .background(DS.amber)
                        .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
                }
                Text("Premier appairage : maintiens K1 et K4 ensemble 2 secondes sur le panneau, puis saisis ici le code affiché sur son écran.")
                    .font(DS.secondary)
                    .foregroundStyle(DS.secondaryText)
            }
        }
    }

    private func isChosen(_ n: Int) -> Bool {
        ble.panelState?.brightness == n
    }

    private func quickButton(_ title: String, icon: String,
                              action: @escaping () -> Void) -> some View {
        Button {
            Haptics.tap()
            action()
        } label: {
            Label(title, systemImage: icon)
                .font(DS.buttonPhrase)
                .foregroundStyle(DS.text)
                .frame(maxWidth: .infinity)
                .frame(height: DS.minTarget)
                .background(DS.surface)
                .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
                .overlay(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous)
                    .stroke(DS.border, lineWidth: 1))
        }
    }

    private func section(title: String, messages: [PanelMessage]) -> some View {
        VStack(spacing: DS.spaceM) {
            SectionTitle(text: title)
            ForEach(messages) { m in
                MessageButton(
                    message: m,
                    isFavorite: store.isFavorite(m.index),
                    count: store.count(for: m.index),
                    action: {
                        ble.send(.message(m.index))
                        store.recordSend(m.index)
                    },
                    toggleFavorite: { store.toggleFavorite(m.index) })
            }
        }
    }

    private var gettingStarted: some View {
        VStack(alignment: .leading, spacing: DS.spaceS) {
            SectionTitle(text: "Pour commencer")
            Text("Choisis un message dans l'onglet Messages, mets tes préférés en favori avec l'étoile. Ils resteront ici, les plus utilisés en premier. Usage passager ou à l'arrêt.")
                .font(DS.secondary)
                .foregroundStyle(DS.secondaryText)
        }
        .padding(DS.spaceL)
        .frame(maxWidth: .infinity, alignment: .leading)
        .card()
    }
}
