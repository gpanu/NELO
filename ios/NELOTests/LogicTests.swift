// LogicTests.swift — pure-logic unit tests.
// Run in macOS CI (simulator).
// Dictation cases mirror the voice spec examples.

import XCTest
@testable import NELO

final class LogicTests: XCTestCase {
    func testNormalization() {
        XCTAssertEqual(Normalization.normalize("désolé ça glisse"), "DESOLE CA GLISSE")
        XCTAssertEqual(Normalization.normalize("c’est chill"), "C'EST CHILL")
        XCTAssertEqual(Normalization.normalize("cœur"), "COEUR")
        XCTAssertEqual(Normalization.normalize("attention, ralentis!"), "ATTENTION RALENTIS!")
    }

    func testValidation() {
        XCTAssertNil(Normalization.validate("DESOLE CA GLISSE"))
        XCTAssertEqual(Normalization.validate(""), .empty)
        XCTAssertNotNil(Normalization.validate("UN DEUX TROIS QUATRE CINQ SIX"))
    }

    func testCatalog() {
        XCTAssertEqual(Catalog.messages.count, 44)
        XCTAssertEqual(Catalog.message(0)?.phrase, "gros merci")
        XCTAssertEqual(Catalog.message(31)?.phrase, "attention ! ralentis !")
        XCTAssertEqual(Catalog.message(43)?.phrase, "regarde la route")
        XCTAssertEqual(Catalog.messages(in: .urgent).count, 13)
    }

    func testDictations() {
        let cases: [(String, Int)] = [
            ("gros merci", 0), ("merci beaucoup", 0), ("vas-y, passe", 2),
            ("beau char", 3), ("désolé", 8), ("tabarnak", 16),
            ("pas pressé", 19), ("ça glisse", 28), ("nid de poule", 29),
            ("ralentis", 31), ("tu as un flat", 32), ("police devant", 33),
            ("quelqu'un traverse", 35), ("ton flasher", 38),
            ("regarde pas ton cell", 39), ("accident devant", 42),
        ]
        for (dictated, expected) in cases {
            XCTAssertEqual(Similarity.rank(dictated: dictated).first?.message.index,
                           expected, "dictée : \(dictated)")
        }
    }

    func testNegationNotAutoSent() {
        let r = Similarity.rank(dictated: "je suis pressé")
        XCTAssertNotEqual(Similarity.autoSendAllowed(r)?.index, 19)
    }

    func testProtocol() {
        XCTAssertEqual(BLEProtocol.Command.message(0).text, "M0")
        XCTAssertEqual(BLEProtocol.Command.text("DESOLE", urgent: true, smiley: 9).text,
                       "TUS9:DESOLE")
        XCTAssertEqual(BLEProtocol.Response.parse("OK DOUBLON"), .duplicate)
        XCTAssertEqual(BLEProtocol.Response.parse("ERR INDEX"), .error("INDEX"))
        let e = PanelState.parse(
            "v=1;cat=44;etat=DIFFUSION;attenue=0;msg=-2;etape=TEXTE;lumin=2;ble=1;texte=DESOLE CA GLISSE;lignes=DESOLE|CA|GLISSE;palier=0")
        XCTAssertEqual(e?.message, -2)
        XCTAssertEqual(e?.lines, ["DESOLE", "CA", "GLISSE"])
        XCTAssertEqual(e?.brightness, 2)
    }

    func testDeviceNameAndCommands() {
        XCTAssertEqual(BLEProtocol.deviceName, "NELO")
        XCTAssertEqual(BLEProtocol.Command.smiley(19).text, "S19")
        XCTAssertEqual(BLEProtocol.Command.text("MERCI", urgent: false, smiley: nil).text, "T:MERCI")
        XCTAssertEqual(BLEProtocol.Command.text("MERCI", urgent: false, smiley: 6).text, "TS6:MERCI")
        XCTAssertEqual(BLEProtocol.Command.text("GLACE", urgent: true, smiley: nil).text, "TU:GLACE")
        XCTAssertEqual(BLEProtocol.Command.brightness(2).text, "L2")
        XCTAssertEqual(BLEProtocol.Command.stop.text, "X")
        XCTAssertEqual(BLEProtocol.Command.home.text, "A")
        XCTAssertEqual(BLEProtocol.Command.rest.text, "R")
        XCTAssertEqual(BLEProtocol.Command.next.text, "N")
        XCTAssertEqual(BLEProtocol.Command.previous.text, "P")
        XCTAssertEqual(BLEProtocol.Command.block(5).text, "B5")
        XCTAssertEqual(BLEProtocol.Command.state.text, "?")
    }

    func testBlockRanges() {
        XCTAssertEqual(Catalog.messages(in: .politeness).map(\.index), Array(0...6))
        XCTAssertEqual(Catalog.messages(in: .excuses).map(\.index), Array(7...10))
        XCTAssertEqual(Catalog.messages(in: .humor).map(\.index), Array(11...18))
        XCTAssertEqual(Catalog.messages(in: .patience).map(\.index), Array(19...27))
        XCTAssertEqual(Catalog.messages(in: .winter).map(\.index), Array(28...30))
        XCTAssertEqual(Catalog.messages(in: .urgent).map(\.index), Array(31...43))
    }

    func testContentGuardrail() {
        XCTAssertTrue(ContentGuardrail.acceptable("TABARNAK"))
        XCTAssertFalse(ContentGuardrail.acceptable("CONNARD"))
    }
}
