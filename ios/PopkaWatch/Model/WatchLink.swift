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
  private var voiceChar: CBCharacteristic?
  private var textChar: CBCharacteristic?
  private var voice: VoiceSession?
  private var textMsgs: [Data] = []    // messages to the watch's text characteristic, in order
  private var textPieces: [Data] = []  // the one going now, in pieces
  private var pieces = Assembler()
  private var outbox: [Data] = []
  private var started: Date?
  private var stepsAt: [String] = []  // this exchange's steps, ms after the connection (the voice log)
  private func step(_ s: String) {
    if let t = started { stepsAt.append("\(s) \(Int(Date().timeIntervalSince(t) * 1000))") }
  }
  private var rssiNow: Int?  // this exchange's signal (the visits log)
  private var pairing = false
  private var wantScan = false
  private var pairLimit: Task<Void, Never>?  // pairing: iOS itself never gives a connection up
  // The paired watch is unknown to this phone's Bluetooth (the app came with a backup from another iPhone: each phone
  // has its own number for the same watch): watches nearby are asked, the one paired with this app's phone number is ours
  private var relinking = false
  private var strangers: Set<UUID> = []
  private var bgTask: UIBackgroundTaskIdentifier = .invalid
  private var safety: Task<Void, Never>?

  private let restoreID: String  // iOS hands a link back by it: each link of an app its own
  init(model: AppModel, restoreID: String = "PopkaWatch.central") {
    self.model = model
    self.restoreID = restoreID
    super.init()
    if model.pairedID != nil { start() }  // (at launch: also how iOS hands back a link it kept while the app was gone)
  }

  // Bluetooth on (iOS asks the user once, here)
  func start() {
    guard central == nil else { return }
    central = CBCentralManager(delegate: self, queue: nil, options: [
      CBCentralManagerOptionRestoreIdentifierKey: restoreID,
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
    lookForOurs()  // (it shares the scan)
  }

  func pair(_ id: UUID) {
    guard let c = central, c.state == .poweredOn, !pairing, let p = found[id] else { return }
    stopSearch()
    pairing = true
    watch = p
    p.delegate = self
    model.pairNote = nil
    model.pairingWith = id
    model.link = .connecting
    c.connect(p)
    limit(p) { [weak self] in
      self?.cancelPairing()
      self?.model.pairNote = Words.now.noAnswer
    }
  }

  // Cancel while pairing (the button, the time limit, the screen gone): back to looking for watches
  func cancelPairing() {
    guard pairing else { return }
    let p = watch
    endPairing()
    finish()
    watch = nil
    if let c = central, let p { c.cancelPeripheralConnection(p) }
    model.link = .idle
    search()
  }

  private func endPairing() {
    pairing = false
    model.pairingWith = nil
    pairLimit?.cancel()
  }

  // A watch advertises for 5 s at a time: no link in 20 s — it has gone to sleep
  private func limit(_ p: CBPeripheral, _ over: @escaping @MainActor () -> Void) {
    pairLimit?.cancel()
    pairLimit = Task {
      try? await Task.sleep(for: .seconds(20))
      guard !Task.isCancelled, p.state != .connected else { return }
      over()
    }
  }

  func forget() {
    if let c = central, let p = watch { c.cancelPeripheralConnection(p) }
    watch = nil
    endPairing()
    stopRelinking()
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
    if relinking && watch != nil { return }  // (a watch is being asked)
    if watch?.identifier != id { watch = c.retrievePeripherals(withIdentifiers: [id]).first }
    guard let p = watch else {
      relinking = true
      model.link = .waiting
      lookForOurs()
      return
    }
    stopRelinking()
    p.delegate = self
    // (connected with no exchange of ours: iOS kept the link while the app was gone — no didConnect comes for it)
    if p.state == .connected && started == nil { begin(p) } else if p.state == .disconnected { c.connect(p) }
    if model.link != .exchanging { model.link = .waiting }
  }

  private func lookForOurs() {
    guard relinking, watch == nil, let c = central, c.state == .poweredOn, !c.isScanning else { return }
    c.scanForPeripherals(withServices: [Link.service])
  }

  private func stopRelinking() {
    guard relinking else { return }
    relinking = false
    strangers = []
    pairLimit?.cancel()
    if !wantScan, central?.isScanning == true { central?.stopScan() }
  }

  // Ask a watch nearby whose it is (got: its report tells)
  private func ask(_ p: CBPeripheral) {
    guard relinking, watch == nil, !strangers.contains(p.identifier), let c = central else { return }
    watch = p
    p.delegate = self
    c.stopScan()
    c.connect(p)
    limit(p) { [weak self] in self?.askNext(p) }
  }

  private func askNext(_ p: CBPeripheral) {
    guard relinking, watch === p else { return }
    finish()
    watch = nil
    if p.state != .disconnected { central?.cancelPeripheralConnection(p) }
    lookForOurs()
  }

  // The exchange is over: the watch hung up, or Bluetooth went off (iOS then reports no disconnection)
  private func finish() {
    safety?.cancel()
    voice?.cancel()
    voice = nil
    if let s = started, model.lastSeen.map({ $0 >= s }) == true {
      model.exchanged(seconds: Date().timeIntervalSince(s), rssi: rssiNow)
    }
    started = nil
    endBackground()
  }

  private func begin(_ p: CBPeripheral) {
    started = Date()
    stepsAt = []
    rssiNow = nil
    pieces = Assembler()
    outbox = []
    reportChar = nil
    answerChar = nil
    voiceChar = nil
    textChar = nil
    voice?.cancel()
    voice = nil
    textMsgs = []
    textPieces = []
    model.link = .exchanging
    if bgTask == .invalid {
      bgTask = UIApplication.shared.beginBackgroundTask(withName: "watch exchange") { [weak self] in self?.endBackground() }
    }
    keepAlive(p)
    p.discoverServices([Link.service])
    p.readRSSI()
  }

  // (an exchange takes 1–2 s; the watch hangs up itself — this is in case it doesn't; a voice session moves it on. A voice
  // visit's link stands while the Agent is on the watch's screen — voice.h: half an hour from its last sign — its reports by time come every 15 min)
  private func keepAlive(_ p: CBPeripheral) {
    safety?.cancel()
    var standing = voiceChar != nil
    let wait: Duration = standing ? .seconds(1800) : .seconds(25)
    safety = Task { [weak self] in
      try? await Task.sleep(for: wait)
      guard !Task.isCancelled, let self, let c = self.central, p.state != .disconnected else { return }
      c.cancelPeripheralConnection(p)
    }
  }

  private func startVoice(_ p: CBPeripheral) {
    voice?.cancel()
    voice = VoiceSession { [weak self, weak p] d in
      guard let self, let p, p.state == .connected else { return }
      self.sendText(d, to: p)
    }
  }

  // The Agent's words to the watch: a newer question replaces one still waiting (only the latest guess matters)
  private func sendText(_ d: Data, to p: CBPeripheral) {
    if d.first == UInt8(ascii: "Q") { textMsgs.removeAll { $0.first == UInt8(ascii: "Q") } }
    textMsgs.append(d)
    nextText(p)
  }

  private func nextText(_ p: CBPeripheral) {
    guard let ch = textChar else { return }
    if textPieces.isEmpty {
      guard !textMsgs.isEmpty else { return }
      textPieces = Pieces.split(textMsgs.removeFirst(), size: p.maximumWriteValueLength(for: .withoutResponse))
    }
    // (without a response: a write waiting for one stalls the link when the watch's buffers are full of its voice)
    while !textPieces.isEmpty && p.canSendWriteWithoutResponse {
      p.writeValue(textPieces.removeFirst(), for: ch, type: .withoutResponse)
      if textPieces.isEmpty, !textMsgs.isEmpty {
        textPieces = Pieces.split(textMsgs.removeFirst(), size: p.maximumWriteValueLength(for: .withoutResponse))
      }
    }
  }


  private func endBackground() {
    if bgTask != .invalid { UIApplication.shared.endBackgroundTask(bgTask) }
    bgTask = .invalid
  }

  private func got(_ bytes: [UInt8], from p: CBPeripheral) {
    guard let r = try? WatchReport.parse(bytes) else { return }
    if relinking {
      guard watch === p else { return }
      guard r.linkState == 1, r.linkPhone == Link.phoneID else {  // (not ours: left alone from now on)
        strangers.insert(p.identifier)
        askNext(p)
        return
      }
      // (an app with two watches: both keep this phone's id — the board tells which one is this link's)
      if let mine = model.report?.board, let its = r.board, mine != its {
        strangers.insert(p.identifier)
        askNext(p)
        return
      }
      model.pairedID = p.identifier  // ours, under this phone's number for it: everything known about it stays
      stopRelinking()
    }
    keepAlive(p)
    if r.linkState == 3 {  // Unpair on the watch: it says goodbye — forgotten here too
      if pairing || model.pairedID == p.identifier {
        forget()
        model.pairNote = Words.now.unpaired
      }
      return
    }
    if r.othersWatch {  // paired with another phone: it would not take this one's answers
      let mine = model.pairedID == p.identifier
      endPairing()
      central?.cancelPeripheralConnection(p)
      if mine { forget() } else { watch = nil; model.link = .idle; search() }
      model.pairNote = Words.now.othersWatch
      return
    }
    if pairing {
      endPairing()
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
      if c.state != .poweredOn {  // (off or being reset: every peripheral of before is void, its links gone without a word)
        if pairing { endPairing(); wantScan = true }
        finish()
        watch = nil
        found = [:]
        model.nearby = []
      }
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
      ask(p)  // (only when the paired watch is unknown here)
      guard wantScan else { return }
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
    MainActor.assumeIsolated {
      guard pairing || relinking || p.identifier == model.pairedID, watch?.identifier == p.identifier else {
        c.cancelPeripheralConnection(p)  // (cancelled while it was connecting)
        return
      }
      pairLimit?.cancel()
      begin(p)
    }
  }

  nonisolated func centralManager(_ c: CBCentralManager, didFailToConnect p: CBPeripheral, error: Error?) {
    MainActor.assumeIsolated {
      if pairing {
        if watch?.identifier == p.identifier { cancelPairing() }
      } else if relinking { askNext(p) } else { waitForWatch() }
    }
  }

  nonisolated func centralManager(_ c: CBCentralManager, didDisconnectPeripheral p: CBPeripheral, error: Error?) {
    MainActor.assumeIsolated {
      guard watch == nil || watch?.identifier == p.identifier else { return }  // (one let go before; another is on its way)
      let was = started != nil
      finish()
      if pairing && was { cancelPairing() }  // (it hung up before telling who it is: look again)
      if relinking { askNext(p) }
      if model.pairedID == p.identifier { model.link = .waiting; waitForWatch() }
    }
  }
}

extension WatchLink: CBPeripheralDelegate {
  nonisolated func peripheral(_ p: CBPeripheral, didDiscoverServices error: Error?) {
    MainActor.assumeIsolated {
      step("services")
      guard let s = p.services?.first(where: { $0.uuid == Link.service }) else { return }
      var chars = [Link.report, Link.answer, Link.voice, Link.text]
      p.discoverCharacteristics(chars, for: s)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didDiscoverCharacteristicsFor s: CBService, error: Error?) {
    MainActor.assumeIsolated {
      step("characteristics")
      reportChar = s.characteristics?.first { $0.uuid == Link.report }
      answerChar = s.characteristics?.first { $0.uuid == Link.answer }
      voiceChar = s.characteristics?.first { $0.uuid == Link.voice }
      textChar = s.characteristics?.first { $0.uuid == Link.text }
      if let v = voiceChar {  // (a voice visit: its voice subscribed first — a finger may be on the watch already)
        keepAlive(p)
        p.setNotifyValue(true, for: v)
      }
      if let r = reportChar { p.setNotifyValue(true, for: r) }  // (the subscription is the watch's cue to report)
      writeNext(p)  // (a link iOS kept: the report may have come before its characteristics)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didUpdateValueFor ch: CBCharacteristic, error: Error?) {
    MainActor.assumeIsolated {
      if ch.uuid == Link.voice, let v = ch.value {
        let b = [UInt8](v)
        switch b.first {
        case UInt8(ascii: "P"):  // (a finger pressed: Soniox opened now — the voice comes ~0.35 s later, if it holds)
          if voice == nil || voice?.began == true || voice?.closed == true { startVoice(p) }
          voice?.note("pressed" + (stepsAt.isEmpty ? "" : " (connected: " + stepsAt.joined(separator: ", ") + " ms)"))
          stepsAt = []
          voice?.prepare()
        case UInt8(ascii: "C"):  // (a tap after all, or the Agent left: nothing more)
          voice?.cancel("dropped by the watch")
          voice = nil
        case UInt8(ascii: "S"):
          if voice == nil || voice?.began == true || voice?.closed == true { startVoice(p) }
          voice?.packet(b)
        default:
          voice?.packet(b)
        }
        keepAlive(p)
        return
      }
      guard ch.uuid == Link.report, let v = ch.value, let whole = pieces.add(v) else { return }
      got(whole, from: p)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didWriteValueFor ch: CBCharacteristic, error: Error?) {
    MainActor.assumeIsolated {
      if ch.uuid == Link.text { nextText(p) } else { writeNext(p) }
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didUpdateNotificationStateFor ch: CBCharacteristic, error: Error?) {
    MainActor.assumeIsolated {
      step(ch.uuid == Link.voice ? "voice subscribed" : "report subscribed")
      if ch.uuid == Link.report { voice?.note("subscribed: " + stepsAt.joined(separator: ", ") + " ms") }
    }
  }

  nonisolated func peripheralIsReady(toSendWriteWithoutResponse p: CBPeripheral) {
    MainActor.assumeIsolated {
      nextText(p)
    }
  }

  nonisolated func peripheral(_ p: CBPeripheral, didReadRSSI rssi: NSNumber, error: Error?) {
    MainActor.assumeIsolated {
      if error == nil { model.rssi = rssi.intValue; rssiNow = rssi.intValue }
    }
  }
}
