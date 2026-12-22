// SmileyView.swift — the 20 smileys drawn in SwiftUI,
// simple shapes readable as big buttons. App reinterpretation,
// not the TFT pixels; panel animations remain the ones
// Georges validated in the firmware.

import SwiftUI

struct SmileyView: View {
    let smiley: PanelSmiley
    var size: CGFloat = 56

    var body: some View {
        ZStack {
            Circle()
                .fill(yellow)
                .overlay(Circle().stroke(Color.black.opacity(0.25), lineWidth: 1))
            if smiley.is3D {
                // Subtle fixed 3D highlight.
                Ellipse()
                    .fill(Color.white.opacity(0.45))
                    .frame(width: size * 0.34, height: size * 0.20)
                    .offset(x: -size * 0.16, y: -size * 0.24)
                    .rotationEffect(.degrees(-25))
            }
            face
        }
        .frame(width: size, height: size)
        .accessibilityHidden(true)
    }

    private var yellow: Color { Color(red: 1.0, green: 0.78, blue: 0.10) }
    private var ink: Color { .black }

    @ViewBuilder
    private var face: some View {
        let name = smiley.name
        VStack(spacing: size * 0.06) {
            eyes(name)
            mouth(name)
        }
    }

    @ViewBuilder
    private func eyes(_ name: String) -> some View {
        HStack(spacing: size * 0.22) {
            switch name {
            case "MDR", "PARTY":
                arc(); arc()
            case "CHILL":
                // Sunglasses.
                RoundedRectangle(cornerRadius: size * 0.06)
                    .fill(ink)
                    .frame(width: size * 0.62, height: size * 0.20)
            case "BOSS":
                eye(); wink()
            case "ETOURDI":
                Text("×").font(.system(size: size * 0.30, weight: .bold))
                Text("×").font(.system(size: size * 0.30, weight: .bold))
            case "COEUR":
                Image(systemName: "heart.fill")
                    .foregroundStyle(Color(red: 0.9, green: 0.2, blue: 0.35))
                    .font(.system(size: size * 0.24))
                Image(systemName: "heart.fill")
                    .foregroundStyle(Color(red: 0.9, green: 0.2, blue: 0.35))
                    .font(.system(size: size * 0.24))
            case "ALERTE":
                eye(big: true); eye(big: true)
            case "FRETTE":
                eye(); eye()
            default:
                eye(); eye()
            }
        }
        .foregroundStyle(ink)
        .frame(height: size * 0.26)
    }

    @ViewBuilder
    private func mouth(_ name: String) -> some View {
        switch name {
        case "WOW", "CHOC":
            Ellipse().fill(ink)
                .frame(width: size * 0.20, height: size * 0.28)
        case "MDR", "PARTY":
            halfCircle(isOpen: true)
        case "OUPS":
            halfCircle(isOpen: false)
                .rotationEffect(.degrees(180))
        case "POKER":
            Rectangle().fill(ink)
                .frame(width: size * 0.34, height: size * 0.05)
        case "ALERTE":
            Ellipse().fill(ink)
                .frame(width: size * 0.26, height: size * 0.16)
        case "FRETTE":
            // Chattering teeth.
            HStack(spacing: 1) {
                ForEach(0..<4, id: \.self) { _ in
                    Rectangle().fill(Color.white)
                        .frame(width: size * 0.07, height: size * 0.12)
                        .overlay(Rectangle().stroke(ink, lineWidth: 1))
                }
            }
        default:
            halfCircle(isOpen: false)
        }
    }

    private func eye(big: Bool = false) -> some View {
        Circle().fill(ink)
            .frame(width: size * (big ? 0.16 : 0.11),
                   height: size * (big ? 0.16 : 0.11))
    }
    private func wink() -> some View {
        Capsule().fill(ink)
            .frame(width: size * 0.16, height: size * 0.045)
    }
    private func arc() -> some View {
        Circle().trim(from: 0.05, to: 0.45)
            .stroke(ink, style: StrokeStyle(lineWidth: size * 0.05, lineCap: .round))
            .frame(width: size * 0.20, height: size * 0.20)
            .rotationEffect(.degrees(180))
    }
    private func halfCircle(isOpen: Bool) -> some View {
        Circle().trim(from: 0.02, to: 0.48)
            .stroke(ink, style: StrokeStyle(lineWidth: size * 0.06, lineCap: .round))
            .frame(width: size * 0.42, height: size * 0.42)
            .rotationEffect(.degrees(isOpen ? 8 : 0))
            .frame(height: size * 0.22)
            .clipped()
    }
}
