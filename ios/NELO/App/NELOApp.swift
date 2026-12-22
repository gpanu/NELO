// NELOApp.swift — app entry point.

import SwiftUI

@main
struct NELOApp: App {
    @StateObject private var ble = PanelBLE()
    @StateObject private var store = Store()

    var body: some Scene {
        WindowGroup {
            RootView()
                .environmentObject(ble)
                .environmentObject(store)
                .preferredColorScheme(.dark)
        }
    }
}

struct RootView: View {
    @EnvironmentObject var ble: PanelBLE

    var body: some View {
        VStack(spacing: 0) {
            TabView {
            HomeView()
                .tabItem { Label("Accueil", systemImage: "house.fill") }
            MessagesView()
                .tabItem { Label("Messages", systemImage: "text.bubble.fill") }
            VoiceTextView()
                .tabItem { Label("Voix", systemImage: "mic.fill") }
            SmileysView()
                .tabItem { Label("Smileys", systemImage: "face.smiling.fill") }
            SettingsView()
                .tabItem { Label("Réglages", systemImage: "gearshape.fill") }
            }
            // Permanent STOP dock, same position, all tabs,
            // never hidden behind a scroll view.
            VStack(spacing: DS.spaceS) {
                if let error = ble.lastError {
                    ErrorBanner(text: error)
                }
                StopButton { ble.send(.stop) }
            }
            .padding(.horizontal, DS.margin)
            .padding(.vertical, DS.spaceS)
            .background(DS.background)
        }
        .tint(DS.amber)
    }
}
