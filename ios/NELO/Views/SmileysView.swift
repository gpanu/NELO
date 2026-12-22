// SmileysView.swift — big 2D/3D smiley buttons, STOP.

import SwiftUI

struct SmileysView: View {
    @EnvironmentObject var ble: PanelBLE
    @State private var is3D = false

    private var displayed: [PanelSmiley] {
        is3D ? Smileys.is3D : Smileys.twoD
    }

    var body: some View {
        ScrollView {
            VStack(spacing: DS.spaceL) {
                HStack {
                    Text("Smileys")
                        .font(DS.screenTitle)
                        .foregroundStyle(DS.text)
                    Spacer()
                    ConnectionBadge(state: ble.connection)
                }
                Picker("Style", selection: $is3D) {
                    Text("2D").tag(false)
                    Text("3D").tag(true)
                }
                .pickerStyle(.segmented)
                .accessibilityLabel("Style de smiley, 2D ou 3D")

                LazyVGrid(columns: [GridItem(.flexible(), spacing: DS.spaceM),
                                    GridItem(.flexible(), spacing: DS.spaceM)],
                          spacing: DS.spaceM) {
                    ForEach(displayed) { s in
                        Button {
                            Haptics.send()
                            ble.send(.smiley(s.index))
                        } label: {
                            VStack(spacing: DS.spaceS) {
                                SmileyView(smiley: s, size: 72)
                                Text(s.name)
                                    .font(DS.caption)
                                    .foregroundStyle(DS.secondaryText)
                            }
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, DS.spaceL)
                            .card()
                        }
                        .buttonStyle(.plain)
                        .accessibilityLabel("Afficher le smiley \(s.name) \(s.is3D ? "3D" : "2D")")
                    }
                }
                StopButton { ble.send(.stop) }
            }
            .padding(DS.margin)
        }
        .background(DS.background)
    }
}
