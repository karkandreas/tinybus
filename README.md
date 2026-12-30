# TinyBus

[<img src="docs/photos/tinybus.gif" width="100%" alt="TinyBus in 3D: the countdown runs, then the bus comes apart and goes back together">](https://karkandreas.github.io/tinybus/)

**[Turn it, take it apart and try the countdown in 3D](https://karkandreas.github.io/tinybus/)**

<img src="docs/photos/cover.jpg" width="100%" alt="TinyBus on a table, showing go now for a train from New York Penn Station">

<img src="docs/photos/new-york.jpg" width="32%" alt="TinyBus showing New York Penn Station, 5 minutes to leave"> <img src="docs/photos/zurich.jpg" width="32%" alt="TinyBus showing Zürich HB, go now"> <img src="docs/photos/berlin.jpg" width="32%" alt="TinyBus showing U Hermannplatz in Berlin">

A 3D-printed city bus with a round screen. It shows how many minutes you have left before you must walk out the door to catch the real one.

- Works on its own over wifi. No account, no API key. (Football scores are an optional extra that needs a free key.)
- Got [Home Assistant](#home-assistant)? The same bus can join it. Everybody else can ignore that part.
- Real-time departures where the operator shares them.
- Norway through [Entur](https://developer.entur.org/), other countries through [Transitous](https://transitous.org/).
- Bus, tram, metro, train and boat. Screen texts in English, Spanish, German and Norwegian.
- [Calendars](#calendars-and-events): shows the next match, concert or bin day, and in Norway how to get there.
- Set up from your phone. The settings page lives inside the bus.

**Print files on MakerWorld:** [TinyBus](https://makerworld.com/en/models/3928372), and [TinyChampions](https://makerworld.com/en/models/3971314), the red parade bus for football

**News:** [what's new](https://karkandreas.github.io/tinybus/#new), and every change in the [version history](CHANGELOG.md). Newest: a [timer and stopwatch](#timer-and-stopwatch), and a choice of what the screen shows. There is also a [football mode](https://karkandreas.github.io/tinybus/football.html). [TinyChampions](https://makerworld.com/en/models/3971314), an open-top parade bus with eleven players on the roof, is now out as a model of its own. It uses the same parts and the same program.

**Signs:** [make your own](https://karkandreas.github.io/tinybus/signs.html), see them on the bus and download a plate for Bambu Studio on a computer (the Handy app can't open it). They click into the two rear windows on the street side. For TinyChampions there is [an editor of its own](https://karkandreas.github.io/tinybus/champions-signs.html): your team, the season and a badge, on both sides and the front.

## Does it cover my stop?

Look up your stop on [transitous.org](https://transitous.org/) before you order parts. If departures show up there, they should show up on the bus. In Norway all public transport is covered by Entur.

## Parts

| Part | Note |
|---|---|
| ESP32-C3 SuperMini | About 18 x 22.5 mm, USB-C, 4 MB flash. Easiest with the pins already on: no soldering |
| GC9A01 round screen, 1.28", 240 x 240, SPI, 7 pins | Blue board with pins, round part 38 mm. Measure yours first |
| 7 jumper wires, about 10 cm | Female to female. Soldered wires work too |
| USB-C cable | Must carry data the first time |
| PLA, about 95 g | Blue, black and yellow |

## Install

Do this first, so you know that the board works. **Hold down BOOT while you plug the board in, and let go after two seconds.** A new, empty board often restarts again and again, so the computer keeps finding and losing it. BOOT stops that.

**From a file:** open [web.esphome.io](https://web.esphome.io/), connect the board, choose Install and pick [`firmware/tinybus.factory.bin`](firmware/tinybus.factory.bin).

**From source:** `pip install esphome`, then `esphome run tinybus.yaml`.

When it is done, unplug the board and plug it in again without BOOT. After about a minute, the wifi network `TinyBus` shows up on your phone.

Build guide with photos: [TinyBus-build-guide.pdf](docs/TinyBus-build-guide.pdf)

## Wiring

| Screen | ESP32-C3 |
|---|---|
| VCC | 3V3 (**not** 5V) |
| GND | GND |
| SCL | GPIO4 |
| SDA | GPIO5 |
| DC | GPIO7 |
| CS | GPIO6 |
| RST | GPIO10 |

Any wire colours will do. Solder it, or don't: the same chassis fits both, and **the wires always point up**.

- **Pins already on the board:** lay it upside down in the bus and plug in the jumper wires.
- **You solder pins or wires yourself:** do it from the side with the USB socket, and lay the board with that side up.

<img src="docs/photos/inside.jpg" width="45%" alt="The open bus from behind: the ESP32 lies upside down in its cradle, with seven jumper wires to the screen">

## Set up

1. The screen shows a code for the bus's own network, `TinyBus`. Scan it with your phone. The password is random for every bus and is also shown as text.
2. A page opens. Choose your home wifi (2.4 GHz) and type the password.
3. Put your phone back on the home wifi and scan the new code.
4. Choose country, stop, direction, lines and how many minutes you need to walk. Save.

To find the settings again, unplug the bus and plug it back in. The code is shown for 15 seconds.

Giving it away? Under "Wifi and reset", **Forget wifi** keeps the stops, and **Delete everything** makes it like new. Both bring back the first code.

## Home Assistant

Optional. The departures come straight from the timetable service either way, so the bus works the same without Home Assistant, and when Home Assistant is off.

**Connect:** Home Assistant finds the bus by itself, under Settings > Devices & services. Choose Add. There is no key to copy: Home Assistant makes one for your bus the first time.

It uses the ESPHome integration that comes with Home Assistant. You don't need HACS or any extra apps.

This needs version 1.1 or newer. From version 1.5.0 the bus can update by itself. If yours is older, install [the file](firmware/tinybus.ota.bin) once on its settings page. Your stops are kept. [How to update](firmware/README.md)


It runs on my own buses, and adding a brand new one works too. Does something not work? [Tell me here](https://github.com/karkandreas/tinybus/issues).

| In Home Assistant | |
|---|---|
| Minutes to leave, Next departure, Line, Stop, Departure time, Live time, Delay | Show them, or use them in automations |
| Screen | Turn the screen off when nobody is home |
| Brightness by day and at night, Walk to stop 1 and 2 | The same settings as on the bus's own page |
| Extra info text | Up to three short lines with <code>&#124;</code> between them, shown for a few seconds every other minute when there is no hurry. Empty means nothing |
| Extra info | Turns those short glimpses on or off |
| Timer, Timer ends, Timer finished, Start timer, Stop timer, Start stopwatch | [Timer and stopwatch](#timer-and-stopwatch) |

### Show your own messages

The bus shows any text you send it. You decide what and when in Home Assistant: the washing, a parcel, the oven, a birthday. No code needed:

<img src="docs/photos/ha-message.png" width="300" align="right" alt="The show_message action in Home Assistant, with a field for the message and one for the seconds">

1. Open **Settings > Automations & scenes** and create a new automation.
2. **When:** press Add trigger and choose what should start it, for example that your washing machine is done.
3. **Then do:** press Add action, search for **show message** and pick the one that starts with `tinybus`.
4. Write the message, and how many seconds it should stay on the screen. Save.

That's all. Your washing machine must already be in Home Assistant, of course. The bus only shows the text.

<br clear="right">

<details><summary>The same as YAML</summary>

```yaml
triggers:
  - trigger: state
    entity_id: sensor.washing_machine
    to: "done"
actions:
  - action: esphome.tinybus_xxxxxx_show_message
    data:
      message: The washing is done
      seconds: 30
```

</details>

<details><summary>Quiet extra info that comes and goes, for example the temperature outside</summary>

A message covers the departures. If it isn't important, fill in **Extra info text** instead. The bus shows it for six seconds every other minute, and only when there is no hurry. Up to three lines, with `|` between them. This automation keeps it up to date, also after the bus has been unplugged. Put your own names in:

```yaml
triggers:
  - trigger: state
    entity_id: sensor.outdoor_temperature
  - trigger: state
    entity_id: text.tinybus_xxxxxx_extra_info_text
    from: unavailable
actions:
  - action: text.set_value
    target:
      entity_id: text.tinybus_xxxxxx_extra_info_text
    data:
      value: "Outside|{{ states('sensor.outdoor_temperature') }} °C"
```

Want several things in one text, such as the washing and the 3D printer? Make a **template sensor** helper that writes the whole text, and use that sensor here.

</details>

### Giving it away

"Forget wifi" and "Delete everything" also delete the key. Remove the bus from Home Assistant and add it again after that.

## Calendars and events

The bus can show the next thing in a calendar: a football match, a concert, bin collection, a birthday. This works in every country and doesn't need Home Assistant.

1. Find the calendar's link. It ends in `.ics` or starts with `webcal://`, and is often called "subscribe" or "add to calendar".
2. Open the settings page of the bus, find **Calendars** and paste the link.
3. Want only some of the events? Enter a word that they have in common, such as `Champions League`.
4. Press **Save**. Within a minute, the page shows the next event it found.

You can add up to six calendars. The next event within a week appears for a few seconds about every other minute.

**Your own events:** make a separate calendar in Google Calendar or iCloud, make it public, and paste its public link. Whatever you add on your phone then turns up on the bus, usually within six hours.

**How to get there (Norway only):** tick **Show how to get there** on a calendar. The bus reads the place from the event and shows when to leave, which line to take and the last one home. It starts from the first stop in your settings.

- The event must have a place with a name and town, such as `Parken kulturhus, Ålesund`, or a street address. If the bus can't find it, the settings page says so.
- Only places within 60 km are used, so an away match abroad just shows the match.
- Trips can include changes. The screen shows the first line only, so check the whole trip in your travel app.

**Privacy:** the bus fetches the calendar straight from the link. With the way there turned on, it sends the place and the time to Entur, but never the title. Anyone on your wifi can open the settings page and see the link, so don't use a private calendar.

**Not supported:** repeats such as "the second Tuesday of the month", and calendars that need a login.

## Timer and stopwatch

<img src="docs/photos/timer.png" width="420" alt="Three screens: a timer named Pasta with 8:12 left, the timer finished, and a stopwatch at 1:15">

Open the bus's address followed by `/timer` on your phone, for example `http://192.168.1.50/timer`, and add it to your home screen. Then a timer is two taps away. It is also at the top of the settings page. The timer fills the whole screen until it is done or stopped, also at night, and blinks when the time is up.

The bus has no sound. With [Home Assistant](#home-assistant) you can play one: the bus has the numbers and buttons **Start timer**, **Stop timer** and **Start stopwatch**, an action `start_timer` with seconds and a name, and a sensor, **Timer finished**, that turns on when the time is up.

```yaml
alias: Sound when the timer is done
triggers:
  - trigger: state
    entity_id: binary_sensor.tinybus_xxxxxx_timer_finished
    to: "on"
actions:
  - action: media_player.play_media
    target:
      entity_id: media_player.kitchen
    data:
      media:
        media_content_id: media-source://media_source/local/bell.mp3
        media_content_type: music
```

## What the screen shows

Pictures, lists and tables take turns. On the settings page you can turn each of them off, and choose how many seconds it stays.

## Football

Choose **Football** under "What is the bus for?" on the settings page, and pick your team. The bus counts down to the next match, lists the next four and shows LIVE while the match is on. [Step-by-step guide](https://karkandreas.github.io/tinybus/football.html).

**Score and table are optional.** They need your own free key from [football-data.org](https://www.football-data.org/client/register).

| | No account | Free account | Paid, from 12 euro a month |
|---|---|---|---|
| Countdown, coming matches, LIVE | Yes | Yes | Yes |
| Your own picture, Home Assistant signal at kick-off | Yes | Yes | Yes |
| Final result | Usually by the next morning | Yes | Yes |
| League table | No | Yes | Yes |
| Score during the match | No | Some minutes late | Live |

- With the free account, goals came about five to seven minutes late in the first match we followed, Fulham against Arsenal on 30 December 2026. football-data.org itself only says that the scores are delayed.
- From 1.6.0, the bus shows only the match while it is played, and a goal fills the screen in the colour of the club that scored. It also follows the other matches in the leagues you have chosen. Both can be turned off under **What the screen shows**.
- Use your own key. It is stored on the bus and never shown again. Never put it in the code.
- **Hide results** leaves out score and table, for when you watch the match later.

**Where the matches come from:** [OpenLigaDB](https://www.openligadb.de), a free community database under the [Open Database License](https://opendatacommons.org/licenses/odbl/1-0/). GitHub asks it three times a day (`tools/fixtures.py`) and puts small calendars, one per team and four languages for national teams, on the branch `fixtures`, so the buses never ask OpenLigaDB themselves. The DFB-Pokal comes from there too. The FA Cup and the League Cup are read from the English Wikipedia (CC BY-SA 4.0), where volunteers add the matches after each draw. Teams that are not there can be added with a calendar link.

Football data provided by the Football-Data.org API.

## On the screen

| You see | It means |
|---|---|
| Big number | Minutes until you must leave. The walk is already taken off |
| Green, yellow, red ring | 10 or more, 4 to 9, under 4 minutes |
| Green time | Live from the vehicle. Grey is the timetable |
| Orange `+3` | Three minutes late |
| Yellow line at the bottom | An earlier bus leaves from your second stop, and you can catch it |
| Orange ring | A demo of another time. The departures are for that time, not for now |

If the next departure is more than 90 minutes away, only its time is shown.

## Limits

- "From A to B" trips, changes and "last bus tonight" work with Entur only.
- Letters outside the Latin alphabet are not in the font. Greek, Cyrillic, Arabic and Asian names can't be shown.
- Time zones are worked out by your phone when you choose a stop. Zones without fixed yearly rules need a new save when the clocks change.
- The settings page has no password. Anyone on your wifi can change the stops or upload firmware. Until you have added the bus to Home Assistant, others on your wifi can add it to theirs. Other web sites are blocked from doing it. Don't open it to the internet.

## Be kind to the timetable services

Both services are free. Transitous is asked every 2 minutes when a departure is close, otherwise every 5 to 15 minutes, and at most every 10 minutes at night: roughly 300 to 600 requests a day for each stop. Entur is asked every 30 to 60 seconds when a departure is close. It only asks for the fields it shows (`withFields`). The bus also remembers where the stop is and sends its coordinates (`center` and a small `radius`), because stop ids can change when the timetables are updated. The firmware backs off when told to. Please keep it that way.

**If you publish a changed version,** set `contact` in `tinybus.yaml` to your own project page. Transitous requires open source, no commercial use, a User-Agent with contact details and a visible link to its [sources](https://transitous.org/sources/). Read its [usage policy](https://transitous.org/api/), and talk to them before you ship something with many users.

## Development

```
tinybus.yaml            hardware and ESPHome set-up
tinybus/tinybus_core.h  settings, requests, parsing, choice of departure (no hardware)
tinybus/tinybus_screens.h, tinybus_texts.h   the pictures and the languages
tinybus/tinybus_app.h   wifi, storage, fetching, web server
web/page.html           settings page. Run tools/pack_page.py after changes
tests/                  test_core.cpp, zones.mjs, preview.py (draws every screen as PNG)
```

Written with help from Claude, an AI model by Anthropic.

## License

The firmware is under the GNU General Public License v3 (see `LICENSE`), since it is built on [ESPHome](https://github.com/esphome/esphome). It also uses [ArduinoJson](https://arduinojson.org/) (MIT), [QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) (MIT) and Roboto (SIL Open Font License, see `fonts/OFL.txt`). The 3D model has its own license, stated where it is published.

Departures: Entur (NLOD), Transitous and its [data sources](https://transitous.org/sources/), OpenStreetMap contributors.
