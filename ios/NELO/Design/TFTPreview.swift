// TFTPreview.swift — faithful panel v4 preview, free scale.
// Firmware grid: margin 6/160, bar 56x4 at y=106/128,
// optical center y=52/128, black/white/yellow/amber palette,
// amber corner brackets for level 2 alerts.

import SwiftUI

struct TFTPreview: View {
    let lines: [String]
    let level: Int          // 0 normal, 1 reminder, 2 alert
    let tier: Int          // 0=22pt ... 3=12pt firmware
    var dimmed: Bool = false

    var body: some View {
        GeometryReader { geo in
            let scale = geo.size.width / 160
            ZStack {
                Color.black
                // Text centered on the optical center y=52.
                VStack(spacing: lineSpacing * scale) {
                    ForEach(Array(lines.enumerated()), id: \.offset) { _, line in
                        Text(line)
                            .font(.system(size: fontSize * scale,
                                          weight: .heavy, design: .rounded))
                            .foregroundStyle(textColor)
                            .lineLimit(1)
                            .minimumScaleFactor(0.5)
                    }
                }
                .frame(width: 148 * scale)
                .position(x: geo.size.width / 2, y: 52 * scale)
                // Accent bar always in the same place,
                // absent on level 2 alerts (corner brackets).
                if level < 2 {
                    RoundedRectangle(cornerRadius: 2 * scale)
                        .fill(DS.amber)
                        .frame(width: 56 * scale,
                               height: (level == 1 ? 6 : 4) * scale)
                        .position(x: geo.size.width / 2, y: 106 * scale)
                } else {
                    cornerBrackets(scale: scale, size: geo.size)
                }
            }
            .opacity(dimmed ? 0.55 : 1)
        }
        .aspectRatio(160.0 / 128.0, contentMode: .fit)
        .clipShape(RoundedRectangle(cornerRadius: DS.cardRadius, style: .continuous))
        .overlay(
            RoundedRectangle(cornerRadius: DS.cardRadius, style: .continuous)
                .stroke(DS.border, lineWidth: 1)
        )
        .accessibilityElement(children: .ignore)
        .accessibilityLabel("Aperçu panneau : \(lines.joined(separator: " "))")
    }

    private var fontSize: CGFloat {
        [30, 25, 21, 17][min(max(tier, 0), 3)]  // firmware capitals
    }
    private var lineSpacing: CGFloat {
        [7, 5, 4, 3][min(max(tier, 0), 3)]
    }
    private var textColor: Color {
        level == 0 ? .white : DS.warningYellow
    }

    private func cornerBrackets(scale: CGFloat, size: CGSize) -> some View {
        let arm = 18 * scale, ep = 3 * scale, inset = 3 * scale
        return ZStack {
            ForEach(0..<4, id: \.self) { corner in
                let x = (corner % 2 == 0) ? inset : size.width - inset - arm
                let y = (corner < 2) ? inset : size.height - inset - ep
                let yV = (corner < 2) ? inset : size.height - inset - arm
                Rectangle().fill(DS.amber)
                    .frame(width: arm, height: ep)
                    .position(x: x + arm / 2, y: y + ep / 2)
                Rectangle().fill(DS.amber)
                    .frame(width: ep, height: arm)
                    .position(x: (corner % 2 == 0 ? inset : size.width - inset - ep) + ep / 2,
                              y: yV + arm / 2)
            }
        }
    }
}

extension TFTPreview {
    init(message: PanelMessage) {
        self.init(lines: message.lines, level: message.level,
                  tier: message.tier)
    }
    init(normalizedText: String, urgent: Bool) {
        let lines = Normalization.compose(normalizedText)
        self.init(lines: lines, level: urgent ? 2 : 0,
                  tier: Normalization.estimatedTier(lines: lines))
    }
}
