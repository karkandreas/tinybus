# Version history

What is new in the program on the bus, newest first. To see your own version, open the settings page and look under **Update** (before 1.5.0: **Wifi and updates**). You [update over wifi](https://karkandreas.github.io/tinybus/#setup), and your stops, teams and settings are kept.

The tested version is always [`firmware/tinybus.ota.bin`](firmware/tinybus.ota.bin). There is also a beta, for those who want new functions first. [How to try it, and how to go back](firmware/README.md).

## 1.5.0-beta.7 – 30 December 2026 (beta)

**For every bus**
- **Updates over the air.** Choose **Tested** or **Beta** on the settings page, and install the newest one with a button. No file to download. Going back to the tested version works the same way.
- **Update by itself.** On for a new bus, and you can turn it on for the one you have. The bus looks once a day and installs at a quiet moment, never during a match or a timer. A version that doesn't start, or can't get on your wifi, is taken back.
- **A tidier settings page.** Your stop or your team first. Everything else is folded away, with a line that says what is in there. Backup has its own place.
- A settings page that was left open during an update can no longer delete newer settings.
- **Report a problem** from the settings page, with the version filled in.
- Updates come from [Releases](https://github.com/karkandreas/tinybus/releases) when the version is there, so that GitHub can count the downloads. Nothing is sent about you.
- The team part says so if you also follow teams through calendar links.

[How updates work, and whether it is safe](firmware/README.md)

## 1.5.0-beta.2 – 30 December 2026 (beta, little tested)

**For every bus**
- **Backup, and the same setup on several buses.** Under "Wifi and updates" you can save everything on the settings page to a file: teams, stops, colours, texts, news sources and your own picture. It is useful in three ways:
  - As a backup, before you try a beta or change a lot. Open the file on the same bus, and everything is back.
  - When a board breaks and you put in a new one.
  - When you make buses for friends. Set up one, save the file, and open it on the others. Each friend only adds their own wifi.
  - The wifi password and the key for scores are never in the file, so it can't give them away. Your stops and calendar links are in it, so take them out before you share the file, if they are private.
- Room for six calendars and teams, and a clear message when the bus is full.

**Football**
- News headlines on the screen, from up to three news feeds (RSS) that you add yourself. The settings page shows which ones you have and what they show now.
- Only news that names a team you follow, or words that you choose, such as players. Questions, lists, picture series and others that don't tell you anything on the screen itself are skipped. Player ratings are shown when the mark is in the headline.
- News can be turned off, and long headlines stay longer.
- National teams: a clearer text says that you can follow any country on the list, whatever language the screen has.

**Also new, for buses with 1.4.0 too, without an update:** many more national teams, with the matches in the qualifying for Euro 2028.

[Tell me how it works](https://github.com/karkandreas/tinybus/issues), please.

## 1.4.0 – 30 December 2026

**For every bus**
- Kitchen timer and stopwatch. Start it from the settings page, from `/timer` on your phone, or from Home Assistant. The bus has no sound, but Home Assistant gets a sensor, Timer finished, that can play one.
- Choose what the screen shows, and for how many seconds.

**Football**
- National teams, in the language of the screen.
- The last result also without a key, usually by the next morning.

## 1.3.0 – 28 December 2026

**Football**
- New choice on the settings page: Departures or Football. See [how to set it up](https://karkandreas.github.io/tinybus/football.html).
- Choose your team from a list, up to five of them. Countdown to the next match, and a list of the coming ones.
- Score and league tables, with your own free key from football-data.org.
- Hide results, for those who watch later.

**For every bus**
- Your own picture on the screen now and then.
- Home Assistant: next event, minutes to it, and a sensor that turns on at kick-off.

*The score has not been tried during a real match yet.*

## 1.2.0 – 28 December 2026

- Calendars: the next event from up to five calendar links (.ics), such as matches, concerts and bin days.
- In Norway: when to leave for the event, which line to take, and the last one home.

## 1.1.0 – 27 December 2026

- Home Assistant, for those who have it. The bus can show your own messages, report the next departure, and have its screen turned on and off. Everybody else can ignore it.

## 1.0.6 – 27 December 2026

- Spanish on the screen and the settings page.
- Shorter German titles.
- The update file can be picked on phones that used to grey it out.

## 1.0.5 – 26 December 2026

- Remembers where the stop is, in case the timetable service gives it a new id. Was your bus set up before this version? Open the settings and press Save once.

## 1.0.4 – 26 December 2026

- Asks Transitous only for the details that the bus shows.

## 1.0.3 – 26 December 2026

- About half as many requests to Transitous.

## 1.0.2 – 26 December 2026

- Long stop names in capital letters are written more calmly: "New York Penn Station".

## 1.0.1 – 26 December 2026

- Leaves out the name of the town after the stop.

## 1.0.0 – 26 December 2026

- The first version: minutes until you must leave, real-time departures, setup from the phone, and updates over wifi. Norway through Entur, other countries through Transitous. English, Norwegian and German.
