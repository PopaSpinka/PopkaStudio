// HomeView.swift — the main screen: the standard iOS large title and the gear in the bar (as Apple recommends and as
// Settings is — the user, 1 Dec 2026, after trying the gear inside the card and two rounds of custom headers), then
// the watch card (mockups iphone-watchcard.html, card 18): the drawn watch, its name and link, the percent, the chart of
// the charge since the cable came out with the forecast to empty dashed, the time on battery and the time left; then
// the steps full width, the vacuum (3 Dec 2026, the user: "take the week out, put the vacuum's status there" — the
// watch's Vacuum screen tells each change at once), the weather. Pull down — sync.
import Charts
import SwiftUI

struct HomeView: View {
  @Environment(AppModel.self) private var model

  var body: some View {
    let now = model.now  // (the model's minute: TimelineViews nested in lists and the stack looped SwiftUI at 100 % CPU)
    ScrollView {
      VStack(spacing: 12) {
        BatteryCard(now: now)
        StepsCard()
        WeekCard(now: now)
        if model.report?.vacuum != nil { VacuumCard(now: now) }  // (a watch with the Vacuum screen)
        WeatherCard(now: now)
      }
      .padding(.horizontal, 16)
      .padding(.bottom, 24)
    }
    .navigationTitle("PopkaWatch")
    .toolbar {
      ToolbarItem(placement: .topBarTrailing) {
        NavigationLink(value: Route.settings) { Image(systemName: "gearshape") }
          .accessibilityLabel("Settings")
      }
    }
    .refreshable { await model.syncNow() }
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

// The watch card: the watch, its name and when it was updated (the last visit; the model's minute ticks it), the
// percent (the top row opens the watch), the chart, run and left
private struct BatteryCard: View {
  @Environment(AppModel.self) private var model
  var now: Date

  var body: some View {
    let b = model.battery(now: now)
    let live = model.recent(now) || model.demo
    VStack(alignment: .leading, spacing: 10) {
      NavigationLink(value: Route.watch) {
        HStack(spacing: 12) {
          WatchDrawing(width: 54, steps: model.report?.steps?.today, goal: model.report?.steps?.goal ?? 10000, dimmed: !live)
          VStack(alignment: .leading, spacing: 2) {
            Text(model.shownName).font(.headline).lineLimit(1)
            HStack(spacing: 5) {
              Circle().fill(model.link == .exchanging || live ? Color.green : Color.gray).frame(width: 7, height: 7)
              Text(note).font(.footnote).foregroundStyle(.secondary).lineLimit(1)
            }
          }
          Spacer(minLength: 0)
          percent(b)
        }
        .contentShape(Rectangle())
      }
      .buttonStyle(.plain)
      BatteryChart(model: model, battery: b, now: now, live: live)
      HStack {
        Text(runText(b)).foregroundStyle(.secondary)
        Spacer()
        Text(leftText(b)).foregroundStyle(.secondary)
      }
      .font(.caption)
    }
    .card()
  }

  // 78 % — big, the watch's font (a bolt before it while charging)
  private func percent(_ b: BatteryNow) -> some View {
    HStack(alignment: .firstTextBaseline, spacing: 2) {
      if b.charging { Image(systemName: "bolt.fill").font(.system(size: 15, weight: .bold)).foregroundStyle(Palette.battery) }
      Text(b.pct.map { "\($0)" } ?? "--").font(.num(30)).foregroundStyle(Palette.warm).monospacedDigit()
      if b.pct != nil { Text("%").font(.num(15)).foregroundStyle(.secondary) }
    }
    .accessibilityElement(children: .combine)
    .accessibilityLabel("Battery \(b.pct.map { "\($0) percent" } ?? "not known")")
  }

  // "Updated 2 min ago" — the last visit (the watch can't be called; pulling down refreshes only the weather). Charging
  // shows by the percent's bolt and under the chart: this line stays short enough for an XS
  private var note: String {
    if model.link == .exchanging || (model.demo && model.syncing) { return "Updating…" }
    guard let s = model.lastSeen else { return model.pairedID == nil && !model.demo ? "No watch yet" : "Waiting for the watch" }
    return "Updated " + Fmt.ago(s, now: now)
  }

  private func runText(_ b: BatteryNow) -> AttributedString {
    var a = AttributedString()
    if b.charging || b.onUSB {
      if let r = b.run { a = bold(Fmt.span(r)) + AttributedString(" last run") } else { a = AttributedString(b.charging ? "Charging" : "On USB") }
    } else if let r = b.run {
      a = bold(Fmt.span(r)) + AttributedString(" on battery")
    } else {
      a = AttributedString(model.report == nil ? "Waiting for the watch" : "On battery")
    }
    return a
  }

  private func leftText(_ b: BatteryNow) -> AttributedString {
    if b.charging || b.onUSB {
      if let f = b.full { return AttributedString("full lasts ") + bold("\(Int(f.rounded())) h") }
      return AttributedString(b.charging ? "charging" : "")
    }
    if let l = b.left {
      return bold(l >= 72 ? "\(Int(l / 24)) d \(Int(l) % 24) h" : "\(Int(l.rounded())) h") + AttributedString(" left")
    }
    return AttributedString("")
  }

  private func bold(_ t: String) -> AttributedString {
    var a = AttributedString(t)
    a.foregroundColor = .white
    a.font = .caption.weight(.semibold)
    return a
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

// Steps, full width (the battery tile is in the watch card now)
private struct StepsCard: View {
  @Environment(AppModel.self) private var model

  var body: some View {
    let s = model.report?.steps
    VStack(alignment: .leading, spacing: 0) {
      HStack {
        Label("Steps", systemImage: "shoe.fill").foregroundStyle(Palette.steps)
        Spacer()
        if let s { Text("\(Int(Double(s.today) / Double(s.goal) * 100)) % of \(Fmt.steps(s.goal))").foregroundStyle(.secondary).fontWeight(.regular) }
      }
      .font(.subheadline.weight(.semibold))
      .padding(.bottom, 8)
      HStack(alignment: .firstTextBaseline) {
        BigNumber(value: s.map { Fmt.steps($0.today) } ?? "--", unit: nil)
        Spacer()
        if let s {
          Text(s.today >= s.goal ? "Goal reached" : "\(Fmt.steps(s.goal - s.today)) to go").font(.footnote).foregroundStyle(.secondary)
        } else {
          Text(model.report == nil ? "Waiting for the watch" : "The watch sends no steps").font(.footnote).foregroundStyle(.secondary)
        }
      }
      Meter(value: s.map { Double($0.today) / Double($0.goal) } ?? 0, color: Palette.steps).padding(.top, 10)
    }
    .card()
  }
}

struct BigNumber: View {
  var value: String
  var unit: String?
  var body: some View {
    HStack(alignment: .firstTextBaseline, spacing: 2) {
      Text(value).font(.num(40)).foregroundStyle(Palette.warm).monospacedDigit()
      if let unit { Text(unit).font(.num(20)).foregroundStyle(.secondary) }
    }
    .lineLimit(1)
    .minimumScaleFactor(0.6)
  }
}

private struct WeekCard: View {
  @Environment(AppModel.self) private var model
  var now: Date

  var body: some View {
    let s = model.report?.steps
    let days = s?.days ?? Array(repeating: 0, count: 7)
    let goal = s?.goal ?? 10000
    let letters = (0..<7).map { i -> String in
      let d = Calendar.current.date(byAdding: .day, value: i - 6, to: now) ?? now
      return String(d.formatted(Date.FormatStyle(locale: Fmt.en).weekday(.narrow)))
    }
    VStack(alignment: .leading, spacing: 10) {
      HStack {
        Text("This week").font(.subheadline.weight(.semibold))
        Spacer()
        if s != nil {
          Text("avg \(Fmt.steps(days.reduce(0, +) / max(days.count, 1)))").font(.subheadline).foregroundStyle(.secondary)
        }
      }
      Chart {
        ForEach(Array(days.enumerated()), id: \.offset) { i, n in
          BarMark(x: .value("Day", String(i)), y: .value("Steps", n), width: .ratio(0.62))
            .cornerRadius(6)
            .foregroundStyle(i == days.count - 1 ? Palette.steps : n >= goal ? Palette.steps.opacity(0.55) : Color.white.opacity(0.16))
        }
        RuleMark(y: .value("Goal", goal))
          .foregroundStyle(.white.opacity(0.45))
          .lineStyle(StrokeStyle(lineWidth: 1.2, dash: [3, 4]))
      }
      .chartYAxis(.hidden)
      .chartYScale(domain: 0...Double(max(goal * 13 / 10, (days.max() ?? 0) * 11 / 10)))
      .chartXAxis {
        AxisMarks { v in
          AxisValueLabel {
            if let i = v.as(String.self).flatMap(Int.init) {
              Text(letters[i]).font(.caption).fontWeight(i == 6 ? .semibold : .regular)
                .foregroundStyle(i == 6 ? Color.primary : Color.secondary)
            }
          }
        }
      }
      .frame(height: 104)
      .opacity(s == nil ? 0.35 : 1)
    }
    .card()
  }
}

// The vacuum as the watch last told it: Vacuum, Mop or Dock on the watch — and its visit brings the status here at once
// (the watch's own colors: amber vacuums, blue mops, green on the dock, lavender on its way home)
private struct VacuumCard: View {
  @Environment(AppModel.self) private var model
  var now: Date

  private static let titles = ["Docked", "Vacuuming", "Mopping", "Returning"]
  private static let symbols = ["house.fill", "tornado", "drop.fill", "arrow.uturn.backward"]
  private static let colors = [Color(hex: 0x6DD58C), Color(hex: 0xFFB547), Color(hex: 0x7CC4FF), Color(hex: 0xC6B6FF)]

  var body: some View {
    let v = model.report?.vacuum
    let k = min(max(v?.state ?? 0, 0), 3)
    VStack(alignment: .leading, spacing: 0) {
      HStack {
        Label("Vacuum", systemImage: "fan.fill").foregroundStyle(v == nil ? Color.secondary : Self.colors[k])
        Spacer()
        if let v { Text("\(v.battery) %").foregroundStyle(.secondary).fontWeight(.regular).monospacedDigit() }
      }
      .font(.subheadline.weight(.semibold))
      .padding(.bottom, 8)
      HStack(alignment: .firstTextBaseline, spacing: 10) {
        if v != nil { Image(systemName: Self.symbols[k]).font(.title2).foregroundStyle(Self.colors[k]) }
        Text(v == nil ? "--" : Self.titles[k]).font(.num(34)).foregroundStyle(Palette.warm).lineLimit(1).minimumScaleFactor(0.6)
        Spacer()
      }
      Group {
        if let v {
          HStack {
            Text("Since \(v.since.formatted(date: .omitted, time: .standard)) · \(Fmt.ago(v.since, now: now))")
            Spacer()
            if v.state != 0 { Text("\(v.area) m² · \(v.minutes) min").monospacedDigit() }
          }
        } else {
          Text(model.report == nil ? "Waiting for the watch" : "Tap Vacuum or Mop on the watch")
        }
      }
      .font(.footnote).foregroundStyle(.secondary)
      .padding(.top, 6)
    }
    .card()
  }
}

private struct WeatherCard: View {
  @Environment(AppModel.self) private var model
  var now: Date

  var body: some View {
    let cities = model.watchCities
    NavigationLink(value: Route.cities) {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 6) {
          Label("Weather on the watch", systemImage: "cloud.fill").foregroundStyle(Palette.weather)
          Spacer()
          Text(cities.count == 1 ? "1 city" : "\(cities.count) cities").foregroundStyle(.secondary)
          Image(systemName: "chevron.right").font(.footnote.weight(.semibold)).foregroundStyle(.tertiary)
        }
        .font(.subheadline.weight(.semibold))
        if let c = cities.first {
          let w = model.weatherOf(c)
          HStack(spacing: 12) {
            Text(Fmt.temp(w?.now, fahrenheit: model.fahrenheit)).font(.num(40)).foregroundStyle(Palette.warm).monospacedDigit()
            VStack(alignment: .leading, spacing: 2) {
              Text(c.name).font(.body.weight(.semibold)).lineLimit(1)
              if let w {
                Text("\(Sky.words(w.code)) · H \(Fmt.temp(w.dayMax.first ?? nil, fahrenheit: model.fahrenheit)) L \(Fmt.temp(w.dayMin.first ?? nil, fahrenheit: model.fahrenheit))")
                  .font(.footnote).foregroundStyle(.secondary).lineLimit(1)
              }
            }
            Spacer(minLength: 0)
            if let w {
              Image(systemName: Sky.symbol(w.code)).symbolRenderingMode(.multicolor).font(.system(size: 28))
            }
          }
          Text(footer).font(.footnote).foregroundStyle(.secondary)
        } else {
          Text("Add a city — the watch shows its weather.").font(.footnote).foregroundStyle(.secondary)
        }
      }
      .card()
    }
    .buttonStyle(.plain)
  }

  private var footer: String {
    if model.refreshing { return "Updating…" }
    if model.weatherFailed { return "No network — the weather is from before" }
    if let s = model.weatherSent { return "Sent \(Fmt.ago(s, now: now))" }
    return "Goes to the watch on its next visit"
  }
}

#Preview {
  let m = AppModel()
  m.startDemo()
  return NavigationStack { HomeView() }.environment(m).preferredColorScheme(.dark)
}
