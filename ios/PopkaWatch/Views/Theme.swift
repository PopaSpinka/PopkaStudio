// Theme.swift — the app's look (studio/web/mockups/iphone-app.html, variant A): iOS dark mode with the watch's colours
// (warm white numbers, steps coral as on the face) and the watch's font, Google Sans Flex with round ends, for numbers.
import SwiftUI
import UIKit

extension Color {
  init(hex: UInt32) {
    self.init(red: Double(hex >> 16 & 0xFF) / 255, green: Double(hex >> 8 & 0xFF) / 255, blue: Double(hex & 0xFF) / 255)
  }
}

enum Palette {
  static let tint = Color(hex: 0x78AAFF)
  static let warm = Color(hex: 0xFFF8EE)
  static let steps = Color(hex: 0xFF8A80)
  static let battery = Color(hex: 0x6DD58C)
  static let mid = Color(hex: 0xFFC979)
  static let weather = Color(hex: 0x8FC1FF)
  static let card = Color(hex: 0x1C1C1E)
  static let face = Color(hex: 0x9E9E9E)
  static let pill = Color(hex: 0x2D2F2F)

  static func battery(_ pct: Int?, charging: Bool) -> Color {
    guard let pct else { return .secondary }
    return charging || pct > 50 ? battery : pct > 20 ? mid : steps
  }
}

// Google Sans Flex at the watch's settings: numbers wght 660, words wght 620 wdth 104, ROND 100 (CLAUDE.md). Each
// size is made once and kept: a variable font made anew on every redraw is a new font to CoreText — its glyphs are
// computed again each time (ApplyVariationsToGlyph in the profile), slow on an A12
@MainActor
enum GSF {
  private static var made: [String: Font] = [:]
  static func font(_ size: CGFloat, weight: CGFloat, width: CGFloat) -> Font {
    let s = (size * 2).rounded() / 2  // (half points: the watch drawing's sizes come scaled)
    let key = "\(s)/\(weight)/\(width)"
    if let f = made[key] { return f }
    let f = Font(ui(s, weight: weight, width: width))
    made[key] = f
    return f
  }
  private static func tag(_ s: String) -> Int { s.unicodeScalars.reduce(0) { $0 << 8 | Int($1.value) } }
  private static func ui(_ size: CGFloat, weight: CGFloat, width: CGFloat) -> UIFont {
    let axes: [Int: CGFloat] = [tag("wght"): weight, tag("wdth"): width, tag("ROND"): 100, tag("opsz"): min(max(size, 6), 144)]
    let d = UIFontDescriptor(fontAttributes: [
      .name: "GoogleSansFlex-Regular",
      UIFontDescriptor.AttributeName(rawValue: kCTFontVariationAttribute as String): axes,
    ])
    return UIFont(descriptor: d, size: size)
  }
}

@MainActor
extension Font {
  static func num(_ size: CGFloat) -> Font { GSF.font(size, weight: 660, width: 100) }
  static func word(_ size: CGFloat) -> Font { GSF.font(size, weight: 620, width: 104) }
}

// Cards: 18 pt corners on iOS 18, 26 on iOS 26 (its rounder look)
var cardCorner: CGFloat {
  if #available(iOS 26.0, *) { return 26 }
  return 18
}

struct CardBackground: ViewModifier {
  func body(content: Content) -> some View {
    content
      .padding(16)
      .frame(maxWidth: .infinity, alignment: .leading)
      .background(Palette.card, in: RoundedRectangle(cornerRadius: cardCorner, style: .continuous))
  }
}

extension View {
  func card() -> some View { modifier(CardBackground()) }
}

// A settings icon: a symbol on a coloured rounded square
struct IconTile: View {
  var symbol: String
  var color: Color
  var size: CGFloat = 29
  var body: some View {
    Image(systemName: symbol)
      .font(.system(size: size * 0.55, weight: .semibold))
      .foregroundStyle(.white)
      .frame(width: size, height: size)
      .background(color, in: RoundedRectangle(cornerRadius: size * 0.26, style: .continuous))
  }
}

// The watch as a glyph (a tall rounded screen with straps) — for the settings row and the nearby list
struct WatchGlyph: View {
  var size: CGFloat = 29
  var round = false  // the 1.75C/G (the report's 'B')
  var body: some View {
    ZStack {
      RoundedRectangle(cornerRadius: size * 0.26, style: .continuous).fill(Color(hex: 0x3A3A3C))
      VStack(spacing: 0) {
        Rectangle().fill(.white.opacity(0.9)).frame(width: size * 0.3, height: size * 0.1)
        if round {
          Circle().strokeBorder(.white, lineWidth: max(1.5, size * 0.07)).frame(width: size * 0.5, height: size * 0.5)
        } else {
          RoundedRectangle(cornerRadius: size * 0.12, style: .continuous)
            .strokeBorder(.white, lineWidth: max(1.5, size * 0.07))
            .frame(width: size * 0.44, height: size * 0.52)
        }
        Rectangle().fill(.white.opacity(0.9)).frame(width: size * 0.3, height: size * 0.1)
      }
    }
    .frame(width: size, height: size)
  }
}

struct Ring: View {
  var value: Double  // 0…1
  var color: Color
  var track: Color = .white.opacity(0.13)
  var line: CGFloat
  var body: some View {
    ZStack {
      Circle().stroke(track, lineWidth: line)
      Circle().trim(from: 0, to: min(max(value, 0), 1))
        .stroke(color, style: StrokeStyle(lineWidth: line, lineCap: .round))
        .rotationEffect(.degrees(-90))
    }
    .padding(line / 2)
  }
}

struct Meter: View {
  var value: Double
  var color: Color
  var body: some View {
    GeometryReader { g in
      ZStack(alignment: .leading) {
        Capsule().fill(.white.opacity(0.1))
        Capsule().fill(color).frame(width: g.size.width * min(max(value, 0), 1))
      }
    }
    .frame(height: 6)
  }
}

struct SignalBars: View {
  var rssi: Int
  var body: some View {
    let n = rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1
    HStack(alignment: .bottom, spacing: 1.6) {
      ForEach(0..<4, id: \.self) { i in
        RoundedRectangle(cornerRadius: 1).fill(i < n ? Color.primary : Color.primary.opacity(0.22))
          .frame(width: 3.6, height: 4 + CGFloat(i) * 3.2)
      }
    }
  }
}

// Words for numbers, the watch's way: 6,233 · 7 h 32 m · 3 min ago
enum Fmt {
  static let en = Locale(identifier: "en_US")
  static func steps(_ n: Int) -> String { n.formatted(.number.locale(en)) }

  static func ago(_ d: Date, now: Date = Date()) -> String {
    let s = max(0, now.timeIntervalSince(d))
    if s < 60 { return "just now" }
    if s < 3600 { return "\(Int(s / 60)) min ago" }
    if s < 86400 { return "\(Int(s / 3600)) h ago" }
    return "\(Int(s / 86400)) d ago"
  }

  static func span(_ s: TimeInterval) -> String {
    let m = Int(max(0, s) / 60)
    if m < 60 { return "\(m) m" }
    if m < 1440 { return "\(m / 60) h \(m % 60) m" }
    return "\(m / 1440) d \(m % 1440 / 60) h"
  }

  static func temp(_ c: Double?, fahrenheit: Bool) -> String {
    guard let c else { return "--" }
    let v = Int((fahrenheit ? c * 9 / 5 + 32 : c).rounded())
    return (v < 0 ? "\u{2212}" : "") + "\(abs(v))°"
  }
}

// A short note at the bottom that fades by itself (model.hint): "Tap your watch to update it"
struct HintToast: View {
  @Environment(AppModel.self) private var model

  var body: some View {
    ZStack {
      if let h = model.hint {
        Label(h, systemImage: "hand.tap.fill")
          .font(.subheadline.weight(.medium))
          .padding(.horizontal, 18)
          .padding(.vertical, 12)
          .background(.regularMaterial, in: Capsule())
          .overlay(Capsule().strokeBorder(.white.opacity(0.08)))
          .shadow(color: .black.opacity(0.4), radius: 14, y: 4)
          .padding(.bottom, 8)
          .transition(.move(edge: .bottom).combined(with: .opacity))
      }
    }
    .animation(.spring(duration: 0.4), value: model.hint)
    .allowsHitTesting(false)
    .onChange(of: model.hint) { _, h in
      if let h { AccessibilityNotification.Announcement(h).post() }
    }
  }
}
