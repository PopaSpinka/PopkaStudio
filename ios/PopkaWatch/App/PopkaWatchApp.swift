// PopkaWatchApp.swift — the iPhone side of the 2.06 watch (docs/iphone-app.md): the phone takes the C6 station's place —
// the weather of the watch's cities and the time go to the watch, its battery and steps come back.
import SwiftUI

extension EnvironmentValues {
  @Entry var link: WatchLink? = nil
}

// The screens the main one leads to. Every link is a value (NavigationLink(value:)): a stack with a path takes no
// view-destination links — they mixed with it, the gear did nothing (1 Dec 2026, "it freezes when I press the gear")
enum Route: String, Hashable {
  case settings, watch, cities, developer
}

@main
struct PopkaWatchApp: App {
  @State private var model: AppModel
  @State private var link: WatchLink
  @Environment(\.scenePhase) private var phase

  init() {
    let m = AppModel()
    // (checks from the shell: `simctl launch … -demo -screen settings,watch` — the demo watch and a screen open)
    let args = ProcessInfo.processInfo.arguments
    if args.contains("-demo") && !m.onboarded { m.startDemo() }
    if m.demo && args.contains("-offline") { m.demoVisit(at: Date().addingTimeInterval(-52 * 60)) }
    if m.demo && args.contains("-charging") {  // (the demo watch on its cable: the card's charging look)
      m.report?.charging = true; m.report?.onUSB = true; m.report?.percent = 84; m.report?.plugged = Date().addingTimeInterval(-600)
    }
    if m.demo && args.contains("-round") { m.report?.round = true; m.report?.board = "amoled175g" }  // (the round 1.75C/G)
    if let i = args.firstIndex(of: "-screen"), i + 1 < args.count {
      _path = State(initialValue: args[i + 1].split(separator: ",").compactMap { Route(rawValue: String($0)) })
    }
    Alerts.shared.start()
    _model = State(initialValue: m)
    let l = WatchLink(model: m)  // (at launch: iOS may have started the app for the watch)
    _link = State(initialValue: l)
  }

  @State private var path: [Route] = []

  var body: some Scene {
    WindowGroup {
      Group {
        if model.onboarded {
          NavigationStack(path: $path) {
            HomeView().navigationDestination(for: Route.self) { r in
              switch r {
              case .settings: SettingsView()
              case .watch: WatchView()
              case .cities: CitiesView()
              case .developer: DeveloperView()
              }
            }
          }
        } else {
          FirstRunView()
        }
      }
      .overlay(alignment: .bottom) { HintToast() }
      .environment(model)
      .environment(\.link, link)
      .tint(Palette.tint)
      .preferredColorScheme(.dark)
      .onChange(of: model.onboarded) { path = [] }
      .task {  // the screens' clock: on each new minute
        while !Task.isCancelled {
          let n = Date()
          let next = Calendar.current.nextDate(after: n, matching: DateComponents(second: 0), matchingPolicy: .nextTime) ?? n.addingTimeInterval(60)
          try? await Task.sleep(for: .seconds(next.timeIntervalSince(n) + 0.05))
          model.now = Date()
        }
      }  // (Forget, then pairing again: from the main screen)
    }
    .onChange(of: phase, initial: true) { _, p in  // (in front or not: the notification permission is asked only in front)
      if p == .active { model.opened() } else { model.foreground = false }
    }
    .onChange(of: phase) { _, p in
      if p == .active {
        model.now = Date()
        Task { await model.refreshIfOld() }
      }
    }
  }
}
