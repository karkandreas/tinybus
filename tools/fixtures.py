"""Makes one small calendar per football club, so that a bus only needs to know the club. Usage: python tools/fixtures.py <output folder>
Runs on GitHub twice a day (.github/workflows/fixtures.yml), so OpenLigaDB is asked once for everybody and not by every bus.
Match data: OpenLigaDB (https://www.openligadb.de), Open Database License (ODbL) 1.0. The files made here have the same licence."""
import datetime as dt, json, pathlib, re, sys, time, unicodedata, urllib.request

# OpenLigaDB's name, the name on the settings page, the table at football-data.org. A club is listed under the first one it plays in
LEAGUES = [("pl", "Premier League", "PL"), ("bl1", "Bundesliga", "BL1"), ("bl2", "2. Bundesliga", ""), ("ere", "Eredivisie", "DED"), ("ucl", "Champions League", "CL"), ("uel2026", "Europa League", "")]
# Shorter, and as the clubs write it themselves
SHORT = {"FC Arsenal": "Arsenal", "FC Liverpool": "Liverpool", "FC Chelsea": "Chelsea", "FC Everton": "Everton", "FC Fulham": "Fulham", "FC Sunderland": "Sunderland", "Brentford F.C.": "Brentford", "Brighton & Hove Albion": "Brighton", "Wolverhampton Wanderers": "Wolves",
         "Manchester United": "Man United", "Manchester City": "Man City", "Tottenham Hotspur": "Tottenham", "Nottingham Forest": "Nottm Forest", "Newcastle United": "Newcastle", "West Ham United": "West Ham",
         "FC Bayern München": "Bayern München", "Bayer 04 Leverkusen": "Leverkusen", "Borussia Mönchengladbach": "Gladbach", "1. FC Heidenheim 1846": "1. FC Heidenheim", "Feyenoord Rotterdam": "Feyenoord", "FC Twente Enschede": "FC Twente", "NEC Nijmegen": "NEC", "SC Telstar": "Telstar", "Excelsior Rotterdam": "Excelsior",
         "FC Barcelona": "Barcelona", "Atletico Madrid": "Atlético Madrid", "Villarreal CF": "Villarreal", "Paris St. Germain": "Paris SG", "Paris Saint-Germain": "Paris SG", "Lille OSC": "Lille", "RC Lens": "Lens", "Olympique Lyon": "Lyon", "Olympique Marseille": "Marseille", "Stade Rennes": "Rennes", "AS Monaco": "Monaco",
         "Inter Mailand": "Inter", "AC Mailand": "Milan", "AC Milan": "Milan", "SSC Neapel": "Napoli", "SSC Napoli": "Napoli", "AS Rom": "Roma", "AS Roma": "Roma", "Juventus Turin": "Juventus", "Sporting Lissabon": "Sporting CP", "Benfica Lissabon": "Benfica", "FC Brügge": "Club Brugge", "RSC Anderlecht": "Anderlecht",
         "FK Bodö/Glimt": "Bodø/Glimt", "Celtic Glasgow": "Celtic", "FC Kopenhagen": "FC København", "Galatasaray Istanbul": "Galatasaray", "Besiktas Istanbul": "Besiktas", "Fenerbahçe SK": "Fenerbahçe", "Olympiakos Piräus": "Olympiakos", "AEK Athen": "AEK Athens", "OFI Kreta": "OFI Crete", "Omonia Nikosia": "Omonia",
         "SK Slavia Prag": "Slavia Praha", "Slavia Prag": "Slavia Praha", "Sparta Prag": "Sparta Praha", "Viktoria Pilsen": "Viktoria Plzeň", "Ferencváros Budapest": "Ferencváros", "Hapoel Beer Scheva": "Hapoel Beer Sheva", "SK Puntigamer Sturm Graz": "Sturm Graz", "FC Red Bull Salzburg": "RB Salzburg"}
now = dt.datetime.now(dt.timezone.utc)
season = now.year if now.month >= 7 else now.year - 1


def name(t):
    n = re.sub(r"\s+", " ", t["teamName"]).strip()
    n = SHORT.get(n, n)
    n = re.sub(r"^AFC | (FC|AFC)$", "", n)
    return SHORT.get(n, n)


# The same club can have two numbers in OpenLigaDB, so the name is what counts
def slug(n):
    n = unicodedata.normalize("NFKD", n.lower().replace("ø", "o").replace("ß", "ss").replace("ı", "i"))
    return re.sub(r"[^a-z0-9]+", "-", "".join(c for c in n if not unicodedata.combining(c))).strip("-")


def get(league):
    for wait in (5, 20, 60, 0):
        try:
            r = urllib.request.Request(f"https://api.openligadb.de/getmatchdata/{league}/{season}", headers={"User-Agent": "TinyBus fixtures (https://github.com/karkandreas/tinybus)"})
            return json.load(urllib.request.urlopen(r, timeout=60))
        except Exception as e:
            print(league, e)
            time.sleep(wait)
    sys.exit(f"No answer for {league}. The old files stay as they are.")


def text(s):
    return s.replace("\\", "\\\\").replace(",", "\\,").replace(";", "\\;")


def main(out):
    out.mkdir(parents=True, exist_ok=True)
    clubs, games = {}, {}
    for key, title, table in LEAGUES:
        found = 0
        for m in get(key.replace("2026", str(season))):
            a, b = m["team1"], m["team2"]
            when = dt.datetime.fromisoformat(m["matchDateTimeUTC"].replace("Z", "+00:00"))
            found += 1
            for t in (a, b):
                i = slug(name(t))
                clubs.setdefault(i, {"id": i, "name": name(t), "league": title, "table": table, "tables": []})
                if when > now - dt.timedelta(hours=3) and not m.get("matchIsFinished"):
                    if table and table not in clubs[i]["tables"]:
                        clubs[i]["tables"].append(table)
                    games.setdefault(i, {})[m["matchID"]] = (when, f"{name(a)} - {name(b)}", title)
        print(title, found, "matches")
        if found < 100:
            sys.exit(f"Too few matches in {title}. The old files stay as they are.")
    listed = []
    for i, c in clubs.items():
        mine = sorted(games.get(i, {}).items(), key=lambda x: x[1][0])
        if not mine:
            continue  # out of every cup, or no fixtures yet
        listed.append(c)
        rows = ["BEGIN:VCALENDAR", "VERSION:2.0", "PRODID:-//TinyBus//Fixtures from OpenLigaDB (ODbL)//EN", f"X-WR-CALNAME:{text(c['name'])}"]
        for match, (when, title, league) in mine:
            rows += ["BEGIN:VEVENT", f"UID:{match}@openligadb.de", f"DTSTAMP:{now:%Y%m%dT%H%M%SZ}", f"DTSTART:{when:%Y%m%dT%H%M%SZ}", f"DTEND:{when + dt.timedelta(hours=2):%Y%m%dT%H%M%SZ}", f"SUMMARY:{text(title)}", f"DESCRIPTION:{text(league)}", "END:VEVENT"]
        (out / f"{i}.ics").write_text("\r\n".join(rows + ["END:VCALENDAR", ""]), encoding="utf-8")
    listed.sort(key=lambda c: ([x[1] for x in LEAGUES].index(c["league"]), c["name"].casefold()))
    (out / "teams.json").write_text(json.dumps({"updated": f"{now:%Y-%m-%dT%H:%MZ}", "source": "OpenLigaDB, ODbL 1.0", "teams": listed}, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    (out / "README.md").write_text("# Fixtures for TinyBus\n\nMade automatically by `tools/fixtures.py`, twice a day. One calendar per club, and `teams.json` with the list.\n\nMatch data: [OpenLigaDB](https://www.openligadb.de), under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). These files have the same licence.\n", encoding="utf-8")
    print(len(listed), "clubs")


main(pathlib.Path(sys.argv[1]))
