// PanelBLE.swift — CoreBluetooth manager for the panel.
// Single owner of the link; views observe the published
// state and send Command values, never raw strings.
// Send queue honoring firmware pacing (120 ms) and
// duplicate suppression (800 ms); STOP always has priority.

import Foundation
import CoreBluetooth
import Combine

@MainActor
final class PanelBLE: NSObject, ObservableObject {
    @Published private(set) var connection: ConnectionState = .searching
    @Published private(set) var panelState: PanelState?
    @Published private(set) var info: String = ""
    @Published private(set) var log: [String] = []
    @Published private(set) var lastError: String?

    private var central: CBCentralManager!
    private var peripheral: CBPeripheral?
    private var cmd: CBCharacteristic?
    private var stateCharacteristic: CBCharacteristic?
    private var infoCharacteristic: CBCharacteristic?

    private var queue: [BLEProtocol.Command] = []
    private var sendInProgress = false
    private var lastSend: Date = .distantPast
    private var lastText: String = ""
    private var lastTextDate: Date = .distantPast
    private var autoReconnect = true
    private var searchTimer: Task<Void, Never>?

    private let peripheralKey = "nelo.peripheral.uuid"

    override init() {
        super.init()
        central = CBCentralManager(
            delegate: self, queue: .main,
            options: [CBCentralManagerOptionRestoreIdentifierKey: "nelo-central"])
    }

    // MARK: - View API

    func send(_ command: BLEProtocol.Command) {
        // Local duplicate suppression: same command < 800 ms, do not
        // even bother the firmware, except STOP/rest.
        let now = Date()
        // Firmware duplicate rule: M/S/T broadcasts only.
        // Repeated N/P/B/A/X/R are intentional gestures.
        let isBroadcast: Bool = {
            switch command { case .message, .smiley, .text: return true
            default: return false }
        }()
        if isBroadcast,
           command.text == lastText,
           now.timeIntervalSince(lastTextDate) * 1000 < Double(BLEProtocol.duplicateMs) {
            logLine("Doublon ignoré : \(command.text)")
            return
        }
        if command == .stop || command == .rest {
            queue.removeAll()          // last intent wins
            queue.insert(command, at: 0)
        } else {
            // Last intent wins: a queued broadcast replaces the
            // previous one, never a stale burst.
            if isBroadcast {
                queue.removeAll { c in
                    switch c { case .message, .smiley, .text: return true
                    default: return false }
                }
            }
            queue.append(command)
        }
        processQueue()
    }

    func requestState() { send(.state) }

    func restartSearch() {
        autoReconnect = true
        startScan()
    }

    func forgetPanel() {
        autoReconnect = false
        if let p = peripheral { central.cancelPeripheralConnection(p) }
        UserDefaults.standard.removeObject(forKey: peripheralKey)
        peripheral = nil
        cmd = nil; stateCharacteristic = nil; infoCharacteristic = nil
        panelState = nil
        info = ""
        connection = .disconnected
        logLine("Panneau oublié côté appli. Pense aussi à K1+K4 5 s sur le panneau.")
    }

    // MARK: - Paced send queue

    private func processQueue() {
        guard !sendInProgress, let command = queue.first else { return }
        guard connection == .connected, let p = peripheral, let c = cmd else {
            // While disconnected: queued commands are dropped cleanly,
            // never replayed in a burst on reconnect.
            // (STOP/rest included: nothing stale is sent late.)
            if connection != .connected {
                let dropped = queue.count
                queue.removeAll()
                if dropped > 0 {
                    lastError = "Panneau non connecté, commande non envoyée."
                    logLine("Non connecté : \(dropped) commande(s) abandonnée(s)")
                }
            }
            return
        }
        sendInProgress = true
        let delay = command.priority ? 0
            : max(0, Double(BLEProtocol.pacingMs) / 1000 - Date().timeIntervalSince(lastSend))
        Task { @MainActor in
            if delay > 0 { try? await Task.sleep(nanoseconds: UInt64(delay * 1_000_000_000)) }
            // The queue may have been cleared by a STOP meanwhile.
            guard self.queue.first == command else {
                self.sendInProgress = false
                self.processQueue()
                return
            }
            self.queue.removeFirst()
            let data = Data(command.text.utf8)
            p.writeValue(data, for: c, type: .withResponse)
            self.lastSend = Date()
            self.lastText = command.text
            self.lastTextDate = Date()
            self.logLine("→ \(command.text)")
            self.sendInProgress = false
            self.processQueue()
        }
    }

    // MARK: - Scan / connect

    private func startScan() {
        guard central.state == .poweredOn else { return }
        // First try to find the already-paired panel.
        if let uuidText = UserDefaults.standard.string(forKey: peripheralKey),
           let uuid = UUID(uuidString: uuidText) {
            let known = central.retrievePeripherals(withIdentifiers: [uuid])
            if let p = known.first {
                connect(p)
                return
            }
        }
        connection = .searching
        central.scanForPeripherals(
            withServices: [CBUUID(string: BLEProtocol.serviceUUID)],
            options: [CBCentralManagerScanOptionAllowDuplicatesKey: false])
        searchTimer?.cancel()
        searchTimer = Task { @MainActor in
            try? await Task.sleep(nanoseconds: 20_000_000_000)
            if self.connection == .searching {
                self.connection = .disconnected
                self.logLine("Panneau introuvable après 20 s. Fenêtre d'appairage ouverte ? K1+K4 2 s.")
            }
        }
    }

    private func connect(_ p: CBPeripheral) {
        central.stopScan()
        searchTimer?.cancel()
        peripheral = p
        p.delegate = self
        connection = .connecting
        central.connect(p, options: nil)
    }

    private func logLine(_ line: String) {
        let f = DateFormatter()
        f.dateFormat = "HH:mm:ss"
        log.append("\(f.string(from: Date()))  \(line)")
        if log.count > 80 { log.removeFirst(log.count - 80) }
    }
}

// MARK: - CBCentralManagerDelegate

extension PanelBLE: CBCentralManagerDelegate {
    nonisolated func centralManagerDidUpdateState(_ central: CBCentralManager) {
        Task { @MainActor in
            switch central.state {
            case .poweredOn:
                self.logLine("Bluetooth prêt")
                if self.autoReconnect { self.startScan() }
            case .poweredOff:
                self.connection = .bluetoothUnavailable("Bluetooth éteint")
            case .unauthorized:
                self.connection = .bluetoothUnavailable("Permission Bluetooth refusée")
            case .unsupported:
                self.connection = .bluetoothUnavailable("Bluetooth LE non supporté")
            default:
                self.connection = .searching
            }
        }
    }

    nonisolated func centralManager(_ central: CBCentralManager,
                                    willRestoreState dict: [String: Any]) {
        // State restoration: iOS relaunches the app on a BLE event;
        // resume with the restored peripheral if there is one.
        if let ps = dict[CBCentralManagerRestoredStatePeripheralsKey] as? [CBPeripheral],
           let p = ps.first {
            Task { @MainActor in
                self.peripheral = p
                p.delegate = self
                if p.state == .connected {
                    p.discoverServices([CBUUID(string: BLEProtocol.serviceUUID)])
                } else if self.autoReconnect {
                    self.connect(p)
                }
            }
        }
    }

    nonisolated func centralManager(_ central: CBCentralManager,
                                    didDiscover peripheral: CBPeripheral,
                                    advertisementData: [String: Any],
                                    rssi RSSI: NSNumber) {
        Task { @MainActor in
            self.logLine("Trouvé : \(peripheral.name ?? BLEProtocol.deviceName)")
            self.connect(peripheral)
        }
    }

    nonisolated func centralManager(_ central: CBCentralManager,
                                    didConnect peripheral: CBPeripheral) {
        Task { @MainActor in
            self.logLine("Connecté, découverte des services")
            // Pairing is triggered by the first encrypted read/write;
            // the code will appear on the TFT.
            self.connection = .pairing
            peripheral.discoverServices([CBUUID(string: BLEProtocol.serviceUUID)])
        }
    }

    nonisolated func centralManager(_ central: CBCentralManager,
                                    didFailToConnect peripheral: CBPeripheral,
                                    error: Error?) {
        Task { @MainActor in
            self.connection = .disconnected
            self.logLine("Échec connexion : \(error?.localizedDescription ?? "?")")
            if self.autoReconnect { self.startScan() }
        }
    }

    nonisolated func centralManager(_ central: CBCentralManager,
                                    didDisconnectPeripheral peripheral: CBPeripheral,
                                    error: Error?) {
        Task { @MainActor in
            self.cmd = nil; self.stateCharacteristic = nil; self.infoCharacteristic = nil
            self.panelState = nil
            self.queue.removeAll()
            self.connection = .disconnected
            self.logLine("Déconnecté\(error.map { " : \($0.localizedDescription)" } ?? "")")
            if self.autoReconnect {
                // Automatic reconnect without a code if already paired.
                try? await Task.sleep(nanoseconds: 1_500_000_000)
                self.startScan()
            }
        }
    }
}

// MARK: - CBPeripheralDelegate

extension PanelBLE: CBPeripheralDelegate {
    nonisolated func peripheral(_ peripheral: CBPeripheral,
                                didDiscoverServices error: Error?) {
        guard let service = peripheral.services?.first(where: {
            $0.uuid == CBUUID(string: BLEProtocol.serviceUUID)
        }) else { return }
        peripheral.discoverCharacteristics(
            [CBUUID(string: BLEProtocol.cmdUUID),
             CBUUID(string: BLEProtocol.stateUUID),
             CBUUID(string: BLEProtocol.infoUUID)],
            for: service)
    }

    nonisolated func peripheral(_ peripheral: CBPeripheral,
                                didDiscoverCharacteristicsFor service: CBService,
                                error: Error?) {
        Task { @MainActor in
            for c in service.characteristics ?? [] {
                switch c.uuid.uuidString.uppercased() {
                case BLEProtocol.cmdUUID: self.cmd = c
                case BLEProtocol.stateUUID:
                    self.stateCharacteristic = c
                    peripheral.setNotifyValue(true, for: c)
                    peripheral.readValue(for: c)   // triggers pairing if required
                case BLEProtocol.infoUUID:
                    self.infoCharacteristic = c
                    peripheral.readValue(for: c)
                default: break
                }
            }
            if self.cmd != nil && self.stateCharacteristic != nil && self.infoCharacteristic != nil {
                UserDefaults.standard.set(peripheral.identifier.uuidString,
                                          forKey: self.peripheralKey)
                self.connection = .connected
                self.logLine("Prêt. Si un code s'affiche sur le panneau, saisis-le ici.")
                self.requestState()
            }
        }
    }

    nonisolated func peripheral(_ peripheral: CBPeripheral,
                                didUpdateValueFor characteristic: CBCharacteristic,
                                error: Error?) {
        guard let data = characteristic.value,
              let text = String(data: data, encoding: .utf8) else { return }
        let uuid = characteristic.uuid.uuidString.uppercased()
        Task { @MainActor in
            if uuid == BLEProtocol.infoUUID {
                self.info = text
                self.logLine("INFO \(text)")
                return
            }
            guard uuid == BLEProtocol.stateUUID else { return }
            // Full key=value detail or short notification.
            if text.contains("etat="), let e = PanelState.parse(text) {
                self.panelState = e
                return
            }
            let reponse = BLEProtocol.Response.parse(text)
            self.logLine("← \(text)")
            switch reponse {
            case .error:
                self.lastError = reponse.errorLabel
            case .event:
                // Buttons, end of broadcast, K4 brightness:
                // re-read the detail to resync the app.
                if let c = self.stateCharacteristic { peripheral.readValue(for: c) }
            case .ok, .duplicate:
                self.lastError = nil
                if let c = self.stateCharacteristic { peripheral.readValue(for: c) }
            case .unknown:
                break
            }
        }
    }

    nonisolated func peripheral(_ peripheral: CBPeripheral,
                                didWriteValueFor characteristic: CBCharacteristic,
                                error: Error?) {
        if let error {
            Task { @MainActor in
                self.lastError = "Écriture refusée : \(error.localizedDescription)"
                self.logLine("Écriture refusée : \(error.localizedDescription)")
            }
        }
    }
}
