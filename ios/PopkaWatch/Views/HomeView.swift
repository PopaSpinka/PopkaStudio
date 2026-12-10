// HomeView.swift — the main screen as a cover (7 Dec 2026, mockup iphone-cover.html variant 5; the user: "take steps,
// weather and the vacuum off the main screen, keep only the settings button and the phone's status; our 2.06 big at
// the top, lying, without buttons"): the gear in the bar, the watch drawn lying (it opens the watch), the percent with
// the time on battery and the time left, the chart of the charge since the cable came out with the forecast dashed,
// the visits of the last 24 hours, and the link at the bottom. One page, no scrolling (Sync Now is on the Watch screen).
import Charts
import SwiftUI

struct HomeView: View {
  @Environment(AppModel.self) private var model

  var body: some View {
    let now = model.now  // (the model's minute: TimelineViews nested in lists and the stack looped SwiftUI at 100 % CPU)
    let b = model.battery(now: now)
    let live = model.recent(now) || model.demo
    let color = live ? Palette.battery(b.pct, charging: b.charging) : Color.gray
    // One fixed page, no scrolling (the user, 7 Dec 2026: "fixed, made for the XS"): the watch as wide as the screen
    // lets it be (330 at most — 327 on the XS), the rest under it, the link at the bottom
    GeometryReader { g in
      VStack(spacing: 0) {
        NavigationLink(value: Route.watch) {
          WatchDrawing(width: min(330, g.size.width - 48), dimmed: !live, wide: true, battery: b.pct, batteryColor: color)
            .frame(maxWidth: .infinity)
            .contentShape(Rectangle())
        }
        .buttonStyle(.plain)
        .accessibilityLabel(model.shownName)
        .padding(.top, 4)
        ChargeRow(battery: b, live: live)
          .padding(.top, 28)
        BatteryChart(model: model, battery: b, now: now, live: live)
          .padding(.top, 16)
        VisitStrip(visits: model.visits, now: now)
          .padding(.top, 22)
        Spacer(minLength: 0)
        LinkLine(now: now)
          .padding(.bottom, 4)
      }
      .padding(.horizontal, 24)
    }
    .navigationTitle("")
    .toolbar {
      ToolbarItem(placement: .topBarTrailing) {
        NavigationLink(value: Route.settings) { Image(systemName: "gearshape") }
          .accessibilityLabel("Settings")
      }
    }
  }
}

// 78 % big on the left (a bolt before it while charging); the time on battery and the time left on the right
private struct ChargeRow: View {
  @Environment(AppModel.self) private var model
  let battery: BatteryNow
  let live: Bool

  var body: some View {
    let b = battery
    HStack(alignment: .lastTextBaseline) {
      HStack(alignment: .firstTextBaseline, spacing: 2) {
        if b.charging { Image(systemName: "bolt.fill").font(.system(size: 26, weight: .bold)).foregroundStyle(Palette.mid) }
        Text(b.pct.map { "\($0)" } ?? "--").font(.num(58)).foregroundStyle(live ? Palette.warm : .gray).monospacedDigit()
        if b.pct != nil { Text("%").font(.num(26)).foregroundStyle(.secondary) }
      }
      .accessibilityElement(children: .combine)
      .accessibilityLabel("Battery \(b.pct.map { "\($0) percent" } ?? "not known")")
      Spacer(minLength: 8)
      VStack(alignment: .trailing, spacing: 2) {
        Text(first).foregroundStyle(.primary)
        if let second { Text(second).foregroundStyle(.secondary) }
      }
      .font(.word(15))
      .multilineTextAlignment(.trailing)
    }
  }

  private var first: String {
    let b = battery
    if b.charging || b.onUSB {
      if let r = b.run { return Fmt.span(r) + " last run" }
      return b.charging ? "Charging" : "On USB"
    }
    if let r = b.run { return Fmt.span(r) + " on battery" }
    return model.report == nil ? "Waiting for the watch" : "On battery"
  }

  private var second: String? {
    let b = battery
    if b.charging || b.onUSB { return b.full.map { "full lasts \(Int($0.rounded())) h" } }
    guard let l = b.left else { return nil }
    return (l >= 72 ? "\(Int(l / 24)) d \(Int(l) % 24) h" : "\(Int(l.rounded())) h") + " left"
  }
}

// The watch's visits of the last 24 hours: a tick each, at its time (the newest on the right)
private struct VisitStrip: View {
  let visits: [Visit]
  let now: Date

  var body: some View {
    let day = visits.filter { now.timeIntervalSince($0.t) < 86400 }
    VStack(alignment: .leading, spacing: 8) {
      HStack {
        Text("Visits · 24 h").foregroundStyle(.secondary)
        Spacer()
        Text(day.count == 1 ? "1 visit" : "\(day.count) visits").foregroundStyle(.tertiary).monospacedDigit()
      }
      .font(.word(13))
      GeometryReader { g in
        ZStack(alignment: .leading) {
          Capsule().fill(.white.opacity(0.06)).frame(height: 2).frame(maxHeight: .infinity)
          ForEach(day) { v in
            let f = 1 - CGFloat(now.timeIntervalSince(v.t) / 86400)
            Capsule().fill(v.charging || v.usb ? Palette.mid : Palette.tint)
              .frame(width: 3, height: 18)
              .position(x: max(1.5, min(g.size.width - 1.5, f * g.size.width)), y: g.size.height / 2)
          }
        }
      }
      .frame(height: 22)
    }
    .accessibilityElement(children: .combine)
  }
}

// The phone's link at the bottom: "● Connected · 2 min ago" — green while the watch keeps visiting
private struct LinkLine: View {
  @Environment(AppModel.self) private var model
  let now: Date

  var body: some View {
    let (text, on) = state
    HStack(spacing: 8) {
      Circle().fill(on ? Color.green : Color.gray).frame(width: 8, height: 8)
      Text(text).font(.word(15)).foregroundStyle(on ? .primary : .secondary)
      if model.demo {
        Text("Demo").font(.caption.weight(.semibold)).padding(.horizontal, 7).padding(.vertical, 2)
          .background(.white.opacity(0.12), in: Capsule())
      }
      Spacer(minLength: 0)
    }
    .padding(.vertical, 6)
    .accessibilityElement(children: .combine)
  }

  private var state: (String, Bool) {
    switch model.link {
    case .off: return ("Bluetooth is off", false)
    case .unauthorized: return ("Bluetooth not allowed", false)
    case .unsupported: return ("No Bluetooth", false)
    case .exchanging: return ("Connected · now", true)
    default: break
    }
    if model.demo && model.syncing { return ("Updating…", true) }
    guard let s = model.lastSeen else { return (model.pairedID == nil && !model.demo ? "No watch yet" : "Waiting for the watch", false) }
    return model.recent(now) || model.demo ? ("Connected · " + Fmt.ago(s, now: now), true) : ("Not seen · " + Fmt.ago(s, now: now), false)
  }
}

// "● Updated 2 min ago" — green while the watch keeps visiting
struct StatusLine: View {
  @Environment(AppModel.self) private var model
  var now: Date

  var body: some View {
    HStack(spacing: 7) {
      Circle().fill(model.link == .exchanging || model.recent(now) ? Color.green : Color.gray).frame(width: 8, height: 8)
      Text(text).foregroundStyle(.secondary)
      if model.demo {
        Text("Demo").font(.caption.weight(.semibold)).padding(.horizontal, 7).padding(.vertical, 2)
          .background(.white.opacity(0.12), in: Capsule())
      }
    }
    .font(.subheadline)
  }

  private var text: String {
    if model.link == .exchanging || (model.demo && model.syncing) { return "Updating…" }
    guard let s = model.lastSeen else { return model.pairedID == nil && !model.demo ? "No watch yet" : "Waiting for the watch" }
    return "Updated " + Fmt.ago(s, now: now)
  }
}


// The charge since the cable came out (the visits' readings), "now", and the forecast to empty dashed
private struct BatteryChart: View {
  let model: AppModel
  let battery: BatteryNow
  let now: Date
  let live: Bool

  private struct Plan {
    var points: [BatteryPoint]
    var end: Date
    var proj: (Date, Int, Date)?  // from (t, pct) to (end, 0)
  }

  private var plan: Plan? {
    var pts: [BatteryPoint]
    if let u = battery.since {  // on battery: since unplugging; the unplugging itself as the first point
      pts = model.batteryLog.filter { $0.t >= u.addingTimeInterval(-60) && !$0.charging }
      if let p0 = model.report?.unpluggedPercent, (pts.first.map { $0.t.timeIntervalSince(u) > 300 } ?? true) {
        pts.insert(BatteryPoint(t: u, pct: p0, charging: false), at: 0)
      }
    } else {  // charging / on USB: the last 24 hours
      pts = model.batteryLog.filter { now.timeIntervalSince($0.t) < 86400 }
    }
    guard let first = pts.first, let last = pts.last else { return nil }
    var end = now
    var proj: (Date, Int, Date)?
    if battery.since != nil, let rate = battery.rate, rate > 0 {
      let e = last.t.addingTimeInterval(Double(last.pct) / rate * 3600)
      end = min(max(e, now), first.t.addingTimeInterval(7 * 86400))
      proj = (last.t, last.pct, e)
    }
    if end.timeIntervalSince(first.t) < 3600 { end = first.t.addingTimeInterval(3600) }
    return Plan(points: pts, end: end, proj: proj)
  }

  var body: some View {
    let color = live ? Palette.battery : Color.gray
    if let p = plan, let start = p.points.first?.t {
      VStack(spacing: 4) {
        Chart {
          ForEach(p.points) { pt in
            AreaMark(x: .value("Time", pt.t), yStart: .value("Zero", 0), yEnd: .value("Charge", pt.pct))
              .foregroundStyle(color.opacity(0.14))
          }
          ForEach(p.points) { pt in
            LineMark(x: .value("Time", pt.t), y: .value("Charge", pt.pct), series: .value("Line", "past"))
              .foregroundStyle(color)
              .lineStyle(StrokeStyle(lineWidth: 2.4, lineCap: .round, lineJoin: .round))
          }
          if let pr = p.proj {
            LineMark(x: .value("Time", pr.0), y: .value("Charge", pr.1), series: .value("Line", "forecast"))
              .foregroundStyle(color.opacity(0.7)).lineStyle(StrokeStyle(lineWidth: 2, dash: [4, 4]))
            LineMark(x: .value("Time", pr.2), y: .value("Charge", 0), series: .value("Line", "forecast"))
              .foregroundStyle(color.opacity(0.7)).lineStyle(StrokeStyle(lineWidth: 2, dash: [4, 4]))
          }
          RuleMark(x: .value("Now", now)).foregroundStyle(.white.opacity(0.5)).lineStyle(StrokeStyle(lineWidth: 1))
          if let last = p.points.last {
            PointMark(x: .value("Time", last.t), y: .value("Charge", last.pct)).foregroundStyle(.white).symbolSize(36)
          }
        }
        .chartXScale(domain: start...p.end)
        .chartYScale(domain: 0...100)
        .chartXAxis(.hidden)
        .chartYAxis {
          AxisMarks(values: [0, 50, 100]) { _ in AxisGridLine().foregroundStyle(.white.opacity(0.08)) }
        }
        .frame(height: 74)
        // the times under it: the start, "now" under its line, the end of the forecast
        GeometryReader { g in
          let f = CGFloat(now.timeIntervalSince(start) / max(1, p.end.timeIntervalSince(start)))
          ZStack(alignment: .leading) {
            Text(stamp(start)).frame(maxWidth: .infinity, alignment: .leading)
            if p.proj != nil { Text(stamp(p.end)).frame(maxWidth: .infinity, alignment: .trailing) }
            Text("now").foregroundStyle(.white)
              .position(x: min(max(f * g.size.width, 40), g.size.width - (p.proj != nil ? 70 : 14)), y: g.size.height / 2)
          }
        }
        .frame(height: 14)
        .font(.caption2)
        .foregroundStyle(.secondary)
      }
      .accessibilityElement()
      .accessibilityLabel("Battery chart")
    } else {
      Text(model.report == nil ? "The chart fills in as the watch checks in." : "The chart starts at the next visit.")
        .font(.footnote).foregroundStyle(.secondary)
        .frame(maxWidth: .infinity, minHeight: 60)
    }
  }

  private func stamp(_ d: Date) -> String {
    let f = DateFormatter()
    f.locale = Locale(identifier: "en_US_POSIX")
    f.dateFormat = Calendar.current.isDate(d, inSameDayAs: now) ? "HH:mm" : "EEE HH:mm"
    return f.string(from: d)
  }
}

