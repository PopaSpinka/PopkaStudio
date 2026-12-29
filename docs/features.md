# What PopkaStudio can do

[Main page](../README.md) · [Русский](features.ru.md)

[Editor](#editor) · [Watch faces](#watch-faces) · [Apps](#apps) · [Maps](#maps) · [Quick settings](#quick-settings) · [Screen and buttons](#screen-and-buttons) · [Phone and home](#phone-and-home) · [Your own code](#your-own-code)

The studio shows only what fits the board you picked. The board pages say [what works where](boards.md).

## Editor

- **Layers.** Everything on the screen is a layer. Move it, resize it, change its colors, make as many copies as you like.
- **Links.** Connect screens with taps and swipes. **Map** shows all the screens and the links between them.
- **Try.** The whole watch runs in the browser, with the mouse as your finger.
- **Live.** Every change shows on the board as you make it.
- **Load.** PopkaStudio builds the firmware from your project and writes it to the board. A part you don't use isn't in the firmware at all.
- **Over Wi-Fi.** On the AMOLED 2.06 and 1.75C, Load and Live work without a cable too; on the LCD 1.85B, Load does.
- **It knows your board.** The dot next to the board's name is green when this project is on it, blue for PopkaStudio firmware from another project or version, yellow for someone else's. **Save its firmware** keeps a copy of what was there before you, and **Memory** shows how much room is left on the board.
- **English and Russian.** EN · RU on the start window switches the studio, **System → Language** switches the words on the watch.

## Watch faces

- **Clocks:** sixteen styles, from thin Hairline to Neon, Flip, LCD and Hands, plus a clock made of dots.
- **Around the clock:** dates, the week, steps, the battery and the weather, in a line or curved along the edge. Stars with meteors, and Popka the pixel parrot.
- **Weather widgets:** a huge temperature with the sky moving inside the digits, the next 12 hours as a curve, an old barometer, what to wear, a little weather buddy, pixel weather and the days ahead.
- **Twenty ready faces for the AMOLED 2.06 on its side:** Coil, Widgets, Sunrise, Orbits, Constellations, Cyberpunk, Terminal and more. Every part of them is a layer.
- **Change the face on the watch (AMOLED 2.06 on its side):** click the faces you want in **App → Watch faces**. On the watch, open **Gallery → Watch faces**, swipe and tap. The watch remembers your choice.
- **Dot watch face (AMOLED 2.06 on its side):** the same dots flow into the time, the date and the weather.
- **Agent:** an animated face for a voice assistant with twelve moods. Your own program can switch them with the `agent` command over USB.

## Apps

- **Gallery:** the list of apps, opened with a swipe up or from the side.
- **Weather** for up to six cities.
- **Timer (AMOLED 2.06):** saved timers as tiles, a dial for a new one, vibration at the end.
- **Pomodoro:** focus and break intervals, made by [YKatrechko](https://github.com/YKatrechko).
- **Music** and a voice **Recorder**, on boards with sound.
- **Steps, Battery, Power, Brightness** and **About**, with live data about the board itself.
- **3D Race (AMOLED 2.06 on its side):** a race against five cars. Tilt your hand to steer, touch the screen to brake.
- **Three snake games** that play themselves.
- **Vacuum:** a screen for a robot vacuum. It is a demo, no real robot is connected yet.
- **Video (7″ board):** clips from a microSD card, or straight from your computer over Wi-Fi with **Stream**. The **+** button converts a clip and writes it to the card; it needs [ffmpeg](https://ffmpeg.org).
- **Radio,** on boards with a speaker: internet stations from the [Radio Browser](https://www.radio-browser.info) catalog. [Whose stations these are](credits.md#radio-stations)

## Maps

For the AMOLED 1.75 and 1.75C, and for the 7″ board held wide. It is a demo ride so far: a car drives around central Manhattan by itself, and there is no GPS navigation yet.

- **Three views:** Road, Wide and Tilt, with the speed, the street and the next turn.
- **NFS mode:** only the streets and the route.
- **Eight themes:** Standard and Standard Day, Neon Blue, Roadster, Fallout, Cyberpunk, GTA 6 Night and GTA 6 Day. The view and the theme can be changed on the watch.
- **Three zooms:** tap the map for the next one.
- **Traffic lights and stop signs** (round boards) stand at the crossings of your route on the two closer zooms. A button in the quick settings turns them off.
- **Turns close together** are one long arrow on the road, so arrows never overlap.
- **On the 7″ board** the map has its own layout and runs at about 30 frames per second. Swipe up for the view and the theme, down for brightness and modes.
- **Every part is a layer:** the arrow, the route, the speed, the street name.

## Quick settings

Swipe down on the home screen for brightness, volume, Wi-Fi, Always On, lock and screen off. On the AMOLED 2.06 and the round boards you build this panel yourself: buttons and sliders anywhere inside the glass, their icons and colors, what a tap and a hold do, several pages. You can also rearrange it on the watch.

## Screen and buttons

- **Always On** with its own brightness.
- **Waking up** by a touch, a button or raising your wrist.
- **Side buttons:** you choose what they do.
- **Only on the AMOLED 2.06:**
  - the screen goes dark when the watch lies still;
  - cover it with your palm, and it switches to Always On;
  - a face of its own while it charges;
  - the whole interface in one color, by a schedule if you like;
  - a full restart from the Power screen.

## Phone and home

- **[PopkaWatch for iPhone](iphone-app.md)** sends the weather and the exact time to the watch over Bluetooth.
- **Presence:** the AMOLED 2.06 tells the house where you are over Bluetooth. An LCD 4B on the wall can listen for it and show who is home. Room trackers such as ESPresense hear it too.

## Your own code

- **A layer or a whole screen** in C++ lives in a folder of its own and shows in the editor as you write it.
- **An AI assistant can write it with you:** the guide for it is in the folder.
- **Updates don't touch it,** and you can send it to everybody straight from the browser. How: [DEVELOPMENT.md](../DEVELOPMENT.md)
