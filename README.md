<p align="center">
  <img src="mishmesh/docs/img/logo.png" alt="mishmesh" width="420"> <bold>UP</bold>
</p>

<p align="center"><b>Standalone companion firmware for MeshCore radios.</b></p>

<!--p align="center">
  <a href='https://ko-fi.com/W3V222VPDT' target='_blank'><img height='36' style='border:0px;height:36px;' src='https://storage.ko-fi.com/cdn/kofi6.png?v=6' border='0' alt='Buy Me a Coffee at ko-fi.com' /></a>
</p-->
**mishmeshUP** is a fork of [mishmesh](https://github.com/burakcan/MeshCore-mishmesh) that adds
more option on top of it, to try and test new features added to a standalone user interface. 
MeshCore's companion firmware normally leans on a paired phone for most things; mishmesh
puts messaging, contacts, and configuration on the device, so the radio is useful on its own and 
the phone is optional. **mishmeshUp** adds more features and optimized battery use for max duration.

It targets only the Seeed Wio Tracker L1 / L1 Pro (128x64 OLED) companion ble for now (for my own device).

The underlying MeshCore firmware is mostly unchanged; see [About MeshCore](#about-meshcore)
below.

### mishmeshUP changes and features added on top of mishmesh:

- **Updated meshcore base to v1.19.0** Updated base meshcore to latest version.
- **Reorganized UI** The UI had some little changes to make all main features
  available from the home page and user selectable. 
  By default: 
    LEFT opens Contacts,
    RIGHT opens Messages, 
    DOWN opens shortcuts,
    UP opens Positioning, 
    SELECT opens the App Menu where we have the other apps divided by category: Utility, Games and Settings.
  No need to scroll big list of many items, most functions are grouped in their tabbed app.
- **Positioning** - GPS, Waipoints, Trail Rec, LiveShare tabs. User can see
  coordinates, save a waypoint, share location with selected node or group,
  navigate to a node or a waypoint, save trail, all from a direct home shortcut 
  (up key) user selectable.
- **Radio data and setting** - Battery, airtime TX/RX, noise floor, RSSI and SNR
  and other traffic infos in one place with data and charts, sonar tab to ping a rpt
  and hear an audio feedback.
- **Games** - Added more games (until space permits). Tetris, Snake, Space Invaders.
- **BLE and USB companion with same build** - The ble companon also support usb connection, 
  no need for two different firmware
- **Batttery optimizations** - RX powersaver from EasySkyMesh, RX boost toggle
  exposed in Ui, auto TX delay based on signal power and network traffic.
- **Layout and UI clean up** - reduced clutter in menu list moved about in settings
  list, made submenu and unified thing in tabbed applet where needed (radio and  positioning)
- **Screenshot from web page** Ported the screenshot function from MeshCore Solo so it works
  with their site too

### Screens (from mishmeshUP)

<table>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/home.png" width="240"><br><sub>Home</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/appmenu_v0.3.0.png" width="240"><br><sub>App menu</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/home_setting.png" width="240"><br><sub>Home settings</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/GPSfixNOPOS.png" width="240"><br><sub>GPS sky view</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/waypoints.png" width="240"><br><sub>Waypoints</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/trailrec.png" width="240"><br><sub>Trail Reording</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/shareloc.png" width="240"><br><sub>Share Location</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/games.png" width="240"><br><sub>Games</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/battery.png" width="240"><br><sub>Battery</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/airtime.png" width="240"><br><sub>Airtime</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/signal.png" width="240"><br><sub>Signal</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/traffic.png" width="240"><br><sub>Traffic</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/sonar.png" width="240"><br><sub>Sonar</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/battery_chart.png" width="240"><br><sub>Battery chart</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/airtimetx_chart.png" width="240"><br><sub>AirtimeTX chart</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/airtimerx_chart.png" width="240"><br><sub>AirtimeRX chart</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/nf_chart.png" width="240"><br><sub>Noise FLoor chart</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/RSSI_chart.png" width="240"><br><sub>RSSI chart</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/mmup/snr_chart.png" width="240"><br><sub>SNR chart</sub></td>
    <td align="center"><img src="mishmesh/docs/mmup/offgrid.png" width="240"><br><sub>Off Grid mode</sub></td>
    <!--td align="center"><img src="mishmesh/docs/mmup/snr_chart.png" width="240"><br><sub>SNR chart</sub></td-->
  </tr>
</table>

---
 under here continue the original mishmesh README:
----
### Screens (from mishmesh)

<table>
  <tr>
    <td align="center"><img src="mishmesh/docs/img/home.png" width="240"><br><sub>Home</sub></td>
    <td align="center"><img src="mishmesh/docs/img/appmenu.png" width="240"><br><sub>App menu</sub></td>
    <td align="center"><img src="mishmesh/docs/img/contacts.png" width="240"><br><sub>Contacts</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/img/contact_detail.png" width="240"><br><sub>Contact detail</sub></td>
    <td align="center"><img src="mishmesh/docs/img/chat.png" width="240"><br><sub>Conversation</sub></td>
    <td align="center"><img src="mishmesh/docs/img/quickreplies.png" width="240"><br><sub>Quick replies</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/img/keypad.png" width="240"><br><sub>Keypad</sub></td>
    <td align="center"><img src="mishmesh/docs/img/repeater.png" width="240"><br><sub>Repeater status</sub></td>
    <td align="center"><img src="mishmesh/docs/img/settings.png" width="240"><br><sub>Settings</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/img/clock_stopwatch.png" width="240"><br><sub>Stopwatch</sub></td>
    <td align="center"><img src="mishmesh/docs/img/clock_timer.png" width="240"><br><sub>Timer</sub></td>
    <td align="center"><img src="mishmesh/docs/img/clock_alarm.png" width="240"><br><sub>Alarm</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="mishmesh/docs/img/clock_world.png" width="240"><br><sub>World clock</sub></td>
    <td></td>
    <td></td>
  </tr>
</table>

### mishmesh features

- **Messaging** - direct messages, channels, and room servers, with delivery
  status, auto-retry, and path reset when a route goes stale.
- **Text entry** - Nokia-style multi-tap keypad with symbols and emoji, in 18
  keyboard layouts. Latin (English, German, French, Spanish, Italian,
  Portuguese, Swedish, Norwegian, Turkish, Polish, Czech, Hungarian) and
  Cyrillic (Russian, Ukrainian, Belarusian, Bulgarian, Serbian, Macedonian).
  Channel keys get a hex-only pad.
- **Contacts** - favourites and per-kind tabs (people, repeaters, rooms),
  rename, ping, telemetry requests, and path management.
- **Repeater management** - log in to a repeater and configure it from the
  device: settings, access list, neighbours, region.
- **Clock** - stopwatch, timer, alarm, and a world clock with DST-aware
  timezones.
- **Airtime** - live duty-cycle and airtime usage against the TX budget.
- **Adverts and sharing** - send adverts and share contacts/channels as QR.
- **Settings on-device** - radio config (frequency, bandwidth, spreading
  factor, TX power), screen sleep, sound, and timezone.
- **First-boot onboarding** - a short wizard for name, region, and time.

### Install

Grab the latest `.uf2` for your board from [Releases](../../releases) -
`WioTrackerL1_companion_radio_*_mishmesh_mm-*.uf2` for the OLED board,
`WioTrackerL1Eink_companion_radio_*_mishmesh_mm-*.uf2` for the e-ink one,
`GAT562_30S_Mesh_Kit_companion_radio_*_mishmesh_mm-*.uf2` for the GAT562 - then:

1. Plug the board into USB.
2. Double-tap reset. It mounts as a USB drive.
3. Drop the `.uf2` onto it. It reboots into mishmesh.

The `ble` build pairs with the phone/web app over Bluetooth; the `usb` build
talks over USB serial. Either way the device is fully usable on its own.

Or [build it yourself](#building-from-source).

### Building from source

A PlatformIO project. With the repo cloned:

```sh
export FIRMWARE_VERSION=mishmesh-dev
pio run -e WioTrackerL1_companion_radio_usb_mishmesh -t upload   # or _ble_mishmesh
```

On the e-ink board swap `WioTrackerL1_` for `WioTrackerL1Eink_` in the env name,
on the GAT562 for `GAT562_30S_Mesh_Kit_`.

Package the `.uf2` / `.zip` like a release does (lands in `out/`):

```sh
export FIRMWARE_VERSION=mishmesh-dev
sh build.sh build-firmware WioTrackerL1_companion_radio_usb_mishmesh
```

### Emoji

Emoji use the [EmojiMania](https://idanro.itch.io/emojimania) glyph set - a
purchased license that doesn't allow redistributing the art, so the glyphs live
outside this repository. Official release builds compile them in. Building from
source, or any fork, is fully supported and looks identical, except emoji render
as a placeholder block instead of the glyph.

If you own EmojiMania, you can build with emoji yourself: drop your sheet in and
run the generator per
[`mishmesh/text/emoji-tools/README.md`](./mishmesh/text/emoji-tools/README.md).

### How mishmesh fits

The framework lives under [`mishmesh/`](./mishmesh); a thin adapter in
[`examples/companion_radio/ui-mishmesh/`](./examples/companion_radio/ui-mishmesh)
bridges it to the companion app without touching `main.cpp`. Screens are `Applet`
subclasses on a fixed stack managed by `AppletHost`; all drawing goes through
`Canvas`. Text and icons are bitmap fonts rendered with mcufont (Nokia Cellphone
FC, Tom Thumb, hand-edited Cyrillic, Pixelarticons); the logo wordmark is set in the
LastPriestess pixel
font by Christina Antoinette Neofotistou.

Font sources and reproducible generators live in
[`mishmesh/text/fonts`](./mishmesh/text/fonts). Run `build_cyrillic.py` to rebuild
the Cyrillic ranges and `preview_fonts.py` to render review sheets. Open
`font_editor.html` directly from disk to edit `Body.c`, `Subtitle.c`, or
`Caption.c`; the single-file editor does not require a web server.

### AI disclosure

It's mixed. I use AI a lot at work. Side projects are a way for me to keep my
programming skills alive. This project contains a mix of manually written and AI
generated (but manually reviewed) code. I used it more heavily in brainstorming
ideas and discovering the original codebase. Don't use this if you're a purist.

---

## About MeshCore

mishmesh is a fork of **MeshCore**, a lightweight, portable C++ library for
multi-hop packet routing over LoRa and other packet radios. The mesh core, the
companion firmware, supported hardware and the flasher, the phone/web apps, and the
protocol documentation all come from that project. For anything about MeshCore
itself, see the upstream repository:

**https://github.com/meshcore-dev/MeshCore**

## License

MIT, the same as MeshCore.
