// FirstRunView.swift — the first launch: the phone looks for the watch nearby (it advertises while awake), Connect
// pairs it; "Try the demo" opens the app with a made-up watch.
import SwiftUI

struct FirstRunView: View {
  @Environment(AppModel.self) private var model
  @Environment(\.link) private var link
  @Environment(\.accessibilityReduceMotion) private var still
  @State private var pulse = false

  var body: some View {
    let done = model.pairedID != nil
    ScrollView {
      VStack(spacing: 0) {
        ZStack {
          if !done {
            ForEach(0..<2, id: \.self) { i in
              Circle().stroke(Palette.tint, lineWidth: 2)
                .frame(width: 230, height: 230)
                .scaleEffect(pulse ? 1.3 : 0.6)
                .opacity(still ? 0.2 : pulse ? 0 : 0.55)
                .animation(still ? nil : .easeOut(duration: 2.4).repeatForever(autoreverses: false).delay(Double(i) * 1.2), value: pulse)
            }
          }
          WatchDrawing(width: 150, steps: done ? model.report?.steps?.today : nil)
        }
        .frame(width: 240, height: 240)
        .padding(.top, 24)

        Text(done ? "All set" : "Find your watch").font(.title.bold()).padding(.top, 8)
        Text(done ? "The phone will keep the watch’s weather and time fresh." : hint)
          .font(.callout).foregroundStyle(.secondary).multilineTextAlignment(.center)
          .padding(.horizontal, 30).padding(.top, 6).padding(.bottom, 24)

        if done {
          Button {
            model.onboarded = true
          } label: {
            Text("Continue").font(.headline).frame(maxWidth: .infinity).frame(height: 34)
          }
          .modifier(Prominent())
          .padding(.horizontal, 16)
        } else {
          nearbyList
        }

        Button("Try the demo") { model.startDemo() }
          .font(.subheadline)
          .padding(.top, 28)
      }
      .padding(.bottom, 30)
    }
    .scrollBounceBehavior(.basedOnSize)
    .onAppear {
      pulse = true
      link?.search()
    }
    .onDisappear {
      link?.cancelPairing()  // (the demo instead)
      link?.stopSearch()
    }
  }

  private var hint: String {
    switch model.link {
    case .unsupported: return "This device has no Bluetooth. Try the demo instead."
    case .unauthorized: return "Allow Bluetooth for PopkaWatch in Settings → Privacy & Security → Bluetooth."
    case .off: return "Turn Bluetooth on in Control Center."
    default: return model.pairNote ?? "Keep PopkaWatch close. On the watch open Phone and tap Pair — or tap its screen to wake it."
    }
  }

  @ViewBuilder private var nearbyList: some View {
    VStack(alignment: .leading, spacing: 7) {
      Text("NEARBY").font(.footnote).foregroundStyle(.secondary).padding(.horizontal, 16)
      VStack(spacing: 0) {
        ForEach(model.nearby) { w in
          HStack(spacing: 12) {
            WatchGlyph(size: 29)
            VStack(alignment: .leading, spacing: 2) {
              Text(w.name)
              HStack(spacing: 5) {
                SignalBars(rssi: w.rssi)
                Text(w.rssi >= -65 ? "strong signal" : w.rssi >= -80 ? "good signal" : "weak signal")
              }
              .font(.caption).foregroundStyle(.secondary)
            }
            Spacer()
            if model.pairingWith == w.id {
              ProgressView()
              Button("Cancel") { link?.cancelPairing() }
                .font(.subheadline.weight(.semibold))
                .modifier(Pill())
            } else {
              Button("Connect") { link?.pair(w.id) }
                .font(.subheadline.weight(.semibold))
                .modifier(Pill())
                .disabled(model.pairingWith != nil)
            }
          }
          .padding(.horizontal, 16).padding(.vertical, 10)
          Divider().padding(.leading, 57)
        }
        HStack(spacing: 12) {
          if model.link == .searching { ProgressView().frame(width: 29) } else { Image(systemName: "antenna.radiowaves.left.and.right").frame(width: 29) }
          Text(model.link == .searching ? "Looking for watches…" : "Not looking").foregroundStyle(.secondary)
          Spacer()
        }
        .padding(.horizontal, 16).padding(.vertical, 12)
      }
      .background(Palette.card, in: RoundedRectangle(cornerRadius: cardCorner == 26 ? 26 : 10, style: .continuous))
      .padding(.horizontal, 16)
      Text("iOS asks once for Bluetooth. The watch must be awake: tap its screen.")
        .font(.footnote).foregroundStyle(.secondary).padding(.horizontal, 16)
    }
  }
}

struct Prominent: ViewModifier {
  func body(content: Content) -> some View {
    if #available(iOS 26.0, *) {
      content.buttonStyle(.glassProminent)
    } else {
      content.buttonStyle(.borderedProminent).buttonBorderShape(.roundedRectangle(radius: 14))
    }
  }
}

struct Pill: ViewModifier {
  func body(content: Content) -> some View {
    if #available(iOS 26.0, *) {
      content.buttonStyle(.glass)
    } else {
      content.buttonStyle(.bordered).buttonBorderShape(.capsule)
    }
  }
}
