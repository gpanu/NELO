// SettingsView.swift — guided connection, voice options,
// exportable diagnostic log (Georges is on Windows, no
// Xcode: the log is how he reports back).

import SwiftUI

struct SettingsView: View {
    @EnvironmentObject var ble: PanelBLE
    @EnvironmentObject var store: Store
    @State private var confirmForget = false
    @State private var confirmReset = false

    var body: some View {
        ScrollView {
            VStack(spacing: DS.spaceL) {
                HStack {
                    Text("Réglages")
                        .font(DS.screenTitle)
                        .foregroundStyle(DS.text)
                    Spacer()
                    ConnectionBadge(state: ble.connection)
                }
                connectionSection
                voiceSection
                dataSection
                logSection
            }
            .padding(DS.margin)
        }
        .background(DS.background)
        .confirmationDialog("Oublier le panneau ?", isPresented: $confirmForget) {
            Button("Oublier", role: .destructive) { ble.forgetPanel() }
            Button("Annuler", role: .cancel) {}
        } message: {
            Text("Il faudra réappairer avec K1+K4 sur le panneau, et peut-être « Oublier cet appareil » dans les réglages Bluetooth de l'iPhone.")
        }
        .confirmationDialog("Remettre les compteurs à zéro ?", isPresented: $confirmReset) {
            Button("Remettre à zéro", role: .destructive) { store.resetCounts() }
            Button("Annuler", role: .cancel) {}
        } message: {
            Text("Favoris et textes personnalisés sont conservés.")
        }
    }

    private var connectionSection: some View {
        VStack(spacing: DS.spaceM) {
            SectionTitle(text: "Panneau")
            VStack(alignment: .leading, spacing: DS.spaceS) {
                line("État", ble.connection.label)
                line("Écran", ble.panelState?.label ?? "inconnu")
                if !ble.info.isEmpty { line("Info", ble.info) }
                Text("Compte Apple gratuit : renouvelle l'appli dans AltStore avant le jour 7, Refresh All. Ne supprime jamais l'appli expirée avant de la rafraîchir, tes favoris restent.")
                    .font(DS.secondary)
                    .foregroundStyle(DS.warningYellow)
                Text("Appairage : maintiens K1 et K4 ensemble 2 secondes sur le panneau. Un code à 6 chiffres s'affiche sur son écran, saisis-le sur l'iPhone. Ensuite, reconnexion automatique sans code.")
                    .font(DS.secondary)
                    .foregroundStyle(DS.secondaryText)
            }
            .padding(DS.spaceL)
            .frame(maxWidth: .infinity, alignment: .leading)
            .card()

            HStack(spacing: DS.spaceM) {
                button("Rechercher", icon: "antenna.radiowaves.left.and.right") {
                    ble.restartSearch()
                }
                button("État", icon: "arrow.clockwise") { ble.requestState() }
            }
            Button(role: .destructive) {
                confirmForget = true
            } label: {
                Text("Oublier le panneau")
                    .font(DS.buttonPhrase)
                    .foregroundStyle(DS.stopRed)
                    .frame(maxWidth: .infinity)
                    .frame(height: DS.minTarget)
                    .background(DS.surface)
                    .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
            }
        }
    }

    private var voiceSection: some View {
        VStack(spacing: DS.spaceM) {
            SectionTitle(text: "Voix")
            VStack(alignment: .leading, spacing: DS.spaceS) {
                Toggle("Envoi vocal automatique", isOn: $store.voiceAutoSend)
                    .font(DS.body)
                    .foregroundStyle(DS.text)
                    .tint(DS.amber)
                Text("Seulement quand la confiance est très haute, et seulement vers un message du catalogue. Un texte libre dicté n'est jamais envoyé sans ton tap. Désactivé par défaut.")
                    .font(DS.secondary)
                    .foregroundStyle(DS.secondaryText)
            }
            .padding(DS.spaceL)
            .frame(maxWidth: .infinity, alignment: .leading)
            .card()
        }
    }

    private var dataSection: some View {
        VStack(spacing: DS.spaceM) {
            SectionTitle(text: "Base qui apprend")
            Button {
                confirmReset = true
            } label: {
                Text("Remettre les compteurs à zéro")
                    .font(DS.buttonPhrase)
                    .foregroundStyle(DS.text)
                    .frame(maxWidth: .infinity)
                    .frame(height: DS.minTarget)
                    .background(DS.surface)
                    .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
            }
        }
    }

    private var logSection: some View {
        VStack(spacing: DS.spaceM) {
            HStack {
                SectionTitle(text: "Journal de diagnostic")
                ShareLink(item: logText) {
                    Label("Partager", systemImage: "square.and.arrow.up")
                        .font(DS.caption)
                        .foregroundStyle(DS.amber)
                }
            }
            Text(ble.log.isEmpty ? "Rien pour l'instant." : ble.log.suffix(30).joined(separator: "\n"))
                .font(.system(.caption, design: .monospaced))
                .foregroundStyle(DS.secondaryText)
                .frame(maxWidth: .infinity, alignment: .leading)
                .padding(DS.spaceM)
                .card()
                .accessibilityLabel("Journal de diagnostic, \(ble.log.count) lignes")
        }
    }

    private var logText: String {
        (["NELO — journal de diagnostic",
          "État : \(ble.connection.label)",
          "Info : \(ble.info)", ""]
         + ble.log).joined(separator: "\n")
    }

    private func line(_ title: String, _ value: String) -> some View {
        HStack {
            Text(title).font(DS.secondary).foregroundStyle(DS.secondaryText)
            Spacer()
            Text(value).font(DS.secondary).foregroundStyle(DS.text)
                .multilineTextAlignment(.trailing)
        }
    }

    private func button(_ title: String, icon: String,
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
}
