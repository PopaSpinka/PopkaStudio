// Locator.swift — "Use my location": where the phone is, once, as a city for the watch (its name from Apple's maps).
import CoreLocation

@MainActor
final class Locator: NSObject {
  private let manager = CLLocationManager()
  private var done: ((WatchCity?) -> Void)?

  func locate(_ done: @escaping (WatchCity?) -> Void) {
    self.done = done
    manager.delegate = self
    manager.desiredAccuracy = kCLLocationAccuracyKilometer
    switch manager.authorizationStatus {
    case .notDetermined: manager.requestWhenInUseAuthorization()
    case .denied, .restricted: finish(nil)
    default: manager.requestLocation()
    }
  }

  private func finish(_ c: WatchCity?) {
    let d = done
    done = nil
    d?(c)
  }

  private func name(_ loc: CLLocation) {
    CLGeocoder().reverseGeocodeLocation(loc) { [weak self] marks, _ in
      let m = marks?.first
      let n = m?.locality ?? m?.subAdministrativeArea ?? m?.administrativeArea ?? "My location"
      Task { @MainActor in
        self?.finish(WatchCity(name: n, lat: loc.coordinate.latitude, lon: loc.coordinate.longitude))
      }
    }
  }
}

extension Locator: CLLocationManagerDelegate {
  nonisolated func locationManagerDidChangeAuthorization(_ m: CLLocationManager) {
    MainActor.assumeIsolated {
      guard done != nil else { return }
      switch m.authorizationStatus {
      case .authorizedWhenInUse, .authorizedAlways: m.requestLocation()
      case .denied, .restricted: finish(nil)
      default: break
      }
    }
  }

  nonisolated func locationManager(_ m: CLLocationManager, didUpdateLocations locs: [CLLocation]) {
    MainActor.assumeIsolated {
      guard done != nil, let l = locs.last else { return }
      name(l)
    }
  }

  nonisolated func locationManager(_ m: CLLocationManager, didFailWithError error: Error) {
    MainActor.assumeIsolated { finish(nil) }
  }
}
