// DevLog.swift — the developer's look at the watch's battery and its link (Settings → Developer): the visits the phone
// saw, and two files in the app's Documents — the Files app shows them (UIFileSharingEnabled), and over the cable:
// `xcrun devicectl device copy from --device … --domain-type appDataContainer --domain-identifier
// com.popaspinka.PopkaWatch --source Documents/visits.csv --destination …`.
//   dev-reports.txt — each developer text the watch sent ('D' blocks), under "=== time · 78% 3980 mV ==="
//   visits.csv      — a row a visit: time, percent, mV, charging, usb, the exchange's seconds, RSSI
import Foundation

// One visit of the watch: its battery then, how long the exchange took, the signal
struct Visit: Codable, Equatable, Identifiable {
  var t: Date
  var pct: Int?
  var mv: Int
  var charging: Bool
  var usb: Bool
  var seconds: Double?  // the exchange: connected → disconnected
  var rssi: Int?
  var id: Date { t }
}

enum DevFiles {
  static let reports = "dev-reports.txt"
  static let visits = "visits.csv"

  static var folder = URL.documentsDirectory  // (an app that embeds this folder keeps the files in its own one)
  static func url(_ name: String) -> URL { folder.appending(path: name) }

  // bytes; nil — no file yet
  static func size(_ name: String) -> Int? {
    (try? FileManager.default.attributesOfItem(atPath: url(name).path))?[.size] as? Int
  }

  static func addReport(_ text: String, at t: Date, pct: Int?, mv: Int, prefix: String = "") {
    append("=== \(stamp(t)) · \(pct.map(String.init) ?? "?")% \(mv) mV ===\n\(text)\n\n", to: prefix + reports)
  }

  static func addVisit(_ v: Visit, prefix: String = "") {
    let row = [stamp(v.t), v.pct.map(String.init) ?? "", String(v.mv), v.charging ? "1" : "0", v.usb ? "1" : "0",
               v.seconds.map { String(format: "%.2f", $0) } ?? "", v.rssi.map(String.init) ?? ""]
    append(row.joined(separator: ",") + "\n", to: prefix + visits, header: "time,percent,mv,charging,usb,exchange_s,rssi\n")
  }

  static func addText(_ s: String, to name: String) { append(s, to: name) }

  // ISO 8601, local time with its offset: 2026-12-01T12:41:05-05:00
  static func stamp(_ t: Date) -> String {
    let f = ISO8601DateFormatter()
    f.timeZone = .current
    f.formatOptions = [.withInternetDateTime]
    return f.string(from: t)
  }

  private static func append(_ s: String, to name: String, header: String = "") {
    let u = url(name)
    if let h = try? FileHandle(forWritingTo: u) {
      defer { try? h.close() }
      _ = try? h.seekToEnd()
      try? h.write(contentsOf: Data(s.utf8))
    } else {  // (a new file: the header first)
      try? Data((header + s).utf8).write(to: u, options: .atomic)
    }
  }
}
