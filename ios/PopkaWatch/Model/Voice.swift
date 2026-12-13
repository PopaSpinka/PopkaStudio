// Voice.swift — the Agent's question by voice (7 Dec 2026; the watch's side: firmware/PopkaWatch/voice.h). A hold on the
// watch face turns its microphones on and the watch makes a visit with two more characteristics: Link.voice (it
// notifies the voice) and Link.text (the phone writes the words back). This file: the voice → Soniox's real-time
// speech-to-text (a WebSocket, stt-rt-v6) → the words, as they are guessed, back to the watch.
//
// English always (12 Dec 2026, the user): Soniox translates the speech into English on the way (one-way translation,
// target en). Its tokens: 'original' — the Russian as spoken, 'translation' — its English (a phrase at a time, final,
// right after the phrase's original turns final), 'none' — English already spoken. The watch gets the English that is
// ready + the Russian not yet translated as the guessed tail, so words still show while one speaks; the question to
// the model is English only. Measured on the Mac: the translation ends 0.1–0.15 s after the plain transcript.
// No Russian on the watch (12 Dec, the user): Soniox's English comes only when a phrase ends (forcing 'finalize' more
// often makes it translate scraps — nonsense), so while a phrase is spoken its Russian goes to the Mac's model for a
// draft in English (~0.3–0.4 s a call, one at a time), shown as the guessed tail and replaced by Soniox's English when
// the phrase ends. The drafts are dropped at the let-go, so the answer doesn't wait for them. No agent.json — the
// Russian shows as before.
//
// The voice packets: 'S' [rate u16] [codec 1 — IMA ADPCM] · 'a' [seq u16] [predictor i16] [index u8] [nibbles, the low
// one first] · 'E' [packets u16] · 'P' — a finger pressed (Soniox opened now) · 'C' — dropped (a tap after all, or the
// Agent left). Each 'a' decodes alone. The messages to the watch (in pieces [index, count]):
// 'Q' [final bytes u16] [UTF-8] — the question so far · 'F' — it is final · 'A' [UTF-8] — more of the answer · 'Z' — the
// answer is whole · 'X' [UTF-8] — it failed.
//
// The Soniox key: the file Documents/soniox.key (put there over the cable — never in the app's code or in git):
// `xcrun devicectl device copy to --device … --domain-type appDataContainer --domain-identifier
// com.popaspinka.PopkaWatch --source soniox.key --destination Documents/soniox.key`. Each session is logged to
// Documents/voice.txt (timings, packets, the words).
//
// The answer (7 Dec 2026, a trial): a language model on the user's Mac in Ollama, on the same Wi-Fi — the file
// Documents/agent.json {"url": "http://<mac>.local:11434", "model": "gemma3:4b"} (put there over the cable like the
// key). No file — the old placeholder. Its words stream to the watch as they come; short, to fit the watch's lines.
import Foundation

@MainActor
final class VoiceSession {
  private let send: (Data) -> Void
  private var ws: URLSessionWebSocketTask?
  private var rate = 16000
  private var finalText = ""
  private var guess = ""
  private var untranslated = ""  // (the final Russian whose English hasn't come yet)
  private var ruNow = "", enGuess = ""  // (the Russian not yet in English; the English still guessed)
  private var draft = "", draftFor = "", phrase = 0  // (the model's English for ruNow, and for what; phrase: Soniox's count)
  private var drafting: Task<Void, Never>?
  private lazy var agent = Agent.load()
  private var packets = 0, lost = 0, nextSeq = 0, samples = 0
  private var ended = false, finished = false
  private(set) var closed = false
  private(set) var began = false  // the watch's 'S' came
  private let t0 = Date()
  private var firstWords: Double?
  private var log: [String] = []

  init(send: @escaping (Data) -> Void) { self.send = send }

  private var ms: Int { Int(Date().timeIntervalSince(t0) * 1000) }
  func note(_ s: String) { log.append("\(ms) ms  \(s)") }

  // A packet from the watch's voice characteristic
  func packet(_ p: [UInt8]) {
    guard let kind = p.first else { return }
    switch kind {
    case UInt8(ascii: "S") where p.count >= 4:
      let r = Int(p[1]) | Int(p[2]) << 8
      began = true
      note("voice begins: \(r) Hz, codec \(p[3])\(ws != nil ? " (Soniox opened \(ms - opened) ms before)" : "")")
      if ws == nil || r != rate {  // (opened ahead at another rate: again at this one)
        ws?.cancel(with: .normalClosure, reason: nil)
        ws = nil
        rate = r
        open()
      }
    case UInt8(ascii: "a") where p.count > 6:
      let seq = Int(p[1]) | Int(p[2]) << 8
      if seq != nextSeq { lost += (seq - nextSeq) & 0xFFFF }
      nextSeq = (seq + 1) & 0xFFFF
      packets += 1
      let pcm = Adpcm.decode(p, from: 3)
      samples += pcm.count / 2
      ws?.send(.data(pcm)) { _ in }
    case UInt8(ascii: "E"):
      note("the finger let go: \(packets) packets, \(lost) lost, \(String(format: "%.1f", Double(samples) / Double(rate))) s of voice")
      ended = true
      ws?.send(.string("")) { _ in }  // (the end of the voice: Soniox sends the rest, then finished)
      if ws == nil { fail("No Soniox key in the app.") }
    default: break
    }
  }

  func cancel(_ why: String = "the watch went away") {
    if !closed { note("cancelled (\(why))") }
    close()
  }

  // A finger pressed on the watch ('P', 0.12 s): Soniox's stream opened now — its TLS and its start (~0.4 s) no longer
  // wait for the voice, which comes at the hold (0.45 s) (7 Dec 2026)
  private var opened = 0
  func prepare() {
    guard ws == nil, !closed else { return }
    opened = ms
    open()
  }

  private func open() {
    guard let key = Self.key() else { return fail("No Soniox key in the app.") }
    let t = URLSession.shared.webSocketTask(with: URL(string: "wss://stt-rt.soniox.com/transcribe-websocket")!)
    ws = t
    t.resume()
    let cfg: [String: Any] = [
      "api_key": key, "model": "stt-rt-v6", "audio_format": "pcm_s16le", "sample_rate": rate, "num_channels": 1,
      "language_hints": ["ru", "en"], "translation": ["type": "one_way", "target_language": "en"],
    ]
    let json = String(data: try! JSONSerialization.data(withJSONObject: cfg), encoding: .utf8)!
    t.send(.string(json)) { [weak self] e in
      if let e { Task { @MainActor in self?.fail("Soniox: \(e.localizedDescription)") } }
    }
    receive()
  }

  private func receive() {
    ws?.receive { [weak self] r in
      Task { @MainActor in
        guard let self, !self.closed else { return }
        switch r {
        case .failure(let e):
          if !self.finished { self.fail("Soniox: \(e.localizedDescription)") }
        case .success(let m):
          let s: String? = switch m {
          case .string(let s): s
          case .data(let d): String(data: d, encoding: .utf8)
          @unknown default: nil
          }
          if let s { self.took(s) }
          if !self.closed { self.receive() }
        }
      }
    }
  }

  private func took(_ s: String) {
    guard let o = try? JSONSerialization.jsonObject(with: Data(s.utf8)) as? [String: Any] else { return }
    if let code = o["error_code"] as? Int {
      return fail("Soniox \(code): \(o["error_message"] as? String ?? "error")")
    }
    var ru = "", en = ""
    for t in o["tokens"] as? [[String: Any]] ?? [] {
      guard let text = t["text"] as? String, !text.hasPrefix("<") else { continue }  // (<end>, <fin>: its marks)
      let final = t["is_final"] as? Bool == true
      switch t["translation_status"] as? String {
      case "original": if final { untranslated += text } else { ru += text }
      case "translation":
        if !untranslated.isEmpty { untranslated = ""; phrase += 1; draft = ""; draftFor = "" }
        if final { finalText += text } else { en += text }
      default: if final { finalText += text } else { en += text }
      }
    }
    ruNow = untranslated + ru
    enGuess = en
    if ruNow.isEmpty { draft = ""; draftFor = "" }
    show(force: !(o["tokens"] as? [Any] ?? []).isEmpty)
    if !finished { redraft() }
    if o["finished"] as? Bool == true {
      finished = true
      drafting?.cancel()
      finalText += untranslated  // (a phrase whose English never came: better Russian than lost; the model answers in English)
      untranslated = ""
      let q = finalText.trimmingCharacters(in: .whitespaces)
      note("final: «\(q)»")
      question(q, final: q.utf8.count)
      send(Data([UInt8(ascii: "F")]))
      if q.isEmpty {
        fail("Didn't catch that.")
      } else if let a = Agent.load() {
        ws?.cancel(with: .normalClosure, reason: nil)
        ws = nil
        ask(a, q)
      } else {
        answer("Heard you. The agent isn't connected yet — its answer will appear here.")
      }
    }
  }

  // The question so far to the watch: the English that is final + the guessed tail (the draft for the Russian)
  private func show(force: Bool) {
    let tail = agent == nil ? ruNow : (draft.isEmpty ? "" : " " + draft)
    let g = tail + enGuess
    guard g != guess || force else { return }
    guess = g
    let whole = (finalText + guess).trimmingCharacters(in: .whitespaces)
    if !whole.isEmpty && firstWords == nil { firstWords = Double(ms); note("first words") }
    question(whole, final: finalText.trimmingCharacters(in: .whitespaces).utf8.count)
  }

  // One draft at a time for the Russian not yet in English; its answer counts only within the same phrase
  private func redraft() {
    guard let a = agent, drafting == nil, !closed, !finished else { return }
    let ru = ruNow.trimmingCharacters(in: .whitespaces)
    guard !ru.isEmpty, ru != draftFor else { return }
    let p = phrase
    drafting = Task { [weak self] in
      let en = try? await a.draft(ru)
      guard let self else { return }
      self.drafting = nil
      guard !self.closed, !self.finished, !Task.isCancelled else { return }
      if let en, !en.isEmpty, p == self.phrase, !self.ruNow.isEmpty {
        self.draft = en
        self.draftFor = ru
        self.show(force: false)
      }
      self.redraft()
    }
  }

  // The model's answer, streamed: pieces gathered and sent every ~80 ms, then 'Z'
  private func ask(_ a: Agent, _ q: String) {
    note("asking \(a.model)")
    Task { [weak self] in
      var pending = "", total = "", last = Date(), first = true
      do {
        for try await piece in a.stream(q) {
          guard let self, !self.closed else { return }
          if first { first = false; self.note("first answer words") }
          pending += piece
          total += piece
          if total.count >= Agent.most { break }
          if Date().timeIntervalSince(last) > 0.08, !pending.isEmpty {
            self.send(Data([UInt8(ascii: "A")] + Array(pending.utf8)))
            pending = ""; last = Date()
          }
        }
        guard let self, !self.closed else { return }
        if total.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty { return self.fail("The model said nothing.") }
        if !pending.isEmpty { self.send(Data([UInt8(ascii: "A")] + Array(pending.utf8))) }
        self.send(Data([UInt8(ascii: "Z")]))
        self.note("answered: «\(total.trimmingCharacters(in: .whitespacesAndNewlines))»")
        self.close()
      } catch {
        self?.fail("Mac: \(error.localizedDescription)")
      }
    }
  }

  private func question(_ text: String, final: Int) {
    var b = [UInt8(ascii: "Q"), UInt8(final & 0xFF), UInt8(final >> 8 & 0xFF)]
    b += Array(text.utf8.prefix(640))
    send(Data(b))
  }

  private func answer(_ text: String) {
    send(Data([UInt8(ascii: "A")] + Array(text.utf8)))
    send(Data([UInt8(ascii: "Z")]))
    note("answered")
    close()
  }

  private func fail(_ why: String) {
    guard !closed else { return }
    note("failed: \(why)")
    send(Data([UInt8(ascii: "X")] + Array(why.utf8.prefix(90))))
    close()
  }

  private func close() {
    guard !closed else { return }
    closed = true
    drafting?.cancel()
    ws?.cancel(with: .normalClosure, reason: nil)
    ws = nil
    guard began else { return }  // (a tap after all: nothing worth the log)
    let head = "=== \(DevFiles.stamp(t0)) ===\n"
    DevFiles.addText(head + log.joined(separator: "\n") + "\n\n", to: "voice.txt")
  }

  static func key() -> String? {
    guard let s = try? String(contentsOf: DevFiles.url("soniox.key"), encoding: .utf8) else { return nil }
    let k = s.trimmingCharacters(in: .whitespacesAndNewlines)
    return k.isEmpty ? nil : k
  }
}

// The language model on the Mac (Ollama's /api/chat, streamed; no thinking)
struct Agent {
  let url: URL
  let model: String
  static let most = 160  // (characters: the watch shows ~5 lines of the answer)
  static let system = "You are a voice assistant on a small watch. Always answer in English, whatever the language "
    + "of the question, in one or two short sentences, no longer than 100 characters. No lists, markdown, emoji or "
    + "preamble. If you don't know, say so briefly."

  static func load() -> Agent? {
    guard let d = try? Data(contentsOf: DevFiles.url("agent.json")),
          let o = try? JSONSerialization.jsonObject(with: d) as? [String: Any],
          let u = (o["url"] as? String).flatMap(URL.init(string:)) else { return nil }
    return Agent(url: u, model: o["model"] as? String ?? "gemma3:4b")
  }

  static let drafter = "Translate the user's Russian speech fragment into English. It may be cut mid-sentence: translate "
    + "only what is there, do not finish it. Output only the English."

  // A quick English draft of a piece of Russian speech (one call, not streamed: ~0.3–0.4 s on the Mac's gemma3:4b)
  func draft(_ ru: String) async throws -> String {
    var r = URLRequest(url: url.appending(path: "api/chat"), timeoutInterval: 3)
    r.httpMethod = "POST"
    r.setValue("application/json", forHTTPHeaderField: "Content-Type")
    let body: [String: Any] = [
      "model": model, "stream": false, "keep_alive": "24h",
      "messages": [["role": "system", "content": Self.drafter], ["role": "user", "content": ru]],
      "options": ["num_predict": 60, "temperature": 0],
    ]
    r.httpBody = try JSONSerialization.data(withJSONObject: body)
    let (d, _) = try await URLSession.shared.data(for: r)
    let o = try JSONSerialization.jsonObject(with: d) as? [String: Any]
    let c = (o?["message"] as? [String: Any])?["content"] as? String ?? ""
    return c.trimmingCharacters(in: CharacterSet.whitespacesAndNewlines.union(CharacterSet(charactersIn: "\"«»")))
  }

  func stream(_ q: String) -> AsyncThrowingStream<String, Error> {
    AsyncThrowingStream { go in
      let t = Task {
        do {
          var r = URLRequest(url: url.appending(path: "api/chat"), timeoutInterval: 20)
          r.httpMethod = "POST"
          r.setValue("application/json", forHTTPHeaderField: "Content-Type")
          let body: [String: Any] = [
            "model": model, "stream": true, "keep_alive": "24h",
            "messages": [["role": "system", "content": Self.system], ["role": "user", "content": q]],
            "options": ["num_predict": 80, "temperature": 0.3],
          ]
          r.httpBody = try JSONSerialization.data(withJSONObject: body)
          let (bytes, resp) = try await URLSession.shared.bytes(for: r)
          if let h = resp as? HTTPURLResponse, h.statusCode != 200 { throw URLError(.badServerResponse) }
          for try await line in bytes.lines {
            guard let o = try? JSONSerialization.jsonObject(with: Data(line.utf8)) as? [String: Any] else { continue }
            if let e = o["error"] as? String { throw NSError(domain: "Ollama", code: 1, userInfo: [NSLocalizedDescriptionKey: e]) }
            if let c = (o["message"] as? [String: Any])?["content"] as? String, !c.isEmpty { go.yield(c) }
            if o["done"] as? Bool == true { break }
          }
          go.finish()
        } catch { go.finish(throwing: error) }
      }
      go.onTermination = { _ in t.cancel() }
    }
  }
}

// IMA ADPCM (the watch's voice.h coder)
enum Adpcm {
  static let step: [Int] = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
    27086, 29794, 32767]
  static let idx: [Int] = [-1, -1, -1, -1, 2, 4, 6, 8]

  // p[at...]: predictor i16, index u8, then the nibbles → 16-bit little-endian PCM
  static func decode(_ p: [UInt8], from at: Int) -> Data {
    var pred = Int(Int16(bitPattern: UInt16(p[at]) | UInt16(p[at + 1]) << 8))
    var index = min(88, Int(p[at + 2]))
    var out = [UInt8]()
    out.reserveCapacity((p.count - at - 3) * 4)
    for b in p[(at + 3)...] {
      for code in [Int(b & 0x0F), Int(b >> 4)] {
        let s = step[index]
        var diff = s >> 3
        if code & 4 != 0 { diff += s }
        if code & 2 != 0 { diff += s >> 1 }
        if code & 1 != 0 { diff += s >> 2 }
        pred += code & 8 != 0 ? -diff : diff
        pred = max(-32768, min(32767, pred))
        index = max(0, min(88, index + idx[code & 7]))
        let v = UInt16(bitPattern: Int16(pred))
        out.append(UInt8(v & 0xFF))
        out.append(UInt8(v >> 8))
      }
    }
    return Data(out)
  }
}
