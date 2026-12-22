// Transcription.swift — on-device dictation, fr-CA.
// Nothing leaves the phone. The result then goes to
// Similarity; no automatic sending of free text.

import Foundation
import Speech
import AVFoundation
import Combine

@MainActor
final class Transcription: ObservableObject {
    @Published private(set) var isRunning = false
    @Published private(set) var partialText = ""
    @Published private(set) var finalText: String?
    @Published private(set) var error: String?

    private let recognizer = SFSpeechRecognizer(locale: Locale(identifier: "fr-CA"))
    private var request: SFSpeechAudioBufferRecognitionRequest?
    private var task: SFSpeechRecognitionTask?
    private let engine = AVAudioEngine()
    private var startInProgress = false

    var isAvailable: Bool { recognizer?.isAvailable ?? false }
    var isOnDevice: Bool { recognizer?.supportsOnDeviceRecognition ?? false }

    func requestPermissions() async -> Bool {
        let speechGranted = await withCheckedContinuation { continuation in
            SFSpeechRecognizer.requestAuthorization { status in
                continuation.resume(returning: status == .authorized)
            }
        }
        guard speechGranted else {
            error = "Reconnaissance vocale refusée. Active-la dans Réglages, Confidentialité."
            return false
        }
        let micro = await withCheckedContinuation { continuation in
            AVAudioSession.sharedInstance().requestRecordPermission { granted in
                continuation.resume(returning: granted)
            }
        }
        if !micro {
            error = "Micro refusé. Active-le dans Réglages, Confidentialité, Microphone."
        }
        return micro
    }

    func start() async {
        guard !isRunning, !startInProgress else { return }
        startInProgress = true
        defer { startInProgress = false }
        error = nil
        partialText = ""
        finalText = nil
        guard await requestPermissions() else { return }
        guard let recognizer, recognizer.isAvailable else {
            error = "Reconnaissance vocale indisponible sur cet iPhone."
            return
        }
        do {
            let session = AVAudioSession.sharedInstance()
            try session.setCategory(.record, mode: .measurement, options: .duckOthers)
            try session.setActive(true, options: .notifyOthersOnDeactivation)

            let request = SFSpeechAudioBufferRecognitionRequest()
            request.shouldReportPartialResults = true
            guard recognizer.supportsOnDeviceRecognition else {
                error = "Reconnaissance sur l'appareil indisponible en fr-CA sur cet iPhone. Voix désactivée plutôt que d'envoyer ta voix dans le nuage."
                return
            }
            request.requiresOnDeviceRecognition = true
            request.contextualStrings = Catalog.messages.map(\.phrase)
            self.request = request

            let input = engine.inputNode
            let format = input.outputFormat(forBus: 0)
            input.installTap(onBus: 0, bufferSize: 1024, format: format) { buffer, _ in
                request.append(buffer)
            }
            engine.prepare()
            try engine.start()
            isRunning = true

            task = recognizer.recognitionTask(with: request) { [weak self] result, error in
                Task { @MainActor in
                    guard let self else { return }
                    if let result {
                        self.partialText = result.bestTranscription.formattedString
                        if result.isFinal {
                            self.finalText = result.bestTranscription.formattedString
                            self.stop()
                        }
                    }
                    if error != nil { self.stop() }
                }
            }
        } catch {
            self.error = "Micro impossible à démarrer : \(error.localizedDescription)"
            stop()
        }
    }

    func stop() {
        guard isRunning || request != nil else { return }
        engine.stop()
        engine.inputNode.removeTap(onBus: 0)
        request?.endAudio()
        task?.cancel()
        request = nil
        task = nil
        isRunning = false
        try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation)
    }
}
