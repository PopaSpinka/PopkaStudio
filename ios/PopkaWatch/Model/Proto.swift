// Proto.swift — the phone and the watch over Bluetooth LE (docs/iphone-app.md). The watch is the GATT server: it turns
// Bluetooth on only for an exchange and advertises its service; the phone keeps a pending connection to it, so iOS
// wakes this app when the watch shows up, even in the background. On the phone's subscription the watch notifies its
// report; the phone writes the answer. Both go in pieces of [index, count] + bytes.
//
// The report is the station's request (firmware/PopkaWatch/station_proto.h: 'P' 'W', battery, cities, the 'U' battery
// run) with more blocks, each [tag, length, bytes]: 'S' — steps (today, the goal, 24 hours, 7 days), 'V' — the
// firmware's version, 'B' — the shape (1 — round: the 1.75C/G) and the board's id, 'D' — the developer text (zero or more blocks, one UTF-8 text in pieces; only while the phone
// asks for it). The answer is the station's answer ('P' 'S', the time, the weather of each city, 152 bytes a city)
// with more blocks: 'N' — the cities' places and names (the phone's list of cities is the one the watch shows), 'C' —
// the developer settings (always, last). Numbers little-endian.
//
// Whose watch (2 Dec 2026: the watch's Phone screen — Pair, Unpair): the answer carries 'P' — this phone's id (4 bytes,
// its own random number, kept); the report carries 'L' — the watch's side: 0 open (any phone), 1 paired, 2 pairing now,
// 3 goodbye (Unpair on the watch: forget it), and the id of the phone it keeps. A paired watch takes only its phone's
// answers; Unpair on the watch ends its visits till Pair there.
import CoreBluetooth
import Foundation

enum Link {
  static let service = CBUUID(string: "8B3C0101-7A1E-4B5D-9C2F-504F504B5354")
  static let report = CBUUID(string: "8B3C0102-7A1E-4B5D-9C2F-504F504B5354")  // the watch notifies
  static let answer = CBUUID(string: "8B3C0103-7A1E-4B5D-9C2F-504F504B5354")  // the phone writes
  // The Agent's question by voice (Voice.swift): only in a visit the watch makes for it
  static let voice = CBUUID(string: "8B3C0104-7A1E-4B5D-9C2F-504F504B5354")  // the watch notifies its voice
  static let text = CBUUID(string: "8B3C0105-7A1E-4B5D-9C2F-504F504B5354")   // the phone writes the words
  static let version: UInt8 = 1
  static let ahead = 24  // WX_AHEAD
  static let days = 7    // WX_DAYS
  static let maxCities = 6  // WX_MAX
  static let cityBytes = 5 * 2 + 3 + 2 * 4 + ahead * 4 + days * 5  // ST_CITY_BYTES (152)
  static let none = Int(Int16.min)  // WX_NONE
  enum Status: UInt8 { case ok = 0, fetching = 1, noWeather = 2 }
  // This phone to the watch: a random number made once (never 0 — "any phone")
  static let phoneID: UInt32 = {
    let d = UserDefaults.standard
    if let v = d.object(forKey: "phoneID") as? Int, v > 0, v <= Int(UInt32.max) { return UInt32(v) }
    let v = UInt32.random(in: 1...UInt32.max)
    d.set(Int(v), forKey: "phoneID")
    return v
  }()
}

struct WatchCity: Codable, Equatable, Hashable {
  var name: String
  var lat: Double
  var lon: Double
  var key: String { String(format: "%.3f,%.3f", lat, lon) }
}

// What the watch tells about itself
struct WatchReport: Codable, Equatable {
  var percent: Int?  // nil — not known
  var millivolts: Int
  var charging: Bool
  var onUSB: Bool
  var fahrenheit: Bool  // the watch's units: its weather comes in them
  var cities: [WatchCity]
  var unplugged: Date?  // its battery run (energy.h): unplugged at, plugged in again at (nil — still on battery)
  var plugged: Date?
  var unpluggedPercent: Int?
  var steps: Steps?
  var firmware: String?
  var dev: String?  // the developer text ('D' blocks; nil — none came)
  var round: Bool?   // the watch's glass ('B'; nil — an older watch: the 2.06)
  var board: String?
  var linkState: Int?     // 'L': 0 open, 1 paired, 2 pairing now, 3 goodbye (nil — a watch without the Phone screen)
  var linkPhone: UInt32?  // … and the phone it keeps (0 — none)
  var vacuum: Vacuum?     // 'X': the robot vacuum as the watch has it (nil — a watch without the Vacuum screen)
  var lying: Bool?        // 'M': lies still, its screen dark (nil — a watch that does not say)
  // The watch is another phone's: paired, and not with this one
  var othersWatch: Bool { linkState == 1 && (linkPhone ?? 0) != 0 && linkPhone != Link.phoneID }

  struct Steps: Codable, Equatable {
    var today: Int
    var goal: Int
    var hours: [Int]  // today, from local midnight
    var days: [Int]   // the last 7 days, oldest first, today last
  }

  // The vacuum (the watch's Vacuum screen; made up there for now — 3 Dec 2026, the user: "I tap Mop on the watch and
  // see the status on the phone"): each change on the watch comes with a visit of its own, at once
  struct Vacuum: Codable, Equatable {
    var state: Int    // 0 docked, 1 vacuuming, 2 mopping, 3 returning
    var mode: Int     // this run's: 1 vacuum, 2 mop
    var seq: Int      // the changes' counter since the watch started
    var battery: Int
    var area: Int     // m² of this run
    var minutes: Int
    var since: Date   // the last change
  }

  struct Malformed: Error {}

  static func parse(_ b: [UInt8]) throws -> WatchReport {
    var r = ByteReader(b)
    guard try r.u8() == UInt8(ascii: "P"), try r.u8() == UInt8(ascii: "W"), try r.u8() == Link.version else { throw Malformed() }
    let pct = Int(Int8(bitPattern: try r.u8()))
    let mv = Int(try r.u16())
    let flags = try r.u8()
    let n = min(Int(try r.u8()), Link.maxCities)
    var cities: [WatchCity] = []
    for _ in 0..<n {
      let lat = Double(try r.f32()), lon = Double(try r.f32())
      let raw = try r.bytes(24)
      let name = String(decoding: raw.prefix { $0 != 0 }, as: UTF8.self)
      cities.append(WatchCity(name: name, lat: lat, lon: lon))
    }
    var rep = WatchReport(percent: pct >= 0 ? pct : nil, millivolts: mv, charging: flags & 1 != 0, onUSB: flags & 2 != 0,
                          fahrenheit: flags & 4 != 0, cities: cities)
    var dev: [UInt8]?  // ('D' blocks joined first: a letter may be split between two)
    while r.left > 0 {
      let tag = try r.u8()
      if tag == UInt8(ascii: "U") {  // (the station's block: no length)
        let u = try r.u32(), e = try r.u32(), p = Int(Int8(bitPattern: try r.u8()))
        rep.unplugged = u > 0 ? Date(timeIntervalSince1970: TimeInterval(u)) : nil
        rep.plugged = e > 0 ? Date(timeIntervalSince1970: TimeInterval(e)) : nil
        rep.unpluggedPercent = p >= 0 ? p : nil
        continue
      }
      let len = Int(try r.u8())
      var block = ByteReader(try r.bytes(len))
      switch tag {
      case UInt8(ascii: "S") where len >= 8 + 24 * 2 + 7 * 4:
        let today = Int(try block.u32()), goal = Int(try block.u32())
        let hours = try (0..<24).map { _ in Int(try block.u16()) }
        let days = try (0..<7).map { _ in Int(try block.u32()) }
        rep.steps = Steps(today: today, goal: goal > 0 ? goal : 10000, hours: hours, days: days)
      case UInt8(ascii: "V"):
        rep.firmware = String(decoding: try block.bytes(len), as: UTF8.self)
      case UInt8(ascii: "B") where len >= 1:
        rep.round = try block.u8() == 1
        rep.board = String(decoding: try block.bytes(len - 1), as: UTF8.self)
      case UInt8(ascii: "L") where len >= 5:
        rep.linkState = Int(try block.u8())
        rep.linkPhone = try block.u32()
      case UInt8(ascii: "M") where len >= 1:
        rep.lying = try block.u8() == 2
      case UInt8(ascii: "X") where len >= 9:
        let st = Int(try block.u8()), mode = Int(try block.u8()), seq = Int(try block.u16())
        let bat = Int(try block.u8()), area = Int(try block.u8()), mins = Int(try block.u8()), age = Int(try block.u16())
        rep.vacuum = Vacuum(state: st, mode: mode, seq: seq, battery: bat, area: area, minutes: mins,
                            since: Date().addingTimeInterval(-TimeInterval(age)))
      case UInt8(ascii: "D"):
        dev = try (dev ?? []) + block.bytes(len)
      default:
        break  // a block of a newer watch
      }
    }
    rep.dev = dev.map { String(decoding: $0, as: UTF8.self) }  // (lossy: a broken letter becomes �)
    return rep
  }
}

// The developer's settings (Settings → Developer): they go to the watch in every answer — the head's flag bit 1 and
// the 'C' block; the watch applies them at that visit
struct DevSettings: Codable, Equatable {
  var reports = false    // the watch adds its developer text ('D' blocks) to its following reports
  var every = 0          // minutes between the watch's visits while worn (0 — its own, 15)
  var whileDark = false  // visit at that interval also while the screen is dark (else hourly)
  static let choices = [0, 30, 15, 5, 2]
}

// The phone's answer: the time and the weather of the watch's cities, in the watch's units
enum Answer {
  static func make(status: Link.Status, now: Date?, weatherAt: Date?, cities: [(WatchCity, CityWeather)],
                   fahrenheit: Bool, dev: DevSettings) -> Data {
    var w = ByteWriter()
    w.u8(Int(UInt8(ascii: "P"))); w.u8(Int(UInt8(ascii: "S"))); w.u8(Int(Link.version))
    w.u8(Int(status.rawValue))
    w.u32(now.map { UInt32(max(0, $0.timeIntervalSince1970)) } ?? 0)
    w.u32(weatherAt.map { UInt32(max(0, $0.timeIntervalSince1970)) } ?? 0)
    let list = status == .ok ? Array(cities.prefix(Link.maxCities)) : []
    w.u8(list.count); w.u8(Link.ahead); w.u8(Link.days)
    w.u8((fahrenheit ? 1 : 0) | (dev.reports ? 2 : 0))  // flags: bit 0 °F, bit 1 developer reports on
    for (_, wx) in list { put(wx, fahrenheit, &w) }
    if !list.isEmpty {  // 'N': where each city is and its name (24 bytes, ends with 0)
      w.u8(Int(UInt8(ascii: "N"))); w.u8(list.count * 32)
      for (c, _) in list {
        w.f32(Float(c.lat)); w.f32(Float(c.lon))
        var name = Array(c.name.utf8.prefix(23))
        while !name.isEmpty, String(bytes: name, encoding: .utf8) == nil { name.removeLast() }  // (whole letters only)
        w.bytes(name + Array(repeating: 0, count: 24 - name.count))
      }
    }
    w.u8(Int(UInt8(ascii: "P"))); w.u8(4); w.u32(Link.phoneID)  // 'P': whose answer this is
    // 'C' (always, last): minutes between visits (u16, 0 — the watch's own), flags (bit 0 — also while dark), 0
    let every = min(max(dev.every, 0), 0xFFFF)
    w.u8(Int(UInt8(ascii: "C"))); w.u8(4)
    w.u8(every & 0xFF); w.u8(every >> 8); w.u8(dev.whileDark ? 1 : 0); w.u8(0)
    return w.data
  }

  // One city (st_put_city): now, feels, high, low, pressure; the sky, snow now, snow by day; the first hour, snow by
  // hour; 24 hours (sky, temperature, pressure − 900); 7 days (sky, high, low)
  private static func put(_ x: CityWeather, _ f: Bool, _ w: inout ByteWriter) {
    func t(_ c: Double?) -> Int {
      guard let c else { return Link.none }
      return Int((f ? c * 9 / 5 + 32 : c).rounded())
    }
    w.i16(t(x.now)); w.i16(t(x.feels)); w.i16(t(x.dayMax.first ?? nil)); w.i16(t(x.dayMin.first ?? nil))
    w.i16(x.pressure.map { Int($0.rounded()) } ?? Link.none)
    var dsnow = 0
    for j in 0..<Link.days where Sky.snow(x.dayCodes[safe: j] ?? 3) { dsnow |= 1 << j }
    w.u8(Sky.kind(x.code)); w.u8(Sky.snow(x.code) ? 1 : 0); w.u8(dsnow)
    var hsnow: UInt32 = 0
    for j in 0..<Link.ahead where Sky.snow(x.hourCodes[safe: j] ?? 3) { hsnow |= 1 << UInt32(j) }
    w.u32(UInt32(max(0, x.t0))); w.u32(hsnow)
    for j in 0..<Link.ahead {
      w.u8(Sky.kind(x.hourCodes[safe: j] ?? 3))
      w.i16(t(x.hourTemps[safe: j] ?? nil))
      let p = x.hourPressure[safe: j] ?? nil
      w.u8(p.map { min(255, max(1, Int($0.rounded()) - 900)) } ?? 0)
    }
    for j in 0..<Link.days {
      w.u8(Sky.kind(x.dayCodes[safe: j] ?? 3))
      w.i16(t(x.dayMax[safe: j] ?? nil)); w.i16(t(x.dayMin[safe: j] ?? nil))
    }
  }
}

// Open-Meteo's sky (a WMO code) as the watch's four kinds (weather.h)
enum Sky {
  static let partly = 0, sun = 1, cloud = 2, rain = 3
  static func kind(_ wmo: Int) -> Int {
    if wmo <= 1 { return sun }
    if wmo == 2 { return partly }
    if wmo == 3 || wmo == 45 || wmo == 48 || snow(wmo) { return cloud }
    return rain
  }
  static func snow(_ wmo: Int) -> Bool { (71...77).contains(wmo) || wmo == 85 || wmo == 86 }
  static func symbol(_ wmo: Int) -> String {
    switch wmo {
    case 0, 1: return "sun.max.fill"
    case 2: return "cloud.sun.fill"
    case 45, 48: return "cloud.fog.fill"
    case 51...57: return "cloud.drizzle.fill"
    case 71...77, 85, 86: return "cloud.snow.fill"
    case 95...99: return "cloud.bolt.rain.fill"
    case 61...67, 80...82: return "cloud.rain.fill"
    default: return "cloud.fill"
    }
  }
  static func words(_ wmo: Int) -> String {
    switch wmo {
    case 0: return "Clear"
    case 1: return "Mostly clear"
    case 2: return "Partly cloudy"
    case 3: return "Cloudy"
    case 45, 48: return "Fog"
    case 51...57: return "Drizzle"
    case 61...67: return "Rain"
    case 71...77: return "Snow"
    case 80...82: return "Showers"
    case 85, 86: return "Snow showers"
    case 95...99: return "Thunderstorm"
    default: return "Cloudy"
    }
  }
}

// Pieces: [index, count] + up to size − 2 bytes
enum Pieces {
  static func split(_ data: Data, size: Int) -> [Data] {
    let body = max(1, size - 2), bytes = [UInt8](data)
    let count = max(1, (bytes.count + body - 1) / body)
    return (0..<count).map { i in
      Data([UInt8(i), UInt8(count)] + bytes[min(bytes.count, i * body)..<min(bytes.count, (i + 1) * body)])
    }
  }
}

struct Assembler {
  private var buf: [UInt8] = []
  // A whole message when its last piece came, else nil
  mutating func add(_ piece: Data) -> [UInt8]? {
    let p = [UInt8](piece)
    guard p.count >= 2 else { return nil }
    if p[0] == 0 { buf = [] }
    buf += p[2...]
    guard Int(p[0]) + 1 >= Int(p[1]) else { return nil }
    defer { buf = [] }
    return buf
  }
}

struct ByteWriter {
  var data = Data()
  mutating func u8(_ v: Int) { data.append(UInt8(truncatingIfNeeded: v)) }
  mutating func i16(_ v: Int) { let x = UInt16(bitPattern: Int16(clamping: v)); u8(Int(x & 0xFF)); u8(Int(x >> 8)) }
  mutating func u32(_ v: UInt32) { for i in 0..<4 { u8(Int((v >> (8 * UInt32(i))) & 0xFF)) } }
  mutating func f32(_ v: Float) { u32(v.bitPattern) }
  mutating func bytes(_ b: [UInt8]) { data.append(contentsOf: b) }
}

struct ByteReader {
  struct Short: Error {}
  private let b: [UInt8]
  private var i = 0
  init(_ b: [UInt8]) { self.b = b }
  var left: Int { b.count - i }
  mutating func u8() throws -> UInt8 {
    guard i < b.count else { throw Short() }
    defer { i += 1 }
    return b[i]
  }
  mutating func u16() throws -> UInt16 { UInt16(try u8()) | UInt16(try u8()) << 8 }
  mutating func u32() throws -> UInt32 {
    var v: UInt32 = 0
    for k in 0..<4 { v |= UInt32(try u8()) << (8 * UInt32(k)) }
    return v
  }
  mutating func f32() throws -> Float { Float(bitPattern: try u32()) }
  mutating func bytes(_ n: Int) throws -> [UInt8] {
    guard n >= 0, left >= n else { throw Short() }
    defer { i += n }
    return Array(b[i..<i + n])
  }
}

extension Array {
  subscript(safe i: Int) -> Element? { indices.contains(i) ? self[i] : nil }
}
