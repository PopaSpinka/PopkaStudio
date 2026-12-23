// AppModel.swift — everything the screens show and the app keeps between launches: the watch (its last report, when
// it was seen), the cities and their weather, the settings. The Bluetooth side (WatchLink) hands it the watch's
// reports and sends the answers it makes.
import Foundation
import Observation

enum LinkState: Equatable {
  case unknown, unsupported, unauthorized, off  // Bluetooth itself
  case idle, searching, connecting               // no watch yet / looking for one / pairing
  case waiting, exchanging                       // a paired watch: until it shows up / talking to it now
}

// One battery reading: the watch's percent at a visit (the main screen's chart is made of them)
struct BatteryPoint: Codable, Equatable, Identifiable {
  var t: Date
  var pct: Int
  var charging: Bool
  var id: Date { t }
}

// The battery as the main screen tells it: the percent, the run on battery, how fast it goes, what is left
struct BatteryNow {
  var pct: Int?
  var charging = false
  var onUSB = false
  var since: Date?           // on battery since (unplugged at)
  var run: TimeInterval?     // on battery so far, or the last run's length while charging
  var rate: Double?          // %/h
  var left: Double?          // hours left at that rate
  var full: Double?          // hours a full charge lasts at that rate
}

struct Nearby: Identifiable, Equatable {
  let id: UUID
  var name: String
  var rssi: Int
}

@MainActor @Observable
final class AppModel {
  // kept between launches (UserDefaults)
  var onboarded = false { didSet { save() } }
  var demo = false { didSet { save() } }
  var cities: [WatchCity] = [] { didSet { save() } }
  var useLocation = false { didSet { save() } }
  var here: WatchCity? { didSet { save() } }
  var fahrenheit = false { didSet { save() } }  // what the app shows; the watch gets its own units
  var setTime = true { didSet { save() } }
  var report: WatchReport? { didSet { save() } }
  var lastSeen: Date? { didSet { save() } }
  var lastExchange: TimeInterval? { didSet { save() } }
  var weatherSent: Date? { didSet { save() } }
  var pairedID: UUID? { didSet { save() } }
  var watchName = "PopkaWatch" { didSet { save() } }
  // The name shown: the watch's own (it advertises "PopkaWatch") with its model from the report's 'B' block — the 2.06
  // or the round 1.75 / 1.75 G (an older watch sends none: the name as it is)
  var shownName: String {
    guard watchName.hasPrefix("PopkaWatch"), let b = report?.board else { return watchName }
    let model = ["amoled206": "2.06", "amoled175": "1.75", "amoled175g": "1.75 G"][b]
    return model.map { "PopkaWatch \($0)" } ?? watchName
  }
  var weather: [String: CityWeather] = [:] { didSet { save() } }
  var batteryLog: [BatteryPoint] = [] { didSet { save() } }  // the last 4 days of visits
  var dev = DevSettings() { didSet { save() } }  // Settings → Developer: goes to the watch in every answer
  var devText: String? { didSet { save() } }     // the watch's last developer text ('D' blocks) and when it came
  var devAt: Date? { didSet { save() } }
  var visits: [Visit] = [] { didSet { save() } }  // the last 200 visits (Developer; visits.csv keeps all)
  var lowTold: [Int] = [] { didSet { save() } }   // low-battery thresholds already notified (Alerts.swift)
  // live
  var now = Date()  // the minute the screens show (ticks on the minute: PopkaWatchApp)
  var link: LinkState = .unknown
  var pairNote: String?  // why a watch is not this phone's (the first screen says it)
  var nearby: [Nearby] = []
  var pairingWith: UUID?     // Connect was tapped on this one of them
  var rssi: Int?
  var refreshing = false
  var syncing = false
  var weatherFailed = false
  var hint: String?          // a short note at the bottom of the screen, gone in 3 s (HintToast)
  var foreground = false     // the app is in front (the notification permission is asked only then)
  @ObservationIgnored var heard: ((WatchReport) -> Void)?  // each report as it comes (for an app that keeps this model inside)
  @ObservationIgnored private var loading = true
  @ObservationIgnored private var hintTask: Task<Void, Never>?
  @ObservationIgnored private var fetching: Task<Void, Never>?  // the forecast on its way

  static let fresh: TimeInterval = 10 * 60   // the weather is fetched again when older (on the watch's visit)
  static let usable: TimeInterval = 6 * 3600  // … and still sent, when the network fails, up to this age
  // The watch's visits (its firmware): when woken (a tap, raised, picked up) if the last one is older than 3 min; every
  // 15 min in Always On (worn); hourly while it lies dark; and on events — the cable in or out, the battery down to 20 %
  // and 10 %, 10 000 steps. It can't be called between them: its radio is off.
  static let worn: TimeInterval = 15 * 60
  static let still: TimeInterval = 60 * 60
  static let visitsKept = 200

  // the intervals now: the Developer's overrides ("Visit every" for worn, "Also while dark" — the same when dark)
  var visitWorn: TimeInterval { dev.every > 0 ? TimeInterval(dev.every * 60) : Self.worn }
  var visitStill: TimeInterval { dev.whileDark ? visitWorn : Self.still }
  // the watch keeps visiting: seen within its longest interval (and a little)
  func recent(_ now: Date) -> Bool { lastSeen.map { now.timeIntervalSince($0) < visitStill + 10 * 60 } ?? false }

  // (an app with two watches keeps two models: each its own key and its files' own prefix)
  init(key: String = "PopkaWatch.state.v1", files: String = "") {
    self.key = key
    self.files = files
    if let d = UserDefaults.standard.data(forKey: key), let s = try? JSONDecoder().decode(Saved.self, from: d) {
      onboarded = s.onboarded; demo = s.demo; cities = s.cities; useLocation = s.useLocation; here = s.here
      fahrenheit = s.fahrenheit; setTime = s.setTime; report = s.report; lastSeen = s.lastSeen
      lastExchange = s.lastExchange; weatherSent = s.weatherSent; pairedID = s.pairedID; watchName = s.watchName
      weather = s.weather; batteryLog = s.batteryLog ?? []
      dev = s.dev ?? DevSettings(); devText = s.devText; devAt = s.devAt; visits = s.visits ?? []
      lowTold = s.lowTold ?? []
    }
    if demo { demoVisit(at: Date().addingTimeInterval(-120)) }  // (the made-up watch's numbers, fresh each launch)
    loading = false
  }

  // The cities the watch gets, in its order. 8 Dec 2026, the user: "the studio owns the cities for now (a phone option
  // later)" — the list is the watch's (its report: the project's cities), Use my location and the old own list are not
  // used; the app only brings their weather
  var watchCities: [WatchCity] { Array(cities.prefix(Link.maxCities)) }
  var roomForCities: Int { Link.maxCities - watchCities.count }
  func weatherOf(_ c: WatchCity) -> CityWeather? { weather[c.key] }

  // One fetch at a time: who asks meanwhile waits for it (it returned at once, and a watch that came during the app's own
  // fetch got the old weather, or none — Sync Now, then a tap on the watch)
  func refresh() async {
    if let t = fetching { return await t.value }
    let t = Task { await fetch() }
    fetching = t
    await t.value
    if fetching == t { fetching = nil }
  }

  private func fetch() async {
    let list = watchCities
    guard !list.isEmpty else { return }
    refreshing = true
    defer { refreshing = false }
    do {
      let got = try await OpenMeteo.forecast(list)
      for (c, w) in zip(list, got) { weather[c.key] = w }
      weatherFailed = false
    } catch {
      weatherFailed = true
    }
  }

  func refreshIfOld() async {
    if !weatherIsFresh() { await refresh() }
  }

  private func weatherIsFresh() -> Bool {
    watchCities.allSatisfy { weather[$0.key].map { -$0.fetched.timeIntervalSinceNow < Self.fresh } ?? false }
  }

  // ---- the exchange (WatchLink) ----

  // The watch's report: the answer now, and whether a second one follows (the weather is being fetched: the watch
  // waits up to 15 s for it, as it does with the station)
  func received(_ r: WatchReport) -> (Data, Bool) {
    let before = report?.percent
    var kept = r
    kept.dev = nil  // (kept on its own: devText)
    report = kept
    lastSeen = Date()
    if let p = r.percent {
      logBattery(p, charging: r.charging)
      lowBattery(p, before: before, r)
    }
    if let d = r.dev {
      devText = d
      devAt = lastSeen
      DevFiles.addReport(d, at: lastSeen ?? Date(), pct: r.percent, mv: r.millivolts, prefix: files)
    }
    if !r.cities.isEmpty && r.cities != cities { cities = r.cities }  // (the watch's cities — the studio's: they win)
    heard?(r)
    if weatherIsFresh() { return (answer(for: r), false) }
    return (Answer.make(status: .fetching, now: setTime ? Date() : nil, weatherAt: nil, cities: [], fahrenheit: r.fahrenheit,
                        dev: dev), true)
  }

  func answerAfterFetch(for r: WatchReport) async -> Data {
    let joined = fetching != nil, began = Date()
    await refresh()
    if joined && !weatherFailed && !weatherIsFresh() && -began.timeIntervalSinceNow < 5 {  // (that fetch was for the cities
      await refresh()  // before these; the watch waits 15 s in all, a fetch may take 8)
    }
    return answer(for: r)
  }

  private func answer(for r: WatchReport) -> Data {
    let list: [(WatchCity, CityWeather)] = watchCities.compactMap { c in
      guard let w = weather[c.key], -w.fetched.timeIntervalSinceNow < Self.usable else { return nil }
      return (c, w)
    }
    let now = setTime ? Date() : nil
    // (every city or none: the answer's 'N' is the watch's list from then on — one short would drop a city there)
    guard !list.isEmpty, list.count == watchCities.count else {
      return Answer.make(status: .noWeather, now: now, weatherAt: nil, cities: [], fahrenheit: r.fahrenheit, dev: dev)
    }
    weatherSent = Date()
    return Answer.make(status: .ok, now: now, weatherAt: list.map { $0.1.fetched }.min(), cities: list, fahrenheit: r.fahrenheit,
                       dev: dev)
  }

  // The exchange is over (the watch hung up): the visit goes to the log — its report, the seconds, the signal
  func exchanged(seconds: TimeInterval, rssi: Int?) {
    lastExchange = seconds
    guard let r = report, let t = lastSeen else { return }
    let v = Visit(t: t, pct: r.percent, mv: r.millivolts, charging: r.charging, usb: r.onUSB, seconds: seconds, rssi: rssi)
    visits = Array((visits + [v]).suffix(Self.visitsKept))
    DevFiles.addVisit(v, prefix: files)
  }

  // 20 % and 10 %: a notification (not while it charges; once a threshold — Alerts.swift)
  private func lowBattery(_ p: Int, before: Int?, _ r: WatchReport) {
    let (alert, told) = LowBattery.check(p, before: before, charging: r.charging || r.onUSB, told: lowTold)
    if told != lowTold { lowTold = told }
    guard alert != nil, !demo else { return }
    let body = Words.now.lowBody(battery(now: Date()).left.map { Int($0.rounded()) }), title = Words.now.lowTitle(p)
    let front = foreground
    Task { await Alerts.shared.post(title: title, body: body, front: front) }
  }

  // The app came to the front (PopkaWatchApp): a low-battery notification that waited for the permission goes now,
  // if the battery is still low
  func opened() {
    foreground = true
    let low = report.map { !$0.charging && !$0.onUSB && ($0.percent ?? 100) <= LowBattery.at[0] } ?? false
    Task { await Alerts.shared.opened(stillDue: low) }
  }

  // A note that fades by itself
  func flash(_ text: String) {
    hint = text
    hintTask?.cancel()
    hintTask = Task { [weak self] in
      try? await Task.sleep(for: .seconds(3))
      guard !Task.isCancelled else { return }
      self?.hint = nil
    }
  }

  private func logBattery(_ pct: Int, charging: Bool) {
    let now = Date()
    var log = batteryLog.filter { now.timeIntervalSince($0.t) < 4 * 86400 }
    if let last = log.last, now.timeIntervalSince(last.t) < 120 { log.removeLast() }  // (visits seconds apart: one point)
    log.append(BatteryPoint(t: now, pct: pct, charging: charging))
    batteryLog = log
  }

  // ---- the battery, as the station counts it (energy.h's run: unplugged at, its percent then) ----

  func battery(now: Date) -> BatteryNow {
    guard let r = report else { return BatteryNow() }
    var b = BatteryNow(pct: r.percent, charging: r.charging, onUSB: r.onUSB)
    if let u = r.unplugged, r.plugged == nil, !r.onUSB {  // on battery
      b.since = u
      b.run = now.timeIntervalSince(u)
      if let p0 = r.unpluggedPercent, let p = r.percent, let seen = lastSeen {
        let hours = seen.timeIntervalSince(u) / 3600, drop = Double(p0 - p)
        if hours >= 0.5, drop >= 1 { b.rate = drop / hours }
      }
      if let rate = b.rate, let p = r.percent {
        b.left = max(0, Double(p) / rate - (lastSeen.map { now.timeIntervalSince($0) / 3600 } ?? 0))
      }
    } else if let u = r.unplugged, let e = r.plugged, e > u {  // charging: the last run
      b.run = e.timeIntervalSince(u)
      let pts = batteryLog.filter { $0.t >= u && $0.t <= e.addingTimeInterval(60) && !$0.charging }
      if let a = pts.first, let z = pts.last, z.t.timeIntervalSince(a.t) >= 1800, a.pct > z.pct {
        b.rate = Double(a.pct - z.pct) / (z.t.timeIntervalSince(a.t) / 3600)
      } else if let p0 = r.unpluggedPercent, let z = pts.last, z.pct < p0 {
        b.rate = Double(p0 - z.pct) / (z.t.timeIntervalSince(u) / 3600)
      }
    }
    if let rate = b.rate, rate > 0 { b.full = 100 / rate }
    return b
  }

  func paired(_ id: UUID, name: String) {
    pairedID = id
    watchName = name
    demo = false
  }

  func forget() {
    pairedID = nil
    report = nil
    lastSeen = nil
    lastExchange = nil
    weatherSent = nil
    rssi = nil
    batteryLog = []
    visits = []
    devText = nil
    devAt = nil
    lowTold = []
    demo = false
    onboarded = false
  }

  // "Sync now" (and pull down): the watch can't be called (its Bluetooth is off between visits) — the weather gets
  // fresh now and goes to the watch on its next visit; a tap on the watch brings that visit now (the hint says so). The
  // demo watch "visits" at once
  func syncNow() async {
    guard !syncing else { return }
    if link != .exchanging { flash(Words.now.tapToUpdate) }
    syncing = true
    defer { syncing = false }
    await refresh()
    if demo {
      try? await Task.sleep(for: .milliseconds(700))
      demoVisit(at: Date())
      if !weatherFailed { weatherSent = Date() }
    }
  }

  // ---- the demo watch: the app without a watch (and before the watch's firmware speaks to phones) ----

  func startDemo() {
    demo = true
    watchName = "PopkaWatch 2.06"
    if cities.isEmpty { cities = Self.demoCities }
    demoVisit(at: Date().addingTimeInterval(-120))
    onboarded = true
    Task {
      await refresh()
      if !weatherFailed { weatherSent = lastSeen }
    }
  }

  // The demo watch "visits" (at launch, Sync Now): its report, the battery log, its visits, its developer text — shown
  // whether reports are on or not, so the Developer screen can be seen (the files stay the real watch's)
  func demoVisit(at t: Date) {
    report = Self.demoReport()
    batteryLog = Self.demoLog()
    lastSeen = t
    lastExchange = 1.2
    visits = Self.demoVisits(last: t)
    devText = demoDev(at: t)
    devAt = t
  }

  static let demoCities = [
    WatchCity(name: "Moscow", lat: 55.7522, lon: 37.6156),
    WatchCity(name: "Saint Petersburg", lat: 59.9386, lon: 30.3141),
    WatchCity(name: "New York", lat: 40.7143, lon: -74.006),
  ]

  static func demoReport(now: Date = Date()) -> WatchReport {
    let pattern = [0, 0, 0, 0, 0, 0, 0, 120, 640, 1210, 310, 180, 540, 820, 260, 1150, 1003, 700, 450, 900, 300, 120, 0, 0]
    let hours = pattern.enumerated().map { $0.offset <= 16 ? $0.element : 0 }  // (a day until 16:00, at any hour)
    let today = hours.reduce(0, +)
    let steps = WatchReport.Steps(today: today, goal: 10000, hours: hours, days: [8120, 11240, 6900, 12050, 9310, 4870, today])
    return WatchReport(percent: 78, millivolts: 3980, charging: false, onUSB: false, fahrenheit: false, cities: demoCities,
                       unplugged: now.addingTimeInterval(-(13 * 3600 + 45 * 60)), plugged: nil, unpluggedPercent: 100,
                       steps: steps, firmware: "2.10")
  }

  // the demo watch's visits: off the cable 13 h 45 m ago at 100 %, a visit every 45 min, 1.6 %/h
  static func demoLog(now: Date = Date()) -> [BatteryPoint] {
    let start = now.addingTimeInterval(-(13 * 3600 + 45 * 60))
    var pts: [BatteryPoint] = []
    var t = start
    while t < now.addingTimeInterval(-120) {
      let h = t.timeIntervalSince(start) / 3600
      pts.append(BatteryPoint(t: t, pct: Int((100 - 1.6 * h).rounded()), charging: false))
      t = t.addingTimeInterval(45 * 60)
    }
    pts.append(BatteryPoint(t: now.addingTimeInterval(-120), pct: 78, charging: false))
    return pts
  }

  // the same run as visits: lying still hourly, then worn for the last 3 hours (every 15 min); about 1.2 s an exchange,
  // the signal −55…−67 dBm
  static func demoVisits(last: Date) -> [Visit] {
    let agos = Array(stride(from: 13 * 3600 + 30 * 60, to: 3 * 3600, by: -3600))
      + Array(stride(from: 3 * 3600, through: 0, by: -15 * 60))
    return agos.enumerated().map { i, ago in
      let pct = Int((78 + 1.6 * Double(ago) / 3600).rounded())
      return Visit(t: last.addingTimeInterval(-Double(ago)), pct: pct, mv: 3300 + pct * 88 / 10, charging: false, usb: false,
                   seconds: 1.0 + Double(i * 7 % 6) / 10, rssi: -55 - i * 5 % 13)
    }
  }

  // A developer text as the watch might send it: the energy summary, the battery by hour, memory, the link, its log
  func demoDev(at now: Date) -> String {
    let f = DateFormatter()
    f.locale = Locale(identifier: "en_US_POSIX")
    f.dateFormat = "HH:mm:ss"
    func at(_ minutes: Double) -> String { f.string(from: now.addingTimeInterval(-minutes * 60)) }
    let hist = (0...13).reversed().map { h in
      let pct = Int((78 + 1.6 * Double(h)).rounded())
      let hour = h == 0 ? "now" : "-\(h)h"
      return String(repeating: " ", count: 4 - hour.count) + hour + String(format: " %3d%% %4d mV", pct, 3300 + pct * 88 / 10)
    }
    let worn = dev.every > 0 ? "\(dev.every) min (phone)" : "15 min"
    return ([
      "PopkaWatch 2.10 · amoled206 · up 13:43:12 · boot: power on",
      "energy: on battery 13h43m · 100% → 78% · 1.6 %/h · 3980 mV",
      "  screen on 41m (5%) · AOD 9h12m · dark 3h50m · avg 7.9 mA",
      "  screen 62 mA · AOD 2.0 mA · dark 0.9 mA · BLE 11.4 mA",
      "hist (hour, %, mV):",
    ] + hist.map { "  " + $0 } + [
      "mem: internal 182 KB free (min 141, block 96) · PSRAM 6.1 MB free",
      "link: visits 24 · ok 24 · lost 0 · worn every \(worn) · dark \(dev.whileDark ? "every " + worn : "60 min")",
      "  BLE on 24.7 s today · avg 1.3 s · last rssi -61 · mtu 185",
      "  report 64 B + dev 1.4 KB · answer 482 B in 3 pieces",
      "log:",
      "  \(at(15.05)) ble: up, advertising (worn, 15 min)",
      "  \(at(15.04)) ble: phone connected, mtu 185",
      "  \(at(15.03)) wx: 3 cities from the phone · time set (+0.4 s)",
      "  \(at(15.02)) ble: off after 1.2 s",
      "  \(at(9)) wake: raise · face Focus · last visit 6 min ago",
      "  \(at(8.8)) sleep: AOD after 12 s",
      "  \(at(0.03)) ble: up, advertising",
      "  \(at(0.02)) ble: phone connected, mtu 185",
    ]).joined(separator: "\n")
  }

  // ---- keeping ----

  @ObservationIgnored private let key: String
  @ObservationIgnored private let files: String
  private struct Saved: Codable {
    var onboarded: Bool
    var demo: Bool
    var cities: [WatchCity]
    var useLocation: Bool
    var here: WatchCity?
    var fahrenheit: Bool
    var setTime: Bool
    var report: WatchReport?
    var lastSeen: Date?
    var lastExchange: TimeInterval?
    var weatherSent: Date?
    var pairedID: UUID?
    var watchName: String
    var weather: [String: CityWeather]
    var batteryLog: [BatteryPoint]?  // (since 1 Dec 2026: optional, so an older save still loads)
    var dev: DevSettings?            // (the same, Developer)
    var devText: String?
    var devAt: Date?
    var visits: [Visit]?
    var lowTold: [Int]?
  }

  private func save() {
    guard !loading else { return }
    let s = Saved(onboarded: onboarded, demo: demo, cities: cities, useLocation: useLocation, here: here,
                  fahrenheit: fahrenheit, setTime: setTime, report: report, lastSeen: lastSeen, lastExchange: lastExchange,
                  weatherSent: weatherSent, pairedID: pairedID, watchName: watchName, weather: weather,
                  batteryLog: batteryLog, dev: dev, devText: devText, devAt: devAt, visits: visits,
                  lowTold: lowTold)
    if let d = try? JSONEncoder().encode(s) { UserDefaults.standard.set(d, forKey: key) }
  }
}
