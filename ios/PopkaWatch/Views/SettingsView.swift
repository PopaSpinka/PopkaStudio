// SettingsView.swift — the watch (its connection), the weather (cities, units), the time; Agent and Radio come later.
import SwiftUI

struct SettingsView: View {
  @Environment(AppModel.self) private var model

  var body: some View {
    @Bindable var model = model
    List {
      Section("Watch") {
        NavigationLink(value: Route.watch) {
          HStack(spacing: 12) {
            WatchGlyph(size: 40, round: model.report?.round == true)
            VStack(alignment: .leading, spacing: 2) {
              Text(model.shownName)
              HStack(spacing: 5) {
                Circle().fill(recent ? Color.green : Color.gray).frame(width: 7, height: 7)
                Text(status).font(.footnote).foregroundStyle(.secondary)
              }
            }
          }
          .padding(.vertical, 4)
        }
      }

      Section {
        NavigationLink(value: Route.cities) {
          LabeledContent {
            Text(citiesText)
          } label: {
            Label { Text("Cities") } icon: { IconTile(symbol: "cloud.fill", color: Color(hex: 0x0A84FF)) }
          }
        }
        HStack {
          Label { Text("Units") } icon: { IconTile(symbol: "thermometer.medium", color: Color(hex: 0x5E5CE6)) }
          Spacer()
          Picker("Units", selection: $model.fahrenheit) {
            Text("°C").tag(false)
            Text("°F").tag(true)
          }
          .pickerStyle(.segmented)
          .fixedSize()
          .labelsHidden()
        }
        LabeledContent {
          Text("45 min")
        } label: {
          Label { Text("Fresh for") } icon: { IconTile(symbol: "clock.fill", color: Color(hex: 0x30B0C7)) }
        }
      } header: {
        Text("Weather")
      } footer: {
        Text("The watch asks for new weather when it is older than this — on its own and when you raise it. Units here are for the phone; the watch keeps its own.")
      }

      Section("Time") {
        Toggle(isOn: $model.setTime) {
          Label { Text("Set the watch’s time") } icon: { IconTile(symbol: "clock.arrow.circlepath", color: Color(hex: 0xFF9F0A)) }
        }
      }

      Section("Coming later") {
        soon("Agent", symbol: "circle.grid.3x3.fill", color: Color(hex: 0xBF5AF2))
        soon("Radio", symbol: "radio.fill", color: Color(hex: 0xFF6B3D))
      }

      Section("About") {
        LabeledContent("App", value: appVersion)
        LabeledContent("Watch firmware", value: model.report?.firmware ?? "—")
      }

      if model.demo {
        Section {
          Button("Leave the Demo") { model.forget() }
        } footer: {
          Text("The demo shows a made-up watch. The weather is real.")
        }
      }

      Section {
        NavigationLink(value: Route.developer) {
          LabeledContent {
            Text(devSummary)
          } label: {
            Label { Text("Developer") } icon: { IconTile(symbol: "hammer.fill", color: Color(hex: 0x8E8E93)) }
          }
        }
      }
    }
    .navigationTitle("Settings")
  }

  private var recent: Bool { model.recent(Date()) }

  private var status: String {
    if model.demo { return "Demo watch" }
    guard let s = model.lastSeen else { return model.pairedID == nil ? "Not paired" : "Waiting for the watch" }
    return "Updated " + Fmt.ago(s) + (model.report?.percent.map { " · \($0) %" } ?? "")
  }

  private var citiesText: String {
    let c = model.watchCities
    guard let first = c.first else { return "None" }
    return c.count > 1 ? "\(first.name) +\(c.count - 1)" : first.name
  }

  // what is on: "Reports · 15 min" (nothing — all as the watch has it)
  private var devSummary: String {
    let d = model.dev
    return [d.reports ? "Reports" : nil, d.every > 0 ? "\(d.every) min" : nil, d.whileDark ? "Dark" : nil]
      .compactMap { $0 }.joined(separator: " · ")
  }

  private var appVersion: String {
    let i = Bundle.main.infoDictionary
    return "\(i?["CFBundleShortVersionString"] as? String ?? "?") (\(i?["CFBundleVersion"] as? String ?? "?"))"
  }

  private func soon(_ name: String, symbol: String, color: Color) -> some View {
    LabeledContent {
      Text("Soon")
    } label: {
      Label { Text(name) } icon: { IconTile(symbol: symbol, color: color) }
    }
    .opacity(0.45)
  }
}

// The watch: its link, its numbers, Sync, Forget
struct WatchView: View {
  @Environment(AppModel.self) private var model
  @Environment(\.link) private var link
  @State private var askForget = false

  var body: some View {
    let now = model.now
    List {
        Section {
          VStack(spacing: 6) {
            WatchDrawing(width: 112, steps: model.report?.steps?.today, goal: model.report?.steps?.goal ?? 10000,
                         dimmed: !recent(now) && !model.demo)
            Text(model.shownName).font(.title3.weight(.semibold)).padding(.top, 8)
            StatusLine(now: now)
          }
          .frame(maxWidth: .infinity)
          .listRowBackground(Color.clear)
        }

        Section {
          LabeledContent("Signal") {
            if let r = model.rssi, !model.demo {
              HStack(spacing: 6) { SignalBars(rssi: r); Text("\(r) dBm") }
            } else if model.demo {
              HStack(spacing: 6) { SignalBars(rssi: -58); Text("−58 dBm") }
            } else {
              Text("—")
            }
          }
          LabeledContent("Battery", value: battery)
          LabeledContent("Last exchange", value: lastExchange(now))
          LabeledContent("Next") {
            let n = next(now)
            VStack(alignment: .trailing, spacing: 2) {
              Text(n.when)
              Text(n.rule).font(.footnote).foregroundStyle(.tertiary).multilineTextAlignment(.trailing)
            }
          }
          LabeledContent("Firmware", value: model.report?.firmware.map { "PopkaStudio \($0)" } ?? "—")
        }

        Section {
          Button {
            Task { await model.syncNow() }
          } label: {
            HStack {
              Spacer()
              if model.syncing { ProgressView().padding(.trailing, 4) }
              Text(model.syncing ? "Updating…" : "Sync Now")
              Spacer()
            }
          }
          .disabled(model.syncing)
        } footer: {
          Text(model.demo
               ? "The demo watch answers at once. A real one turns Bluetooth on only to visit the phone: when you tap or raise it, every 15 minutes while worn, hourly when it lies still."
               : "The watch turns Bluetooth on only to visit the phone — when you tap or raise it, every 15 minutes while worn, hourly when it lies still, and on the cable, low battery or 10,000 steps. The phone can’t call it: Sync Now gets fresh weather for its next visit.")
        }

        Section {
          Button(model.demo ? "Leave the Demo" : "Forget This Watch", role: .destructive) { askForget = true }
            .frame(maxWidth: .infinity)
        }
    }
    .navigationTitle("Watch")
    .navigationBarTitleDisplayMode(.inline)
    .confirmationDialog("Forget this watch?", isPresented: $askForget, titleVisibility: .visible) {
      Button(model.demo ? "Leave the Demo" : "Forget", role: .destructive) { if let link { link.forget() } else { model.forget() } }
    } message: {
      Text("The phone stops giving it the weather. You can pair it again.")
    }
  }

  private func recent(_ now: Date) -> Bool { model.recent(now) }

  private var battery: String {
    guard let r = model.report, let p = r.percent else { return "—" }
    let v = String(format: "%.2f V", Double(r.millivolts) / 1000)
    return "\(p) %" + (r.charging ? " · charging" : "") + " · " + v
  }

  private func lastExchange(_ now: Date) -> String {
    guard let s = model.lastSeen else { return "—" }
    return Fmt.ago(s, now: now) + (model.lastExchange.map { String(format: " · %.1f s", $0) } ?? "")
  }

  // The next visit, honestly: the report doesn't say whether the watch is worn (Always On: every 15 min) or lies still
  // (dark: hourly), so the nearer one with its condition, and the rule under it (the Developer's overrides in it)
  private func next(_ now: Date) -> (when: String, rule: String) {
    let worn = model.visitWorn, still = model.visitStill
    let every = "every \(Int(worn / 60)) min", dev = model.dev.every > 0 || model.dev.whileDark ? " (Developer)" : ""
    let rule = still == worn ? "\(every), worn or lying still\(dev)" : "\(every) worn\(dev) · hourly lying still"
    guard model.pairedID != nil || model.demo else { return ("—", rule) }
    guard let s = model.lastSeen, recent(now) else { return ("when it is near", rule) }
    let e = now.timeIntervalSince(s)
    func within(_ t: TimeInterval) -> String { "within \(max(1, Int(((t - e) / 60).rounded(.up)))) min" }
    if e < worn { return (within(worn) + (still > worn ? " if worn" : ""), rule) }
    if e < still { return (within(still), rule) }
    return ("soon", rule)
  }
}
