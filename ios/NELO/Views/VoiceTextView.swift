// VoiceTextView.swift — filtered voice + custom text.
// Rules: proposal first, direct send only if score is
// very high AND the option is enabled by Georges; free
// text always validated by him before sending, TFT preview first.

import SwiftUI

struct VoiceTextView: View {
    @EnvironmentObject var ble: PanelBLE
    @EnvironmentObject var store: Store
    @StateObject private var transcription = Transcription()

    @State private var dictated = ""
    @State private var results: [SimilarityResult] = []
    @State private var freeText = ""
    @State private var urgent = false
    @State private var notice: String?

    var body: some View {
        ScrollView {
            VStack(spacing: DS.spaceL) {
                HStack {
                    Text("Voix et texte")
                        .font(DS.screenTitle)
                        .foregroundStyle(DS.text)
                    Spacer()
                    ConnectionBadge(state: ble.connection)
                }
                voiceSection
                textSection
                StopButton { ble.send(.stop) }
                Text("Usage passager ou à l'arrêt. La transcription reste sur ton iPhone.")
                    .font(DS.secondary)
                    .foregroundStyle(DS.secondaryText)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }
            .padding(DS.margin)
        }
        .background(DS.background)
        .onChange(of: transcription.partialText) { newValue in
            if !newValue.isEmpty { dictated = newValue }
        }
        .onChange(of: transcription.finalText) { final in
            // Decide only on the final result, never on partials.
            if let final, !final.isEmpty {
                dictated = final
                analyzeDictation()
            }
        }
        .onDisappear { transcription.stop() }
    }

    // MARK: Voice

    private var voiceSection: some View {
        VStack(spacing: DS.spaceM) {
            SectionTitle(text: "Parler")
            Button {
                Haptics.tap()
                if transcription.isRunning {
                    transcription.stop()
                } else {
                    dictated = ""
                    results = []
                    notice = nil
                    Task { await transcription.start() }
                }
            } label: {
                HStack(spacing: DS.spaceM) {
                    Image(systemName: transcription.isRunning ? "stop.circle.fill" : "mic.fill")
                        .font(.title)
                    Text(transcription.isRunning ? "J'écoute… touche pour arrêter"
                                               : "Dicter un message")
                        .font(DS.buttonPhrase)
                }
                .foregroundStyle(transcription.isRunning ? .white : .black)
                .frame(maxWidth: .infinity)
                .frame(height: DS.stopHeight)
                .background(transcription.isRunning ? DS.stopRed : DS.amber)
                .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
            }
            .accessibilityLabel(transcription.isRunning ? "Arrêter la dictée" : "Dicter un message")

            if !dictated.isEmpty {
                Text("« \(dictated) »")
                    .font(DS.body)
                    .foregroundStyle(DS.text)
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .padding(DS.spaceM)
                    .card()
            }
            if let error = transcription.error {
                ErrorBanner(text: error)
            }
            if let notice {
                ErrorBanner(text: notice)
            }
            ForEach(results) { r in
                VStack(spacing: DS.spaceXS) {
                    MessageButton(
                        message: r.message,
                        isFavorite: store.isFavorite(r.message.index),
                        count: store.count(for: r.message.index),
                        action: { send(r.message) },
                        toggleFavorite: { store.toggleFavorite(r.message.index) })
                    HStack {
                        Text(confidenceLabel(r.score))
                            .font(DS.caption)
                            .foregroundStyle(r.score >= Similarity.proposalThreshold
                                             ? DS.okGreen : DS.secondaryText)
                        Spacer()
                    }
                    .padding(.horizontal, DS.spaceS)
                }
            }
            if !dictated.isEmpty && results.isEmpty && !transcription.isRunning {
                Text("Aucun message proche. Le résumé ci-dessous peut servir, à toi de le valider.")
                    .font(DS.secondary)
                    .foregroundStyle(DS.secondaryText)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }
            if let summary = proposedSummary {
                VStack(spacing: DS.spaceM) {
                    SectionTitle(text: "Résumé proposé, à valider")
                    TFTPreview(normalizedText: summary, urgent: false)
                    Button {
                        freeText = summary
                        urgent = false
                    } label: {
                        Text("Mettre dans le texte personnalisé")
                            .font(DS.buttonPhrase)
                            .foregroundStyle(DS.amber)
                            .frame(maxWidth: .infinity)
                            .frame(height: DS.minTarget)
                            .background(DS.surface)
                            .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
                    }
                }
            }
        }
    }

    private var proposedSummary: String? {
        guard !dictated.isEmpty, !transcription.isRunning,
              results.first.map({ $0.score < Similarity.proposalThreshold }) ?? true,
              let summary = Similarity.briefSummary(dictated),
              ContentGuardrail.acceptable(summary) else { return nil }
        return summary
    }

    private func confidenceLabel(_ score: Double) -> String {
        "Confiance \(Int((score * 100).rounded())) %"
    }

    private func analyzeDictation() {
        results = Similarity.rank(dictated: dictated)
        if store.voiceAutoSend,
           let m = Similarity.autoSendAllowed(results),
           let first = results.first {
            send(m)
            notice = "Envoyé : \(m.phrase) (\(confidenceLabel(first.score))). STOP pour couper."
        }
    }

    private func send(_ m: PanelMessage) {
        ble.send(.message(m.index))
        store.recordSend(m.index)
    }

    // MARK: Custom text

    private var normalized: String { Normalization.normalize(freeText) }
    private var problem: Normalization.Problem? {
        freeText.isEmpty ? nil : Normalization.validate(normalized)
    }
    private var acceptable: Bool { ContentGuardrail.acceptable(normalized) }

    private var textSection: some View {
        VStack(spacing: DS.spaceM) {
            SectionTitle(text: "Texte personnalisé")
            TextField("Ex. désolé ça glisse", text: $freeText, axis: .vertical)
                .font(DS.body)
                .foregroundStyle(DS.text)
                .padding(DS.spaceM)
                .background(DS.surface)
                .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
                .overlay(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous)
                    .stroke(DS.border, lineWidth: 1))
                .accessibilityLabel("Texte personnalisé à afficher")

            if !normalized.isEmpty {
                TFTPreview(normalizedText: normalized, urgent: urgent)
                Text("Sur le panneau : \(normalized) · \(normalized.count)/\(Normalization.maxCharacters) caractères")
                    .font(DS.caption)
                    .foregroundStyle(DS.secondaryText)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }
            if let problem {
                ErrorBanner(text: Normalization.problemMessage(problem))
            } else if !normalized.isEmpty && !acceptable {
                ErrorBanner(text: "Ce texte ne partira pas sur le panneau.")
            }

            Toggle("Urgent, jaune avec équerres", isOn: $urgent)
                .font(DS.body)
                .foregroundStyle(DS.text)
                .tint(DS.amber)
                .padding(.horizontal, DS.spaceS)

            Button {
                Haptics.send()
                ble.send(.text(normalized, urgent: urgent, smiley: nil))
                store.addCustom(normalizedText: normalized,
                                            urgent: urgent, smiley: nil)
            } label: {
                Label("Envoyer au panneau", systemImage: "paperplane.fill")
                    .font(DS.buttonPhrase)
                    .foregroundStyle(.black)
                    .frame(maxWidth: .infinity)
                    .frame(height: DS.minTarget)
                    .background(canSend ? DS.amber : DS.surfaceHigh)
                    .clipShape(RoundedRectangle(cornerRadius: DS.buttonRadius, style: .continuous))
            }
            .disabled(!canSend)

            if !store.customMessages.isEmpty {
                SectionTitle(text: "Tes textes récents")
                ForEach(store.customMessages) { p in
                    HStack(spacing: DS.spaceM) {
                        Button {
                            freeText = p.normalizedText
                            urgent = p.urgent
                        } label: {
                            VStack(alignment: .leading, spacing: DS.spaceXS) {
                                Text(p.normalizedText)
                                    .font(DS.buttonPhrase)
                                    .foregroundStyle(p.urgent ? DS.warningYellow : DS.text)
                                Text("\(p.count)×\(p.urgent ? " · urgent" : "")")
                                    .font(DS.caption)
                                    .foregroundStyle(DS.secondaryText)
                            }
                            .frame(maxWidth: .infinity, alignment: .leading)
                            .contentShape(Rectangle())
                        }
                        .buttonStyle(.plain)
                        Button {
                            store.deleteCustom(p)
                        } label: {
                            Image(systemName: "trash")
                                .foregroundStyle(DS.secondaryText)
                                .frame(width: DS.minTarget, height: DS.minTarget)
                        }
                        .accessibilityLabel("Supprimer ce texte")
                    }
                    .padding(.horizontal, DS.spaceM)
                    .frame(minHeight: DS.messageButtonHeight)
                    .card()
                }
            }
        }
    }

    private var canSend: Bool {
        !normalized.isEmpty && problem == nil && acceptable
    }
}
