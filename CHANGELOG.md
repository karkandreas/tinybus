# Version history

What is new in the program on the bus, newest first. To see your own version, open the settings page and look under **Update** (before 1.5.0: **Wifi and updates**). You [update over wifi](https://karkandreas.github.io/tinybus/#setup), and your stops, teams and settings are kept.

The tested version is always [`firmware/tinybus.ota.bin`](firmware/tinybus.ota.bin). Now and then there is also a beta, for those who want new functions first. [How to try it, and how to go back](firmware/README.md).

## 1.6.3 – 2 January 2027

**Football**
- **Who scored, on the picture of the result.** No key needed. The names come from OpenLigaDB, and from English Wikipedia for the Premier League and the cups when OpenLigaDB has none. Both are written by volunteers, usually some hours after the match. Until every goal has a name, the picture is as before. Your own team is in the colour you have chosen, the other one in grey.
- **The matches of your nearest rivals.** When the teams nearest to yours in the table play, their matches take every other turn as the big picture, with the score, the minute, the place and the points between you. Half an hour before kick-off they come up as a reminder. You choose none, 1, 2, 4 or all teams. On days when your own team doesn't play and there are three matches or fewer at a time, all of them are shown. Your own team always goes first. It needs the free key and **Other matches in the league**.
- **Pick your news from a list.** The settings page suggests news feeds for most of the clubs: BBC Sport and The Guardian for the English ones, kicker for the German ones, and feeds about all football for others. When you choose your first team, up to two of them are added for you. Change them as you like under News, or paste any link yourself.
- **When the score service is silent, the bus is not.** Sometimes football-data.org keeps saying that a match has not started. Then the other matches are shown as LIVE without a score, from the clock. An early goal now counts also when it comes with the first answer, and after a missed answer the bus asks again in a minute.
- **The results of the evening stay.** The scores of the other matches in the league are shown until four hours after kick-off, also when nobody plays any more.
- **A goal is now a small cartoon.** The ball hits the net, the screen fills with the colour of the team that scored, and three players celebrate under the name of the team. Then the score stays as before. It is for every team, and it runs twice for the ones you follow. It replaces the blinking, and it is our own drawing. Try it with **Show what a goal looks like** on the settings page.
- **Norway: which channel the match is on.** Tick Viaplay, TV 2 or both, and the name stands under the kick-off time for the Premier League, the Champions League, the FA Cup and the League Cup. It comes from a short list in the program, and nothing is fetched from the channels. The choice is there when the language is Norwegian, and it is off until you tick it.
- News: headlines that only point to an interview or a press conference are skipped.
- The settings page is simpler: the demo of another time is gone. If you choose departures without a stop, the page takes you to the place where you add one.

## 1.6.2 – 30 December 2026

**Football**
- **The ring shows how much of the match has been played.** Half-time is at the bottom, and the ring closes in green when the match is over. When the score service does not give the minute, the bus works it out from kick-off, so it can be a few minutes off.
- **A win stays on the screen.** When your main team has won, the result is the big picture until four hours after kick-off. The next match takes its place among the others.
- Results go at noon the day after. Before, they could stay for a day and a half.

## 1.6.1 – 30 December 2026

**Football**
- **A goal fills the whole screen,** in the colour of the club that scored. It blinks for some seconds and stays for 15. The colours of about 200 clubs are built in. For your own team, a colour that you have chosen comes first.
- A button shows what it looks like, under **What the screen shows**.
- The settings page lists the last ten goals the bus has heard about, under the key for scores.

## 1.6.0 – 30 December 2026

**Football**
- **Only the match while it is played.** Tables, news and the rest come back at half-time and after the match. You can turn this off under **What the screen shows**.
- **Goals on the screen.** The score, who scored, and a ring that blinks in the colour of your team, or white when the others score. With the free key, goals come about five to seven minutes after they happen, measured in one match.
- **Other matches in the league:** the scores while they are played, and a goal as soon as the bus knows. This is for the leagues you have chosen under Tables, and needs the key. While your own team plays, only the goals are shown. Can be turned off.

This version is brand new. If something is wrong, you can go back to 1.5.0 with the file in [`firmware/older/`](firmware/older).

[Tell me how it works](https://github.com/karkandreas/tinybus/issues), please.

## 1.5.0 – 30 December 2026

**From this version, the bus can update by itself.** Coming from 1.4.0 or older, you install the file once, as before. Then tick **Update by itself** under **Update**, and press Save.

**For every bus**
- **Updates over the air.** Choose **Tested** or **Beta**, and install the newest one with a button. Going back works the same way. [How it works, and whether it is safe](firmware/README.md)
- **Update by itself.** On for a new bus. The bus looks once a day and installs at a quiet moment, never during a match or a timer. It is made to go back to the old version if the new one doesn't start, or can't get on your wifi.
- **A tidier settings page.** Your stop or your team first. Everything else is folded away, with a line that says what is in there.
- **Backup.** Save everything on the settings page to a file: teams, stops, colours, texts, news sources and your own picture. It is useful in three ways:
  - As a backup, before you change a lot. Open the file on the same bus, and everything is back.
  - When a board breaks and you put in a new one.
  - When you make buses for friends. Set up one, save the file, and open it on the others. Each friend only adds their own wifi.
  - The wifi password and the key for scores are never in the file. Your stops and calendar links are, so take them out before you share it, if they are private.
- Room for six calendars and teams, and a clear message when the bus is full.
- **Report a problem** from the settings page, with the version filled in.
- A settings page that was left open during an update can no longer delete newer settings.

**Football**
- News headlines on the screen, from up to three news feeds (RSS) that you add yourself. Only news that names a team you follow, or words that you choose. Questions, lists and others that don't tell you anything on the screen itself are skipped.
- All 54 European national teams in the Nations League and the qualifying for Euro 2028. This works with 1.4.0 too.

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

*The score was first seen during a real match on 30 December 2026.*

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
