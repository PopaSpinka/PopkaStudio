// WatchLink.swift — Bluetooth: finding the watch the first time, then a pending connection to it that never times out.
// The watch keeps its Bluetooth off and turns it on for an exchange, advertising 5 s (when woken, every 15 minutes worn,
// hourly lying still, on events — AppModel.worn); iOS connects the moment it advertises — and wakes this app for it too
// (the bluetooth-central background mode; after iOS ends the app, state restoration brings it back). The exchange: the
// phone subscribes to the report, the watch notifies it, the phone writes the answer (Proto.swift); the watch
// disconnects and turns Bluetooth off; the phone asks iOS to connect again next time.
import CoreBluetooth
import UIKit

@MainActor
final class WatchLink: NSObject {
  private let model: AppModel
  private var central: CBCentralManager?
  private var watch: CBPeripheral?     // the paired watch (or the one being paired)
  private var found: [UUID: CBPeripheral] = [:]
  private var reportChar: CBCharacteristic?
  private var answerChar: CBCharacteristic?
  private var pieces = Assembler()
  private var outbox: [Data] = []
  private var started: Date?
  private var rssiNow: Int?  // this exchange's signal (the visits log)
  private var pairing = false
  private var wantScan = false
  private var bgTask: UIBackgroundTaskIdentifier = .invalid
  private var safety: Task<Void, Never>?

  init(model: AppModel) {
    self.model = model
    super.init()
    if model.pairedID != nil { start() }  // (at launch: also how iOS hands back a link it kept while the app was gone)
  }

  // Bluetooth on (iOS asks the user once, here)
  func start() {
    guard central == nil else { return }
    central = CBCentralManager(delegate: self, queue: nil, options: [
      CBCentralManagerOptionRestoreIdentifierKey: "PopkaWatch.central",
      CBCentralManagerOptionShowPowerAlertKey: false,
    ])
  }

  func search() {
    wantScan = true
    start()
    scanIfReady()
  }

  func stopSearch() {
    wantScan = false
    if central?.isScanning == true { central?.stopScan() }
    if model.link == .searching { model.link = .idle }
  }

  func pair(_ id: UUID) {
    guard let c = central, let p = found[id] else { return }
    stopSearch()
    pairing = true
    watch = p
    p.delegate = self
    model.link = .connecting
    c.connect(p)
  }

  func forget() {
    if let c = central, let p = watch { c.cancelPeripheralConnection(p) }
    watch = nil
    pairing = false
    model.forget()
    model.link = .idle
  }

  private func scanIfReady() {
    guard wantScan, let c = central, c.state == .poweredOn, !c.isScanning else { return }
    model.nearby = []
    model.link = .searching
    c.scanForPeripherals(withServices: [Link.service], options: [CBCentralManagerScanOptionAllowDuplicatesKey: true])
  }

  // The paired watch: a connection request that waits as long as it takes
  private func waitForWatch() {
    guard let c = central, c.state == .poweredOn, let id = model.pairedID else { return }
    if watch?.identifier != id { watch = c.retrievePeripherals(withIdentifiers: [id]).first }
    guard let p = watch else { return }
    p.delegate = self
    if p.state == .disconnected { c.connect(p) }
    if model.link != .exchanging { model.link = .waiting }
  }

  private func begin(_ p: CBPeripheral) {
    started = Date()
    rssiNow = nil
    pieces = Assembler()
    outbox = []
    reportChar = nil
    answerChar = nil
    model.link = .exchanging
    if bgTask == .invalid {
      bgTask = UIApplication.shared.beginBackgroundTask(withName: "watch exchange") { [weak self] in self?.endBackground() }
    }
    safety?.cancel()
    safety = Task { [weak self] in  // (an exchange takes 1–2 s; the watch hangs up itself — this is in case it doesn't)
      try? await Task.sleep(for: .seconds(25))
      guard !Task.isCancelled, let self, let c = self.central, p.state != .disconnected else { return }
      c.cancelPeripheralConnection(p)
    }
    p.discoverServices([Link.service])
    p.readRSSI()
  }

  private func endBackground() {
    if bgTask != .invalid { UIApplication.shared.endBackgroundTask(bgTask) }
    bgTask = .invalid
  }

  private func got(_ bytes: [UInt8], from p: CBPeripheral) {
    guard let r = try? WatchReport.parse(bytes) else { return }
    if r.linkState == 3 {  // Unpair on the watch: it says goodbye — forgotten here too
      if pairing || model.pairedID == p.identifier {
        forget()
        model.pairNote = "The watch was unpaired. To link it again: on the watch open Phone and tap Pair."
      }
      return
    }
    if r.othersWatch {  // paired with another phone: it would not take this one's answers
      let mine = model.pairedID == p.identifier
      pairing = false
      central?.cancelPeripheralConnection(p)
      if mine { forget() } else { watch = nil; model.link = .idle; search() }
      model.pairNote = "This watch is paired with another phone. On the watch open Phone, tap Unpair, then Pair."
      return
    }
    if pairing {
      pairing = false
      let name = p.name ?? "PopkaWatch"
      model.paired(p.identifier, name: name)
      model.pairNote = nil
    }
    let (now, follows) = model.received(r)
    send(now, to: p)
    if follows {
      Task { [weak self] in
        guard let self else { return }
        let d = await self.model.answerAfterFetch(for: r)
        if p.state == .connected { self.send(d, to: p) }
      }
    }
  }

  private func send(_ d: Data, to p: CBPeripheral) {
    let idle = outbox.isEmpty  // (else the pieces in the box go first: each write waits for the one before)
    outbox += Pieces.split(d, size: p.maximumWriteValueLength(for: .withoutResponse))
    if idle { writeNext(p) }
  }

  private func writeNext(_ p: CBPeripheral) {
    guard let ch = answerChar, !outbox.isEmpty else { return }
    p.writeValue(outbox.removeFirst(), for: ch, type: .withResponse)
  }
}

extension WatchLink: CBCentralManagerDelegate {
  nonisolated func centralManagerDidUpdateState(_ c: CBCentralManager) {
    MainActor.assumeIsolated {
      switch c.state {
      case .poweredOn:
        if model.pairedID != nil { waitForWatch() } else if model.link != .connecting { model.link = .idle }
        scanIfReady()
      case .unsupported: model.link = .unsupported
      case .unauthorized: model.link = .unauthorized
      case .poweredOff: model.link = .off
      default: model.link = .unknown
      }
    }
  }

  nonisolated func centralManager(_ c: CBCentralManager, willRestoreState dict: [String: Any]) {
    MainActor.assumeIsolated {
      if let ps = dict[CBCentralManagerRestoredStatePeripheralsKey] as? [CBPeripheral],
         let p = ps.first(where: { $0.identifier == model.pairedID }) ?? ps.first {
        watch = p
        p.delegate = self
      }
    }
  }

  nonisolated func centralManager(_ c: CBCentralManager, didDiscover p: CBPeripheral, advertisementData: [String: Any],
                                  rssi: NSNumber) {
    MainActor.assumeIsolated {
      let name = advertisementData[CBAdvertisementDataLocalNameKey] as? String ?? p.name ?? "PopkaWatch"
      let r = rssi.intValue
      guard r < 0 else { return }  // (127 — not measured)
      found[p.identifier] = p
      if let i = model.nearby.firstIndex(where: { $0.id == p.identifier }) {
        model.nearby[i].rssi = (model.nearby[i].rssi * 3 + r) / 4
        model.nearby[i].name = name
      } else {
        model.nearby.append(Nearby(id: p.identifier, name: name, rssi: r))
      }
    }
  }

  nonisolated func centralManager(_ c: CBCentralManager, didConnect p: CBPeripheral) {
    MainActor.assumeIsolated { begin(p) }
  }

  nonisolated func centralManager(_ c: CBCentralManager, didFailToConnect p: CBPeripheral, error: Error?) {
    MainActor.assumeIsolated {
      if pairing { pairing = false; model.link = .idle; search() } else { waitForWatch() }
    }
  }

  nonisolated func centralManager(_ c: CBCentralManager, didDisconnectPeripheral p: CBPeripheral, error: Error?) {
    MainActor.assumeIsolated {
      safety?.cancel()
      if let s = started, model.lastSeen.map({ $0 >= s }) == true {
        model.exchanged(seconds: Date().timeIntervalSince(s), rssi: rssiNow)
      }
      started = nil
      if pairing {  // (it hung up before telling who it is)
        pairing = false
        model.link = .idle
      }
      if model.pairedID == p.identifier { model.link = .waiting; waitForWatch() }
      endBackground()
    }
  }
}

extension WatchLink: CBPeripheralDelegate {
  nonisolated func peripheral(_ p: CBPeripheral, didDiscoverServices error: Error?) {
    MainActor.assumeIsolated {
      guard let s = p.services?.first(where: { $0.uuid == Link.service }) else { return }
      p.discoverCharacteristics([Link.report, Link.answer], for: s)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didDiscoverCharacteristicsFor s: CBService, error: Error?) {
    MainActor.assumeIsolated {
      reportChar = s.characteristics?.first { $0.uuid == Link.report }
      answerChar = s.characteristics?.first { $0.uuid == Link.answer }
      if let r = reportChar { p.setNotifyValue(true, for: r) }  // (the subscription is the watch's cue to report)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didUpdateValueFor ch: CBCharacteristic, error: Error?) {
    MainActor.assumeIsolated {
      guard ch.uuid == Link.report, let v = ch.value, let whole = pieces.add(v) else { return }
      got(whole, from: p)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didWriteValueFor ch: CBCharacteristic, error: Error?) {
    MainActor.assumeIsolated { writeNext(p) }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didReadRSSI rssi: NSNumber, error: Error?) {
    MainActor.assumeIsolated {
      if error == nil { model.rssi = rssi.intValue; rssiNow = rssi.intValue }
    }
  }
}
