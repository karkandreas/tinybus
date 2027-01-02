# TinyChampions

**A 3D-printed parade bus that follows your football team.** Eleven players on the roof, a round screen in front, and nothing to subscribe to.

[<img src="../docs/photos/champions.webp" width="60%" alt="The red 3D-printed bus with eleven cheering players, a gold trophy and a Champions sign">](https://karkandreas.github.io/tinybus/football.html)

**[See it, and set it up step by step](https://karkandreas.github.io/tinybus/football.html)**

<img src="../docs/photos/football-days.png" width="23%" alt="Two days to go to Arsenal against Brentford"> <img src="../docs/photos/football-live.png" width="23%" alt="Fulham 1, Arsenal 2. The ring shows how much has been played"> <img src="../docs/photos/football-goal.webp" width="23%" alt="A goal: the ball hits the net, and three players celebrate on a red screen"> <img src="../docs/photos/football-table.png" width="23%" alt="The top five of the Premier League">

## What it does

- Counts down to the next match, and lists the ones after it. The matches come by themselves.
- Shows only the match while your team plays, with a ring for how much has been played.
- Celebrates every goal with a short cartoon in the colour of the club that scored.
- Keeps a win on the screen for about two hours after the match.
- Shows who scored, when the names are known.
- Follows your nearest rivals and the other matches in your leagues, and shows up to three tables.
- Shows news about your team, from sources you pick from a list or add yourself.
- Updates itself over wifi, if you want it to.

The countdown, the list of matches and the news work without an account. Scores, goals and tables need your own free key from [football-data.org](https://www.football-data.org/client/register). With the free key, goals came about five to seven minutes late in the first match we followed.

## Make one

1. **Print it.** The files are [on MakerWorld](https://makerworld.com/en/models/3971314), with or without the players.
2. **Put your team on it** in the [sign designer](https://karkandreas.github.io/tinybus/champions-signs.html).
3. **Install the program** [from your browser](https://karkandreas.github.io/tinybus/install.html). It is the same one as in the ordinary TinyBus.
4. **Choose Football** on the settings page, and pick your team. [Step-by-step guide](https://karkandreas.github.io/tinybus/football.html#setup)

## Where the code is

TinyChampions and [TinyBus](../README.md) share one program, so both get everything new at the same time. The football parts are here:

| File | What it does |
|---|---|
| [`tinybus/tinybus_scores.h`](../tinybus/tinybus_scores.h) | Scores, goals, tables, and which match to show |
| [`tinybus/tinybus_screens.h`](../tinybus/tinybus_screens.h) | Draws the screens |
| [`tinybus/tinybus_colours.h`](../tinybus/tinybus_colours.h) | The colours of about 200 clubs |
| [`tinybus/tinybus_calendar.h`](../tinybus/tinybus_calendar.h) | Reads the match calendars |
| [`tinybus/tinybus_news.h`](../tinybus/tinybus_news.h) | Picks the headlines |
| [`tools/fixtures.py`](../tools/fixtures.py) | Makes the match list, six times a day |
| [`docs/champions-signs.html`](../docs/champions-signs.html) | The sign designer |

Ready-made files are in [`firmware/`](../firmware), and what has changed is in the [version history](../CHANGELOG.md). Is your club missing, or its colour wrong? [Tell me](https://github.com/karkandreas/tinybus/issues).

Made by a fan. It is not an official product of any club or league. Where the football data comes from is in [the main README](../README.md#football).
