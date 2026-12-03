// DeveloperView.swift — Settings → Developer: testing the watch's battery life and its link with the phone. The
// settings go to the watch in every answer (the 'C' block, Proto.swift), its developer text comes back in its reports
// ('D' blocks); the visits the phone saw, and the two files in Documents to share (DevLog.swift).
import SwiftUI
import UIKit

struct DeveloperView: View {
  @Environment(AppModel.self) private var model
  @State private var copied = false

  var body: some View {
    @Bindable var model = model
    let now = model.now
    List {
      Section {
        Toggle("Developer reports", isOn: $model.dev.reports)
        Picker("Visit every", selection: $model.dev.every) {
          ForEach(DevSettings.choices, id: \.self) { m in
            Text(m == 0 ? "Watch default (15 min)" : "\(m) min").tag(m)
          }
        }
        Toggle("Also while dark", isOn: $model.dev.whileDark)
      } header: {
        Text("Reports")
      } footer: {
        Text("Visit every replaces the watch’s 15 min while worn; Also while dark uses it instead of hourly. Takes effect at the watch’s next visit.")
      }

      Section("Last report") {
        if let text = model.devText {
          LabeledContent("Received", value: model.devAt.map { when($0, now) } ?? "—")
          Text(text)
            .font(.system(size: 11, design: .monospaced))
            .textSelection(.enabled)
            .frame(maxWidth: .infinity, alignment: .leading)
          HStack {
            Button { copy(text) } label: {
              Label(copied ? "Copied" : "Copy", systemImage: copied ? "checkmark" : "doc.on.doc")
            }
            Spacer()
            ShareLink(item: text) { Label("Share", systemImage: "square.and.arrow.up") }
          }
          .buttonStyle(.borderless)
        } else {
          Text("No developer report yet — turn reports on; it comes with the watch’s next visit.")
            .foregroundStyle(.secondary)
        }
      }

      Section {
        file(DevFiles.visits)
        file(DevFiles.reports)
        if model.visits.isEmpty {
          Text("No visits yet.").foregroundStyle(.secondary)
        }
        ForEach(rows(now), id: \.visit.id) { r in
          VStack(alignment: .leading, spacing: 6) {
            if let day = r.day {
              Text(day).font(.caption.weight(.semibold)).foregroundStyle(.secondary)
            }
            VisitRow(v: r.visit)
          }
          .padding(.vertical, -5)  // (compact: the list's own row padding is for body text)
        }
      } header: {
        Text("Visits · \(model.visits.count)")
      } footer: {
        Text("The files are in the app’s Documents: the Files app shows them under On My iPhone → PopkaWatch.")
      }
    }
    .environment(\.defaultMinListRowHeight, 32)  // (the visits: compact rows)
    .navigationTitle("Developer")
    .navigationBarTitleDisplayMode(.inline)
  }

  // newest first; the day over its first row
  private func rows(_ now: Date) -> [(visit: Visit, day: String?)] {
    var out: [(visit: Visit, day: String?)] = []
    var newer: Date?
    for v in model.visits.reversed() {
      let first = newer.map { !Calendar.current.isDate($0, inSameDayAs: v.t) } ?? true
      out.append((v, first ? day(v.t, now) : nil))
      newer = v.t
    }
    return out
  }

  private func day(_ d: Date, _ now: Date) -> String {
    let c = Calendar.current
    if c.isDate(d, inSameDayAs: now) { return "Today" }
    if let y = c.date(byAdding: .day, value: -1, to: now), c.isDate(d, inSameDayAs: y) { return "Yesterday" }
    return d.formatted(Date.FormatStyle(locale: Fmt.en).weekday(.abbreviated).day().month(.abbreviated))
  }

  // "12:41 · 3 min ago"
  private func when(_ d: Date, _ now: Date) -> String {
    let f = DateFormatter()
    f.locale = Locale(identifier: "en_US_POSIX")
    f.dateFormat = Calendar.current.isDate(d, inSameDayAs: now) ? "HH:mm" : "EEE HH:mm"
    return f.string(from: d) + " · " + Fmt.ago(d, now: now)
  }

  private func copy(_ text: String) {
    UIPasteboard.general.string = text
    copied = true
    Task {
      try? await Task.sleep(for: .seconds(1.5))
      copied = false
    }
  }

  // A file to share (Documents), or "none yet"
  @ViewBuilder private func file(_ name: String) -> some View {
    if let size = DevFiles.size(name) {
      ShareLink(item: DevFiles.url(name), preview: SharePreview(name)) {
        HStack {
          Label { Text(name).foregroundStyle(.primary) } icon: { Image(systemName: "doc.text") }
          Spacer()
          Text(size < 1024 ? "\(size) B" : String(format: "%.1f KB", Double(size) / 1024)).foregroundStyle(.secondary)
          Image(systemName: "square.and.arrow.up")
        }
      }
    } else {
      HStack {
        Label(name, systemImage: "doc.text")
        Spacer()
        Text("none yet")
      }
      .foregroundStyle(.secondary)
    }
  }
}

// 12:41   78 %  3986 mV  ⚡︎      1.2 s  −61 dBm
private struct VisitRow: View {
  var v: Visit
  static let hm: DateFormatter = {
    let f = DateFormatter()
    f.locale = Locale(identifier: "en_US_POSIX")
    f.dateFormat = "HH:mm"
    return f
  }()

  var body: some View {
    HStack(spacing: 6) {
      Text(Self.hm.string(from: v.t)).frame(width: 42, alignment: .leading)
      Text(v.pct.map { "\($0) %" } ?? "—").frame(width: 40, alignment: .trailing)
      Text(verbatim: "\(v.mv) mV").foregroundStyle(.secondary).frame(width: 62, alignment: .trailing)
      mark.frame(width: 14)
      Spacer(minLength: 4)
      Text(v.seconds.map { String(format: "%.1f s", $0) } ?? "—").foregroundStyle(.secondary)
      Text(v.rssi.map { ($0 < 0 ? "\u{2212}" : "") + "\(abs($0)) dBm" } ?? "—")
        .foregroundStyle(.secondary).frame(width: 56, alignment: .trailing)
    }
    .font(.footnote.monospacedDigit())
    .lineLimit(1)
    .accessibilityElement(children: .combine)
  }

  @ViewBuilder private var mark: some View {
    if v.charging {
      Image(systemName: "bolt.fill").foregroundStyle(Palette.battery)
    } else if v.usb {
      Image(systemName: "powerplug.fill").foregroundStyle(.secondary)
    } else {
      Color.clear
    }
  }
}
