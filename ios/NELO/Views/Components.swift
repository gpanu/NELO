// Components.swift — building blocks shared by all screens.
// Same message button, same STOP, same header everywhere.

import SwiftUI

struct StopButton: View {
    let action: () -> Void
    var body: some View {
        Button {
            Haptics.stop()
            action()
        } label: {
            HStack(spacing: DS.spaceM) {
                Image(systemName: "octagon.fill")
                Text("STOP")
                    .font(.title3.weight(.heavy))
                    .tracking(2)
            }
            .foregroundStyle(.white)
            .frame(maxWidth: .infinity)
            .frame(height: DS.stopHeight)
            .background(DS.stopRed)
            .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
        }
        .accessibilityLabel("STOP, couper l'affichage du panneau")
    }
}

struct MessageButton: View {
    let message: PanelMessage
    let isFavorite: Bool
    let count: Int
    let action: () -> Void
    let toggleFavorite: () -> Void

    var body: some View {
        HStack(spacing: DS.spaceM) {
            Button {
                Haptics.send()
                action()
            } label: {
                HStack(spacing: DS.spaceM) {
                    SmileyView(smiley: Smileys.all[message.globalSmileyIndex], size: 44)
                    VStack(alignment: .leading, spacing: DS.spaceXS) {
                        Text(message.phrase)
                            .font(DS.buttonPhrase)
                            .foregroundStyle(message.level == 0 ? DS.text : DS.warningYellow)
                            .lineLimit(1)
                        Text(subtitle)
                            .font(DS.caption)
                            .foregroundStyle(DS.secondaryText)
                    }
                    Spacer()
                    Image(systemName: "paperplane.fill")
                        .foregroundStyle(DS.amber)
                }
                .contentShape(Rectangle())
            }
            .buttonStyle(.plain)

            Button {
                Haptics.tap()
                toggleFavorite()
            } label: {
                Image(systemName: isFavorite ? "star.fill" : "star")
                    .font(.title3)
                    .foregroundStyle(isFavorite ? DS.amber : DS.secondaryText)
                    .frame(width: DS.minTarget, height: DS.minTarget)
                    .contentShape(Rectangle())
            }
            .accessibilityLabel(isFavorite ? "Retirer des favoris" : "Ajouter aux favoris")
        }
        .padding(.horizontal, DS.spaceM)
        .frame(minHeight: DS.messageButtonHeight)
        .card()
        .accessibilityElement(children: .contain)
    }

    private var subtitle: String {
        var parts = [message.block.name, "M\(message.index)"]
        if count > 0 { parts.append("\(count)×") }
        if message.level == 2 { parts.append("ALERTE") }
        else if message.level == 1 { parts.append("RAPPEL") }
        return parts.joined(separator: " · ")
    }
}

struct SectionTitle: View {
    let text: String
    var body: some View {
        Text(text.uppercased())
            .font(DS.caption)
            .tracking(1.2)
            .foregroundStyle(DS.secondaryText)
            .frame(maxWidth: .infinity, alignment: .leading)
            .accessibilityAddTraits(.isHeader)
    }
}

struct ErrorBanner: View {
    let text: String
    var body: some View {
        HStack(spacing: DS.spaceM) {
            Image(systemName: "exclamationmark.triangle.fill")
                .foregroundStyle(DS.warningYellow)
            Text(text)
                .font(DS.secondary)
                .foregroundStyle(DS.text)
            Spacer()
        }
        .padding(DS.spaceM)
        .background(DS.surfaceHigh)
        .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
        .accessibilityElement(children: .combine)
    }
}
