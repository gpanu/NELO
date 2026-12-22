// Design.swift — the app's single design system.
// Same discipline as panel v4: grid, restrained palette,
// constant anchors. No screen invents its own metrics.

import SwiftUI
#if canImport(UIKit)
import UIKit
#endif

enum DS {
    // 8 pt grid
    static let margin: CGFloat = 16
    static let spaceXS: CGFloat = 4
    static let spaceS: CGFloat = 8
    static let spaceM: CGFloat = 12
    static let spaceL: CGFloat = 16
    static let spaceXL: CGFloat = 24
    static let cardRadius: CGFloat = 16
    static let buttonRadius: CGFloat = 14
    static let minTarget: CGFloat = 56        // big fingers, in a car
    static let messageButtonHeight: CGFloat = 64
    static let stopHeight: CGFloat = 72

    // Palette: automotive black, white, warning yellow, amber.
    // Red/blue as fixed accents only, never a strobe.
    static let background = Color(red: 0.03, green: 0.04, blue: 0.07)
    static let surface = Color(red: 0.09, green: 0.11, blue: 0.16)
    static let surfaceHigh = Color(red: 0.13, green: 0.16, blue: 0.22)
    static let border = Color.white.opacity(0.10)
    static let text = Color.white
    static let secondaryText = Color.white.opacity(0.62)
    static let amber = Color(red: 1.0, green: 0.62, blue: 0.0)      // panel accent
    static let warningYellow = Color(red: 1.0, green: 0.90, blue: 0.10)
    static let stopRed = Color(red: 0.85, green: 0.16, blue: 0.16)
    static let accentBlue = Color(red: 0.20, green: 0.50, blue: 1.0)
    static let okGreen = Color(red: 0.25, green: 0.85, blue: 0.45)

    // Typography: limited scale, Dynamic Type respected.
    static let screenTitle = Font.title2.weight(.bold)
    static let sectionTitle = Font.headline.weight(.semibold)
    static let body = Font.body
    static let buttonPhrase = Font.body.weight(.semibold)
    static let secondary = Font.subheadline
    static let caption = Font.caption.weight(.semibold)
}

struct CardBackground: ViewModifier {
    func body(content: Content) -> some View {
        content
            .background(DS.surface)
            .clipShape(RoundedRectangle(cornerRadius: DS.cardRadius, style: .continuous))
            .overlay(
                RoundedRectangle(cornerRadius: DS.cardRadius, style: .continuous)
                    .stroke(DS.border, lineWidth: 1)
            )
    }
}

extension View {
    func card() -> some View { modifier(CardBackground()) }
}

/// Centralized haptics, never scattered through views.
enum Haptics {
    static func tap() {
        #if canImport(UIKit)
        UIImpactFeedbackGenerator(style: .light).impactOccurred()
        #endif
    }
    static func send() {
        #if canImport(UIKit)
        UIImpactFeedbackGenerator(style: .medium).impactOccurred()
        #endif
    }
    static func stop() {
        #if canImport(UIKit)
        UINotificationFeedbackGenerator().notificationOccurred(.warning)
        #endif
    }
    static func success() {
        #if canImport(UIKit)
        UINotificationFeedbackGenerator().notificationOccurred(.success)
        #endif
    }
}

/// Connection state badge, same shape everywhere.
struct ConnectionBadge: View {
    let state: ConnectionState

    var body: some View {
        HStack(spacing: DS.spaceS) {
            Circle()
                .fill(color)
                .frame(width: 10, height: 10)
                .overlay(Circle().stroke(color.opacity(0.5), lineWidth: state == .connected ? 0 : 2))
            Text(state.label)
                .font(DS.caption)
                .foregroundStyle(DS.text)
        }
        .padding(.horizontal, DS.spaceM)
        .padding(.vertical, DS.spaceS)
        .background(DS.surfaceHigh)
        .clipShape(Capsule())
        .accessibilityElement(children: .combine)
        .accessibilityLabel("Connexion panneau : \(state.label)")
    }

    private var color: Color {
        switch state {
        case .connected: return DS.amber
        case .searching, .connecting, .pairing: return DS.warningYellow
        case .disconnected, .bluetoothUnavailable: return DS.secondaryText
        }
    }
}
