// CitiesView.swift — the watch's weather cities (up to 6, as the watch keeps): search (Open-Meteo's geocoding), add,
// remove, reorder; "Use my location" puts the phone's place first.
import SwiftUI

struct CitiesView: View {
  @Environment(AppModel.self) private var model
  @State private var query = ""
  @State private var results: [Place] = []
  @State private var searching = false
  @State private var searchFailed = false
  @State private var locating = false
  @State private var locator = Locator()

  var body: some View {
    @Bindable var model = model
    List {
      if !query.trimmingCharacters(in: .whitespaces).isEmpty {
        Section {
          if results.isEmpty {
            Text(searching ? "Searching…" : searchFailed ? "No network" : "No city called “\(query.trimmingCharacters(in: .whitespaces))”")
              .foregroundStyle(.secondary)
          }
          ForEach(results) { p in
            HStack {
              VStack(alignment: .leading, spacing: 2) {
                Text(p.city.name)
                Text([p.area, String(format: "%.2f, %.2f", p.city.lat, p.city.lon)].filter { !$0.isEmpty }.joined(separator: " · "))
                  .font(.footnote).foregroundStyle(.secondary)
              }
              Spacer()
              if model.watchCities.contains(where: { $0.key == p.city.key }) {
                Image(systemName: "checkmark").foregroundStyle(.green)
              } else {
                Button {
                  add(p.city)
                } label: {
                  Image(systemName: "plus.circle.fill").font(.title2)
                }
                .buttonStyle(.borderless)
                .disabled(model.roomForCities == 0)
                .accessibilityLabel("Add \(p.city.name)")
              }
            }
          }
        } header: {
          Text("Results")
        } footer: {
          if model.roomForCities == 0 { Text("The watch keeps 6 cities. Remove one to add another.") }
        }
      } else {
        Section {
          if model.useLocation {
            HStack {
              Image(systemName: "location.fill").foregroundStyle(Palette.tint)
              if let h = model.here {
                row(h, subtitle: "Where the phone is")
              } else {
                Text(locating ? "Finding where you are…" : "Location not allowed").foregroundStyle(.secondary)
                Spacer()
              }
            }
          }
          ForEach(model.cities, id: \.self) { c in row(c, subtitle: nil) }
            .onDelete { model.cities.remove(atOffsets: $0) }
            .onMove { model.cities.move(fromOffsets: $0, toOffset: $1) }
          if model.watchCities.isEmpty {
            Text("No cities yet. Search above.").foregroundStyle(.secondary)
          }
        } header: {
          Text("On the watch · \(model.watchCities.count) of \(Link.maxCities)")
        } footer: {
          Text("The watch shows them in this order. Weather comes from Open-Meteo through the phone.")
        }

        Section {
          Toggle(isOn: Binding(get: { model.useLocation }, set: { on in
            model.useLocation = on
            if on { locate() }
          })) {
            Label("Use my location", systemImage: "location.fill")
          }
        }
      }
    }
    .navigationTitle("Cities")
    .searchable(text: $query, placement: .navigationBarDrawer(displayMode: .always), prompt: "Search city")
    .autocorrectionDisabled()
    .toolbar { if query.isEmpty && !model.cities.isEmpty { EditButton() } }
    .task(id: query) { await search() }
    .task { if model.useLocation && model.here == nil { locate() } }
  }

  private func row(_ c: WatchCity, subtitle: String?) -> some View {
    let w = model.weatherOf(c)
    return HStack(spacing: 10) {
      VStack(alignment: .leading, spacing: 2) {
        Text(c.name).lineLimit(1)
        if let w {
          Text((subtitle.map { "\($0) · " } ?? "") + "\(Sky.words(w.code)) · H \(Fmt.temp(w.dayMax.first ?? nil, fahrenheit: model.fahrenheit)) L \(Fmt.temp(w.dayMin.first ?? nil, fahrenheit: model.fahrenheit))")
            .font(.footnote).foregroundStyle(.secondary).lineLimit(1)
        } else if let subtitle {
          Text(subtitle).font(.footnote).foregroundStyle(.secondary)
        }
      }
      Spacer()
      if let w {
        Image(systemName: Sky.symbol(w.code)).symbolRenderingMode(.multicolor)
        Text(Fmt.temp(w.now, fahrenheit: model.fahrenheit)).font(.num(24)).foregroundStyle(Palette.warm).monospacedDigit()
      }
    }
  }

  private func add(_ c: WatchCity) {
    guard model.roomForCities > 0 else { return }
    model.cities.append(c)
    query = ""
    Task { await model.refresh() }
  }

  private func search() async {
    let q = query.trimmingCharacters(in: .whitespaces)
    guard q.count >= 2 else { results = []; return }
    try? await Task.sleep(for: .milliseconds(300))  // (typing: one request when the fingers stop)
    guard !Task.isCancelled else { return }
    searching = true
    defer { searching = false }
    do {
      let r = try await OpenMeteo.search(q)
      guard !Task.isCancelled else { return }
      results = r
      searchFailed = false
    } catch {
      if !Task.isCancelled { results = []; searchFailed = true }
    }
  }

  private func locate() {
    locating = true
    locator.locate { c in
      locating = false
      if let c {
        model.here = c
        Task { await model.refresh() }
      }
    }
  }
}
