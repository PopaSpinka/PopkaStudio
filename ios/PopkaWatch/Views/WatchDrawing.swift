// WatchDrawing.swift — the watch drawn at 1:1 and scaled: the 2.06 (case 450 × 542, glass 410 × 502 with its R114
// corners) or, when its report says round ('B'), the 1.75C/G (case ⌀ 506, glass ⌀ 466); the date, the time and the
// Steps pill as on its face. `width` is the case's width either way. `wide` lays the 2.06 down (case 542 × 450, glass
// 502 × 410 — the main screen's cover, mockup iphone-cover.html variant 5); `battery` puts the charge in the pill
// instead of the steps.
import SwiftUI

struct WatchDrawing: View {
  @Environment(AppModel.self) private var model
  var width: CGFloat
  var steps: Int?    // nil — no pill
  var goal = 10000
  var dimmed = false
  var wide = false
  var battery: Int?  // the pill shows the charge (a ring of `batteryColor`) instead of the steps
  var batteryColor = Palette.battery

  private static let time: DateFormatter = {
    let f = DateFormatter()
    f.locale = Locale(identifier: "en_US_POSIX")
    f.dateFormat = "HH:mm"
    return f
  }()
  private static let day: DateFormatter = {
    let f = DateFormatter()
    f.locale = Locale(identifier: "en_US_POSIX")
    f.dateFormat = "EEE d MMM"
    return f
  }()

  var body: some View {
    if model.report?.round == true { roundBody } else if wide { wideBody } else { rectBody }
  }

  private var roundBody: some View {
    let k = width / 506
    return ZStack {
      Circle().fill(Color(hex: 0x1B1C20))
        .overlay(Circle().strokeBorder(Color(hex: 0x34353A), lineWidth: max(1, 3 * k)))
      glass(model.now, k, top: 70, pill: 300)
        .frame(width: 466 * k, height: 466 * k)
        .clipShape(Circle())
    }
    .frame(width: width, height: width)
    .saturation(dimmed ? 0 : 1)
    .opacity(dimmed ? 0.55 : 1)
    .accessibilityHidden(true)
  }

  private var rectBody: some View {
    let k = width / 450
    return ZStack(alignment: .topLeading) {
        RoundedRectangle(cornerRadius: 134 * k, style: .continuous)
          .fill(Color(hex: 0x1B1C20))
          .overlay(RoundedRectangle(cornerRadius: 134 * k, style: .continuous).strokeBorder(Color(hex: 0x34353A), lineWidth: max(1, 3 * k)))
        glass(model.now, k)
          .frame(width: 410 * k, height: 502 * k)
          .clipShape(RoundedRectangle(cornerRadius: 114 * k, style: .continuous))
          .offset(x: 20 * k, y: 20 * k)
      }
      .frame(width: width, height: 542 * k)
      .saturation(dimmed ? 0 : 1)
      .opacity(dimmed ? 0.55 : 1)
      .accessibilityHidden(true)
  }

  private var wideBody: some View {
    let k = width / 542
    return ZStack(alignment: .topLeading) {
        RoundedRectangle(cornerRadius: 134 * k, style: .continuous)
          .fill(LinearGradient(colors: [Color(hex: 0x2A2B30), Color(hex: 0x141518)], startPoint: .topLeading, endPoint: .bottomTrailing))
          .overlay(RoundedRectangle(cornerRadius: 134 * k, style: .continuous).strokeBorder(Color(hex: 0x34353A), lineWidth: max(1, 3 * k)))
        glass(model.now, k, top: 46, pill: 270)
          .frame(width: 502 * k, height: 410 * k)
          .clipShape(RoundedRectangle(cornerRadius: 114 * k, style: .continuous))
          .offset(x: 20 * k, y: 20 * k)
      }
      .frame(width: width, height: 450 * k)
      .saturation(dimmed ? 0 : 1)
      .opacity(dimmed ? 0.55 : 1)
      .accessibilityHidden(true)
  }

  private func glass(_ now: Date, _ k: CGFloat, top: CGFloat = 58, pill: CGFloat = 318) -> some View {
    ZStack(alignment: .top) {
      Color.black
      Text(Self.day.string(from: now))
        .font(.word(31 * k)).foregroundStyle(Palette.face)
        .offset(y: top * k)
      Text(Self.time.string(from: now))
        .font(.num(128 * k)).foregroundStyle(Palette.warm).monospacedDigit()
        .offset(y: (top + 42) * k)
      if let battery {
        HStack(spacing: 16 * k) {
          Ring(value: Double(battery) / 100, color: batteryColor, track: Color(hex: 0x4A4C52), line: 8 * k)
            .frame(width: 68 * k, height: 68 * k)
          Text("\(battery)%").font(.num(48 * k)).foregroundStyle(Palette.warm).monospacedDigit().lineLimit(1)
        }
        .padding(.leading, 26 * k)
        .frame(width: 270 * k, height: 96 * k, alignment: .leading)
        .background(Palette.pill, in: Capsule())
        .offset(y: pill * k)
      } else if let steps {
        HStack(spacing: 16 * k) {
          ZStack {
            Ring(value: Double(steps) / Double(max(goal, 1)), color: Palette.steps, track: Color(hex: 0x4A4C52), line: 8 * k)
            Image(systemName: "shoe.fill").font(.system(size: 26 * k)).foregroundStyle(Palette.steps)
          }
          .frame(width: 68 * k, height: 68 * k)
          Text(Fmt.steps(steps)).font(.num(48 * k)).foregroundStyle(Palette.warm).lineLimit(1).minimumScaleFactor(0.6)
        }
        .padding(.leading, 16 * k)
        .frame(width: 270 * k, height: 96 * k, alignment: .leading)
        .background(Palette.pill, in: Capsule())
        .offset(y: pill * k)
      }
    }
  }
}

#Preview {
  WatchDrawing(width: 200, steps: 6233).padding().background(.black).environment(AppModel())
}
