# PopkaWatch for iPhone

[Main page](../README.md) · [Русский](iphone-app.ru.md)

The app sends the weather of your cities and the exact time to the watch over Bluetooth, and shows the watch's battery on the phone. The watch doesn't need Wi-Fi for this.

It works with the AMOLED 2.06 and the round AMOLED 1.75 (-B, -G). On the 1.75C it hasn't been tried yet.

## What you need

- A Mac with [Xcode](https://apps.apple.com/app/xcode/id497799835) 16 or newer and [PopkaStudio](install.md).
- An iPhone with iOS 18 or newer.
- An Apple ID. A free one is enough.

The app isn't in the App Store: you build it on your Mac, for yourself.

## Put the app on the iPhone

1. In Xcode, open `ios/PopkaWatch.xcodeproj` from PopkaStudio's folder.
2. Choose the **PopkaWatch** target → **Signing & Capabilities** → **Team** and pick your Apple ID. If it isn't in the list, press **Add an Account…**
3. Plug in the iPhone, choose it at the top of Xcode and press **Run** (▶).
4. The first time, open **Settings → General → VPN & Device Management** on the iPhone and trust your certificate. Turn on **Developer Mode** if the iPhone asks for it.

With a free Apple ID the app works for 7 days. After that press **Run** again, your settings stay.

## Connect the watch

1. In PopkaStudio, open the watch's project, turn on **System → App** and press **Load**. In PopkaWatch from the YouTube tab it is on already.
2. On the watch, open **Phone** in the gallery and tap **Pair**.
3. Open the app on the iPhone. It finds the watch by itself.

Leave the app in the background. If you swipe it away, the watch may not reach the phone until you open it again.

The watch connects for a moment and turns Bluetooth off again: when you wake it, every 15 minutes in Always On and once an hour while it lies dark. To get fresh weather right away, tap the watch.

## Ask by voice (experimental)

On the AMOLED 2.06 you can hold a finger on the watch face and ask a question. The app sends the sound to [Soniox](https://soniox.com), which turns it into text. A language model in [Ollama](https://ollama.com) on your computer answers, and the answer appears on the watch.

You need your own Soniox key, and Ollama on the same Wi-Fi as the phone. Both are set by two small files in the app, `soniox.key` and `agent.json`: the first lines of `ios/PopkaWatch/Model/Voice.swift` show how to put them there. In PopkaStudio, add **App → Agent**.
