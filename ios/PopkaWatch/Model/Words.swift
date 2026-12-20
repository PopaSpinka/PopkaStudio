// Words.swift — the few texts the model and the link say themselves (the rest are the screens'): English here; an app
// that embeds this folder sets its own at launch, before AppModel and WatchLink are made.
import Foundation

struct Words {
  var tapToUpdate = "Tap your watch to update it"
  var noAnswer = "The watch didn’t answer. Tap its screen to wake it, then tap Connect again."
  var unpaired = "The watch was unpaired. To link it again: on the watch open Phone and tap Pair."
  var othersWatch = "This watch is paired with another phone. On the watch open Phone, tap Unpair, then Pair."
  var lowTitle: (Int) -> String = { "PopkaWatch battery \($0) %" }
  var lowBody: (Int?) -> String = { h in h.map { "About \($0) h left — time to charge it." } ?? "Time to charge it." }

  @MainActor static var now = Words()
}
