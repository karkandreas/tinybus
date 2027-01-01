"""Makes one small calendar per football club and national team, so that a bus only needs to know the club. Usage: python tools/fixtures.py <output folder>
Runs on GitHub many times a day, most often while matches end (.github/workflows/fixtures.yml), so the sources are asked once for everybody and not by every bus.
Match data: OpenLigaDB (https://www.openligadb.de), Open Database License (ODbL) 1.0. The files made here have the same licence."""
import datetime as dt, json, pathlib, re, sys, time, unicodedata, urllib.parse, urllib.request, zoneinfo

# OpenLigaDB's name, the name on the settings page, the table at football-data.org. A club is listed under the first one it plays in
LEAGUES = [("pl", "Premier League", "PL"), ("bl1", "Bundesliga", "BL1"), ("bl2", "2. Bundesliga", ""), ("ere", "Eredivisie", "DED"), ("ucl", "Champions League", "CL"), ("uel2026", "Europa League", ""), ("nla", "National teams", "")]
NATIONS = "National teams"
# Extra matches for the clubs above. Nothing stops if one of them is missing
CUPS = [("dfb", "DFB-Pokal"), ("uecl2026", "Conference League")]
# OpenLigaDB has no English cups, but every match is on these pages, with the kick-off in British time and later the score
PAGES = [("FA Cup", "FA Cup"), ("EFL Cup", "League Cup")]
# English, Norwegian, German (as in OpenLigaDB) and Spanish. The bus shows them in its own language
COUNTRIES = [x.split("|") for x in """Albania|Albania|Albanien|Albania
Andorra|Andorra|Andorra|Andorra
Armenia|Armenia|Armenien|Armenia
Austria|Østerrike|Österreich|Austria
Azerbaijan|Aserbajdsjan|Aserbaidschan|Azerbaiyán
Belarus|Belarus|Belarus|Bielorrusia
Belgium|Belgia|Belgien|Bélgica
Bosnia|Bosnia|Bosnien-Herzegowina|Bosnia
Bulgaria|Bulgaria|Bulgarien|Bulgaria
Croatia|Kroatia|Kroatien|Croacia
Cyprus|Kypros|Zypern|Chipre
Czechia|Tsjekkia|Tschechien|Chequia
Denmark|Danmark|Dänemark|Dinamarca
England|England|England|Inglaterra
Estonia|Estland|Estland|Estonia
Faroe Islands|Færøyene|Färöer|Islas Feroe
Finland|Finland|Finnland|Finlandia
France|Frankrike|Frankreich|Francia
Georgia|Georgia|Georgien|Georgia
Germany|Tyskland|Deutschland|Alemania
Gibraltar|Gibraltar|Gibraltar|Gibraltar
Greece|Hellas|Griechenland|Grecia
Hungary|Ungarn|Ungarn|Hungría
Iceland|Island|Island|Islandia
Ireland|Irland|Irland|Irlanda
Israel|Israel|Israel|Israel
Italy|Italia|Italien|Italia
Kazakhstan|Kasakhstan|Kasachstan|Kazajistán
Kosovo|Kosovo|Kosovo|Kosovo
Latvia|Latvia|Lettland|Letonia
Liechtenstein|Liechtenstein|Liechtenstein|Liechtenstein
Lithuania|Litauen|Litauen|Lituania
Luxembourg|Luxembourg|Luxemburg|Luxemburgo
Malta|Malta|Malta|Malta
Moldova|Moldova|Moldau|Moldavia
Montenegro|Montenegro|Montenegro|Montenegro
Netherlands|Nederland|Niederlande|Países Bajos
North Macedonia|Nord-Makedonia|Nordmazedonien|Macedonia N.
Northern Ireland|Nord-Irland|Nordirland|Irlanda N.
Norway|Norge|Norwegen|Noruega
Poland|Polen|Polen|Polonia
Portugal|Portugal|Portugal|Portugal
Romania|Romania|Rumänien|Rumanía
San Marino|San Marino|San Marino|San Marino
Scotland|Skottland|Schottland|Escocia
Serbia|Serbia|Serbien|Serbia
Slovakia|Slovakia|Slowakei|Eslovaquia
Slovenia|Slovenia|Slowenien|Eslovenia
Spain|Spania|Spanien|España
Sweden|Sverige|Schweden|Suecia
Switzerland|Sveits|Schweiz|Suiza
Türkiye|Tyrkia|Türkei|Turquía
Ukraine|Ukraina|Ukraine|Ucrania
Wales|Wales|Wales|Gales""".splitlines()]
# How Wikipedia writes them in the qualifying groups: {{fb|NOR}}
CODES = dict(x.split("=") for x in """ALB=Albania AND=Andorra ARM=Armenia AUT=Austria AZE=Azerbaijan BLR=Belarus BEL=Belgium BIH=Bosnia BUL=Bulgaria CRO=Croatia CYP=Cyprus CZE=Czechia DEN=Denmark ENG=England EST=Estonia FRO=Faroe_Islands FIN=Finland FRA=France GEO=Georgia GER=Germany GIB=Gibraltar GRE=Greece HUN=Hungary ISL=Iceland IRL=Ireland ISR=Israel ITA=Italy KAZ=Kazakhstan KOS=Kosovo KVX=Kosovo LVA=Latvia LIE=Liechtenstein LTU=Lithuania LUX=Luxembourg MLT=Malta MDA=Moldova MNE=Montenegro NED=Netherlands MKD=North_Macedonia NIR=Northern_Ireland NOR=Norway POL=Poland POR=Portugal ROU=Romania SMR=San_Marino SCO=Scotland SRB=Serbia SVK=Slovakia SVN=Slovenia ESP=Spain SWE=Sweden SUI=Switzerland TUR=Türkiye UKR=Ukraine WAL=Wales""".replace("_", "\u00a0").split(" "))
CODES = {k: next(c for c in COUNTRIES if c[0] == v.replace("\u00a0", " ")) for k, v in CODES.items()}
# One page for each group, with the kick-off in Central European time. "Winner of quarter-final 1" is left out until the page has a team there
QUALIFYING = [(f"UEFA Euro 2028 qualifying Group {g}", "Euro 2028 qualifying") for g in "ABCDEFGHIJKL"]
LANGUAGES = ["", ".no", ".de", ".es"]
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


def get(league, needed=True):
    for wait in (5, 20, 60, 0):
        try:
            r = urllib.request.Request(f"https://api.openligadb.de/getmatchdata/{league}/{season}", headers={"User-Agent": "TinyBus fixtures (https://github.com/karkandreas/tinybus)"})
            return json.load(urllib.request.urlopen(r, timeout=60))
        except Exception as e:
            print(league, e)
            time.sleep(wait)
    if not needed:
        return []
    sys.exit(f"No answer for {league}. The old files stay as they are.")


# The final score, after extra time but without the penalties. Empty while the match isn't over
def score(m):
    all = [r for r in m.get("matchResults") or [] if not re.search("halbzeit|elfmeter|pause", r.get("resultName") or "", re.I) and r.get("resultTypeID") != 1]
    if not m.get("matchIsFinished") or not all:
        return ""
    r = max(all, key=lambda r: r.get("resultOrderID") or 0)
    return f"{r['pointsTeam1']}-{r['pointsTeam2']}"


# Who scored, "Bassey 12;Hincapie 20, Tzolis 41": the home team, then the away team. Volunteers write the names,
# often some hours after the match, so this is empty until every goal has one
def scorers(m):
    sides, before = ({}, {}), (0, 0)
    goals = sorted(m.get("goals") or [], key=lambda g: ((g.get("scoreTeam1") or 0) + (g.get("scoreTeam2") or 0)))
    if not score(m) or f"{before[0]}-{before[1]}" == score(m):
        return ""
    for g in goals:
        after = (g.get("scoreTeam1") or 0, g.get("scoreTeam2") or 0)
        who = re.sub(r"^(?:\S{1,2}\.[\s-]*)+", "", re.sub(r"[,;\\\s]+", " ", g.get("goalGetterName") or "")).strip()
        if not who or after not in ((before[0] + 1, before[1]), (before[0], before[1] + 1)):
            return ""
        when = f"{g['matchMinute']}" if g.get("matchMinute") else ""
        when += " (og)" if g.get("isOwnGoal") else " (p)" if g.get("isPenalty") else ""
        sides[after[1] > before[1]].setdefault(who, []).append(when.strip())
        before = after
    if f"{before[0]}-{before[1]}" != score(m):
        return ""
    return ";".join(", ".join(f"{who} {', '.join(x for x in when if x)}".strip() for who, when in side.items()) for side in sides)


def country(t):
    return next((c for c in COUNTRIES if t["teamName"].strip() in c), [name(t)] * 4)


def text(s):
    return s.replace("\\", "\\\\").replace(",", "\\,").replace(";", "\\;")


# What stands in one field of a match on Wikipedia, without links, notes and other markup
def plain(x):
    x = re.sub(r"<!--.*?-->|<ref[^>/]*/>|<ref.*?</ref>|<[^>]+>", "", x, flags=re.S)
    x = re.sub(r"\[\[(?:[^\]|]*\|)?([^\]]*)\]\]", r"\1", x)
    return re.sub(r"\s+", " ", re.sub("'{2,}", "", x).replace("&nbsp;", " ").replace("&amp;", "&")).strip()


# Who scored, from one match on Wikipedia, in the same form as scorers(). Empty if the names don't add up to the score
def wiki_scorers(part, result):
    found = dict(re.findall(r"^\s*\|\s*(goals[12])\s*=(.*?)(?=^\s*\|\s*\w+\s*=|^\s*\}\}|\Z)", part, re.M | re.S))
    sides = []
    for k, goals in zip(("goals1", "goals2"), result.split("-")):
        who, sum = [], 0
        for line in found.get(k, "").split("\n"):
            when = []
            for g in re.findall(r"\{\{\s*(?:goal|pengoal)\s*\|([^{}]*)\}\}", line, re.I):
                g = [x.strip() for x in g.split("|") if "=" not in x]
                for minute, note in zip(g[::2], g[1::2] + [""]):
                    if minute:
                        when.append((re.fullmatch(r"\d+(\+\d+)?", minute.rstrip("'′ ")) or [""])[0] + (" (og)" if re.search(r"o\.? ?g|own", note, re.I) else " (p)" if "pen" in note.lower() else ""))
            player = re.sub(r"[,;\\\s]+", " ", plain(re.sub(r"\{\{.*?\}\}", "", line)).lstrip("* ")).strip()
            if when and player:
                who.append((int(re.match(r"\d*", when[0])[0] or 0), f"{player} {', '.join(x.strip() for x in when if x.strip())}".strip()))
                sum += len(when)
        if sum != int(goals):
            return ""
        sides.append(", ".join(x for _, x in sorted(who, key=lambda x: x[0])))
    return ";".join(sides)


LINKS = {}  # the clubs' own articles, as they are linked from the cup pages


# All matches with a date and a time in the text of a page: (id, when, home, away, score, scorers)
def boxes(page, zone="Europe/London", nations=False, early=False):
    found = []
    for part in re.split(r"\{\{\s*football ?box(?: collapsible)?\s*(?=[\n|])", page, flags=re.I)[1:]:
        f = {}
        for k, v in re.findall(r"^\s*\|\s*(date|time|score|team1|team2)\s*=(.*)$", part, re.M):
            f.setdefault(k, v)
        day = re.search(r"(\d{1,2}) ([A-Z][a-z]+) (\d{4})", plain(f.get("date", ""))) or re.search(r"\{\{start date\|(\d{4})\|(\d+)\|(\d+)", f.get("date", ""), re.I)
        clock = re.search(r"(\d{1,2})[:.](\d\d)\s*([ap])?", plain(f.get("time", "")), re.I)
        a, b = [name({"teamName": re.sub(r"\s*\(\d+\)$", "", plain(f.get(k, "")))}) for k in ("team1", "team2")]
        if nations:
            a, b = [CODES.get((re.findall(r"\{\{\s*fb(?:-rt)?\s*\|\s*([A-Z]{3})\b", f.get(k, "")) or [""])[0], [""])[0] for k in ("team1", "team2")]
        for k, club in (("team1", a), ("team2", b)):
            link = re.search(r"\[\[([^\]|#]+)\|", f.get(k, ""))
            if link and club and not nations:
                LINKS.setdefault(slug(club), link[1].strip())
        if not day or not clock or not a or not b or "{" in a + b:
            continue
        try:
            d = dt.datetime.strptime(day[0], "%d %B %Y") if day[2][0].isalpha() else dt.datetime(*[int(x) for x in day.groups()])
            hour = int(clock[1]) % 12 + (12 if clock[3].lower() == "p" else 0) if clock[3] else int(clock[1])
            when = d.replace(hour=hour, minute=int(clock[2]), tzinfo=zoneinfo.ZoneInfo(zone)).astimezone(dt.timezone.utc)
        except ValueError as e:
            print("Skipped:", a, b, e)
            continue
        goals = re.search(r"(\d+)\s*[–-]\s*(\d+)", plain(f.get("score", "")))
        # The score is changed while they play, so it doesn't count until the match must be over
        result = f"{goals[1]}-{goals[2]}" if goals and now > when + dt.timedelta(hours=2, minutes=45) else ""
        if early and goals and now > when + dt.timedelta(hours=1, minutes=58):
            result = f"{goals[1]}-{goals[2]}"
        found.append((f"{when:%Y%m%d}-{slug(a)}-{slug(b)}", when, a, b, result, wiki_scorers(part, result) if result else ""))
    return found


def wikipedia(page, needed=True, **how):
    url = "https://en.wikipedia.org/w/api.php?" + urllib.parse.urlencode({"action": "query", "prop": "revisions", "rvprop": "content", "rvslots": "main", "redirects": 1, "format": "json", "formatversion": 2, "maxlag": 5, "titles": page})
    for wait in (5, 20, 60, 0) if needed else (5, 0):
        try:
            r = urllib.request.Request(url, headers={"User-Agent": "TinyBus fixtures/1.0 (https://github.com/karkandreas/tinybus)"})
            p = json.load(urllib.request.urlopen(r, timeout=60))["query"]["pages"][0]
            return boxes(p["revisions"][0]["slots"]["main"]["content"], **how) if "revisions" in p else []
        except Exception as e:
            print(page, e)
            time.sleep(wait)
    if not needed:
        return []
    sys.exit(f"No answer for {page}. The old files stay as they are.")


# OpenLigaDB often has the goals of an English match without the names. The season article of the club has them the same evening
def missing_scorers(games, who):
    read, tried = {}, 0
    for club, matches in games.items():
        for match, (when, titles, _, result) in matches.items():
            if not result or result == "0-0" or who.get(match) or not isinstance(match, int) or club not in LINKS or tried >= 24:
                continue
            if club not in read:
                read[club] = wikipedia(f"{season}–{(season + 1) % 100:02} {LINKS[club]} season", needed=False)
                tried += 1
                time.sleep(1)
            for _, at, a, b, score_, names in read[club]:
                if titles[0] == f"{a} - {b}" and abs(at - when) < dt.timedelta(days=1) and score_ == result and names:
                    who[match] = names
                    print("Scorers from Wikipedia:", titles[0], names)


# A match that is over, but without a score in OpenLigaDB, sometimes until the next day. The season articles of the clubs usually have it
# some minutes after the final whistle. The score may be changed during a match, so both clubs' articles must say the same.
# After two hours and 45 minutes one of them is enough
def missing_results(late):
    read, found = {}, {}

    def scores(club):
        if club not in read:
            read[club] = []
            if club in LINKS and len(read) <= 40:
                read[club] = wikipedia(f"{season}–{(season + 1) % 100:02} {LINKS[club]} season", needed=False, early=True)
                time.sleep(1)
        return read[club]
    for match, (when, a, b) in late.items():
        said = []
        for club in (a, b):
            said += [x for x in scores(slug(club)) if x[2] == a and x[3] == b and abs(x[1] - when) < dt.timedelta(hours=3) and x[4]][:1]
        if said and len({x[4] for x in said}) == 1 and (len(said) == 2 or now > when + dt.timedelta(hours=2, minutes=45)):
            found[match] = said[0][4]
            print("Result from Wikipedia:", a, b, found[match])
    return found


def suggestions():
    """The news feeds in news.txt, for the settings page: club or league -> [[source, address], …]"""
    out = {}
    for line in (pathlib.Path(__file__).parent / "news.txt").read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.startswith("#"):
            who, source, url = (x.strip() for x in line.split("|"))
            out.setdefault(who, []).append([source, url])
    return out


def main(out):
    out.mkdir(parents=True, exist_ok=True)
    clubs, games, who, late, results = {}, {}, {}, {}, []
    for key, title, table in LEAGUES:
        found = 0
        for m in get(key.replace("2026", str(season))):
            a, b = m["team1"], m["team2"]
            when = dt.datetime.fromisoformat(m["matchDateTimeUTC"].replace("Z", "+00:00"))
            found += 1
            nation = title == NATIONS
            for t in (a, b):
                names = country(t) if nation else [name(t)]
                i = slug(names[0])
                clubs.setdefault(i, {"id": i, "name": names[0], "league": title, "table": table, "tables": []})
                if nation:
                    clubs[i] |= {"names": names, "files": [slug(n) + l for n, l in zip(names, LANGUAGES)]}
                coming = when > now - dt.timedelta(hours=3) and not m.get("matchIsFinished")
                if coming and table and table not in clubs[i]["tables"]:
                    clubs[i]["tables"].append(table)
                # The last result stays for a day and a half, for buses without a key
                if coming or (score(m) and now - dt.timedelta(hours=36) < when < now):
                    both = list(zip(country(a), country(b))) if nation else [(name(a), name(b))]
                    games.setdefault(i, {})[m["matchID"]] = (when, [f"{x} - {y}" for x, y in both], title, "" if coming else score(m))
                    who[m["matchID"]] = scorers(m)
            if title != NATIONS and now - dt.timedelta(hours=36) < when < now:
                if score(m):
                    results.append((when, name(a), name(b), score(m)))
                elif when < now - dt.timedelta(hours=1, minutes=58):
                    late[m["matchID"]] = (when, name(a), name(b))
        print(title, found, "matches")
        if found < (20 if title == NATIONS else 100):
            sys.exit(f"Too few matches in {title}. The old files stay as they are.")
    for key, title in CUPS:
        for m in get(key.replace("2026", str(season)), needed=False):
            when = dt.datetime.fromisoformat(m["matchDateTimeUTC"].replace("Z", "+00:00"))
            coming = when > now - dt.timedelta(hours=3) and not m.get("matchIsFinished")
            a, b = name(m["team1"]), name(m["team2"])
            for t in (a, b):
                if slug(t) in clubs and (coming or (score(m) and now - dt.timedelta(hours=36) < when < now)):
                    games.setdefault(slug(t), {})[m["matchID"]] = (when, [f"{a} - {b}"], title, "" if coming else score(m))
                    who[m["matchID"]] = scorers(m)
    for page, title in PAGES:
        all = wikipedia(f"{season}–{(season + 1) % 100:02} {page}")
        print(title, len(all), "matches")
        for i, when, a, b, result, names in all:
            coming = when > now - dt.timedelta(hours=3) and not result
            who[f"{slug(title)}-{i}"] = names
            for t in (a, b):
                if slug(t) in clubs and (coming or (result and now - dt.timedelta(hours=36) < when)):
                    games.setdefault(slug(t), {})[f"{slug(title)}-{i}"] = (when, [f"{a} - {b}"], title, "" if coming else result)
    for match, result in missing_results(late).items():  # only in results.json, so the calendars are as before
        when, a, b = late[match]
        results.append((when, a, b, result))
    found = 0
    for page, title in QUALIFYING:
        all = wikipedia(page, zone="Europe/Oslo", nations=True)
        found += len(all)
        for i, when, a, b, result, scored in all:
            coming = when > now - dt.timedelta(hours=3) and not result
            both = [next(c for c in COUNTRIES if c[0] == t) for t in (a, b)]
            who[f"euro-{i}"] = scored
            for names in both:
                n = slug(names[0])
                clubs.setdefault(n, {"id": n, "name": names[0], "league": NATIONS, "table": "", "tables": [], "names": names, "files": [slug(x) + l for x, l in zip(names, LANGUAGES)]})
                if coming or (result and now - dt.timedelta(hours=36) < when):
                    games.setdefault(n, {})[f"euro-{i}"] = (when, [f"{x} - {y}" for x, y in zip(*both)], title, "" if coming else result)
    print("Euro 2028 qualifying", found, "matches")
    missing_scorers(games, who)
    news = suggestions()
    listed = []
    for i, c in clubs.items():
        mine = sorted(games.get(i, {}).items(), key=lambda x: x[1][0])
        if not any(not x[1][3] for x in mine):
            continue  # out of every cup, or no fixtures yet
        tips = news.get(i) or news.get(c["league"])
        listed.append({**c, "news": tips} if tips else c)
        for n, file in enumerate(c.get("files", [i])):
            rows = ["BEGIN:VCALENDAR", "VERSION:2.0", "PRODID:-//TinyBus//Fixtures from OpenLigaDB (ODbL)//EN", f"X-WR-CALNAME:{text(c.get('names', [c['name']])[n])}"]
            for match, (when, titles, league, result) in mine:
                rows += ["BEGIN:VEVENT", f"UID:{match}@{'openligadb.de' if isinstance(match, int) else 'tinybus'}", f"DTSTAMP:{now:%Y%m%dT%H%M%SZ}", f"DTSTART:{when:%Y%m%dT%H%M%SZ}", f"DTEND:{when + dt.timedelta(hours=2):%Y%m%dT%H%M%SZ}", f"SUMMARY:{text(titles[n])}", f"DESCRIPTION:{text(league)}", *([f"X-TINYBUS-SCORE:{result}"] if result else []), *([f"X-TINYBUS-GOALS:{who[match]}"] if result and who.get(match) else []), "END:VEVENT"]
            (out / f"{file}.ics").write_text("\r\n".join(rows + ["END:VCALENDAR", ""]), encoding="utf-8")
    listed.sort(key=lambda c: ([x[1] for x in LEAGUES].index(c["league"]), c["name"].casefold()))
    (out / "teams.json").write_text(json.dumps({"updated": f"{now:%Y-%m-%dT%H:%MZ}", "source": "OpenLigaDB, ODbL 1.0", "teams": listed}, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    # All the results since yesterday, for when the score service is silent
    (out / "results.json").write_text(json.dumps({"updated": f"{now:%Y-%m-%dT%H:%MZ}", "source": "OpenLigaDB, ODbL 1.0, and Wikipedia, CC BY-SA 4.0", "results": [[f"{when:%Y-%m-%dT%H:%M:%SZ}", a, b, result] for when, a, b, result in sorted(results)]}, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    (out / "README.md").write_text("# Fixtures for TinyBus\n\nMade automatically by `tools/fixtures.py`, several times a day. One calendar per club, four per national team (English, Norwegian, German, Spanish), `teams.json` with the list, and `results.json` with the results since yesterday.\n\nMatch data: [OpenLigaDB](https://www.openligadb.de), under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). These files have the same licence. The FA Cup, the League Cup, the qualifying for Euro 2028, some of the goal scorers and some of the newest results come from the English [Wikipedia](https://en.wikipedia.org/) ([CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)).\n", encoding="utf-8")
    print(len(listed), "teams")


main(pathlib.Path(sys.argv[1]))
