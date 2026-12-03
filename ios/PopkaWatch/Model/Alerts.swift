// Alerts.swift — the watch's low battery as a notification on the phone: when a report falls to 20 % and to 10 % (not
// while it charges or is on USB), once a threshold until the battery has been back above it. The permission is asked
// the first time one is due: at once when the app is in front, else the next time it is opened (iOS shows no prompt
// to an app in the background — and the watch's visits wake it there).
import Foundation
import UserNotifications

// Which threshold a report crosses: the percent now and before (the last report's), whether it charges, the
// thresholds already told. Back above one — by `margin` or on the cable — it may be told again (a percent that wobbles
// 20/21 tells once)
enum LowBattery {
  static let at = [20, 10]
  static let margin = 3

  static func check(_ p: Int, before: Int?, charging: Bool, told: [Int]) -> (alert: Int?, told: [Int]) {
    var told = told.filter { !charging && p < $0 + margin }
    guard !charging, let before else { return (nil, told) }
    guard let t = at.filter({ p <= $0 && before > $0 && !told.contains($0) }).min() else { return (nil, told) }
    told += at.filter { p <= $0 && !told.contains($0) }  // (25 → 9 %: one notification, both told)
    return (t, told)
  }
}

@MainActor
final class Alerts: NSObject, UNUserNotificationCenterDelegate {
  static let shared = Alerts()
  private var waiting: (title: String, body: String)?  // due in the background before the permission was asked

  func start() { UNUserNotificationCenter.current().delegate = self }  // (only so they show in front too; no prompt)

  func post(title: String, body: String, front: Bool) async {
    let c = UNUserNotificationCenter.current()
    switch await c.notificationSettings().authorizationStatus {
    case .notDetermined:
      guard front else { waiting = (title, body); return }
      guard (try? await c.requestAuthorization(options: [.alert, .sound])) == true else { return }
    case .denied:
      return
    default:
      break
    }
    let n = UNMutableNotificationContent()
    n.title = title
    n.body = body
    n.sound = .default
    try? await c.add(UNNotificationRequest(identifier: "battery", content: n, trigger: nil))
  }

  // The app is in front: what waited for the permission (if the battery is still low)
  func opened(stillDue: Bool) async {
    guard let w = waiting else { return }
    waiting = nil
    if stillDue { await post(title: w.title, body: w.body, front: true) }
  }

  nonisolated func userNotificationCenter(_ center: UNUserNotificationCenter,
                                          willPresent notification: UNNotification) async -> UNNotificationPresentationOptions {
    [.banner, .list, .sound]
  }
}
