// Scores and league tables from football-data.org, with the user's own key.
// No hardware in here, so the file can be tested on an ordinary computer (see tests/).
#pragma once
#include "tinybus_way.h"

namespace tinybus {

struct Score {
  enum State { BEFORE, PLAY, BREAK, DONE, OFF } state{BEFORE};
  time_t at{0};
  std::string home, away;  // every name the service has for the club
  std::string league, home_name, away_name;  // the code of the league, and the short names for the screen
  int h{-1}, a{-1}, minute{0};
  bool known() const { return h >= 0 && a >= 0; }
  std::string text() const { return known() ? std::to_string(h) + "-" + std::to_string(a) : ""; }
};
struct TableRow {
  int place{0}, points{0}, played{0};
  std::string name, names;
};

// ---------- club names: "Man City" in a calendar is "Manchester City FC" in the service ----------
inline std::string plain_letters(const std::string &in) {
  static const char *const LATIN = "aaaaaaaceeeeiiiidnooooo ouuuuypsaaaaaaaceeeeiiiidnooooo ouuuuypy";  // U+00C0 to U+00FF
  std::string s = lower(in), out;
  for (size_t i = 0; i < s.size(); i++) {
    unsigned char c = s[i];
    if (c == 0xC3 && i + 1 < s.size()) {
      int u = 0xC0 + ((unsigned char) s[++i] & 0x3F);
      out += LATIN[u - 0xC0];
    } else {
      out += (char) c;
    }
  }
  return out;
}
// How well two club names fit. A word that many clubs share counts less
inline int same_club(const std::string &a, const std::string &b) {
  static const char *const NOTHING[] = {"fc", "afc", "cf", "sc", "fk", "sk", "if", "bk", "ac", "as", "sv", "the", "club", "de", "and", "vs"};
  static const char *const COMMON[] = {"united", "city", "town", "real", "sporting", "athletic", "rovers", "county", "hotspur", "albion", "wanderers", "borussia", "west", "man", "manchester"};
  auto in = [](const std::string &w, auto &list) {
    for (auto *x : list)
      if (w == x) return true;
    return false;
  };
  int sum = 0;
  auto wa = words_of(plain_letters(a)), wb = words_of(plain_letters(b));
  std::vector<std::string> used;
  for (auto &w : wa) {
    if (w.size() < 2 || in(w, NOTHING) || std::find(used.begin(), used.end(), w) != used.end()) continue;
    used.push_back(w);
    for (auto &x : wb) {
      bool same = w == x || (w.size() >= 3 && x.size() >= 3 && (x.rfind(w, 0) == 0 || w.rfind(x, 0) == 0));  // "Man", "Wolves"
      if (!same) continue;
      sum += in(w, COMMON) || in(x, COMMON) || w.size() < 4 ? 2 : 4;
      break;
    }
  }
  return sum;
}
// The score of this event, or nullptr when it isn't certain
inline const Score *score_of(const Event &e, const std::vector<Score> &all) {
  std::string home, away;
  if (e.all_day || !teams(e.title, home, away)) return nullptr;
  const Score *best = nullptr;
  int most = 3;
  bool twice = false;
  for (auto &s : all) {
    if (std::llabs((long long) s.at - e.at) > 1800) continue;
    int h = same_club(home, s.home), a = same_club(away, s.away), sum = h + a;
    if (h == 0 && a == 0) continue;
    if (sum == most && best) twice = true;
    if (sum > most) most = sum, best = &s, twice = false;
  }
  return twice ? nullptr : best;
}
// The club that plays in every match, when you follow one club
inline std::string own_club(const std::vector<Match> &all) {
  std::string home, away, both[2];
  if (all.size() < 2) return "";
  for (size_t i = 0; i < all.size(); i++) {
    if (!teams(all[i].event->title, home, away)) return "";
    if (i == 0) both[0] = home, both[1] = away;
    for (auto &x : both)
      if (x != home && x != away) x.clear();
  }
  return !both[0].empty() && !both[1].empty() ? "" : both[0] + both[1];
}

// The big match. The first calendar is the main club, and another club takes over only when it plays within a day and before the main club does
inline const Match *headline(const std::vector<Match> &all, time_t now) {
  const Match *main = nullptr;
  for (auto &m : all)
    if (m.calendar == 0) {
      main = &m;
      break;
    }
  if (all.empty()) return nullptr;
  if (!main) return &all[0];
  if (on_now(*main->event, now) || main->event->at - now <= 3600) return main;
  for (auto &m : all)
    if (!m.event->all_day && m.event->at < main->event->at && m.event->at - now < 86400) return &m;
  return main;
}
// The club a calendar is about. hint is the address: ".../fixtures/bodo-glimt.ics" tells it even when only one match is left
inline std::string calendar_club(const std::vector<Match> &all, size_t calendar, const std::string &hint = "") {
  std::vector<Match> mine;
  for (auto &m : all)
    if (m.calendar == calendar) mine.push_back(m);
  std::string own = own_club(mine), home, away;
  if (!own.empty() || mine.empty() || hint.find("/fixtures/") == std::string::npos || !teams(mine[0].event->title, home, away)) return own;
  std::string name = hint.substr(hint.rfind('/') + 1);
  name.resize(std::min(name.find('.'), name.size()));  // "norge.no.ics" is Norway with Norwegian names
  std::replace(name.begin(), name.end(), '-', ' ');
  int h = same_club(name, home), a = same_club(name, away);
  return h == a ? "" : h > a ? home : away;
}
struct Club {
  std::string name;
  bool main{false};
};
// A match we follow, with its last known score
struct Followed {
  Event event;
  size_t calendar{0};
  Score score;
  bool same(const Event &e) const { return event.at == e.at && event.title == e.title; }
  bool playing() const { return score.state == Score::PLAY || score.state == Score::BREAK; }
  // Asked until the end, also with extra time, penalties and a late answer
  bool open(time_t now) const { return score.state != Score::DONE && score.state != Score::OFF && now < event.at + 4 * 3600; }
};

// Where the match is now. The service tells when it is half-time. Until it has said anything, and without a key, the clock decides
enum class Phase { NONE, PLAY, BREAK };
inline Phase phase_of(const Event &e, const Score *s, time_t now) {
  if (s && s->state == Score::PLAY) return Phase::PLAY;
  if (s && s->state == Score::BREAK) return Phase::BREAK;
  if ((s && s->state != Score::BEFORE) || !on_now(e, now)) return Phase::NONE;
  time_t passed = now - e.at;
  return passed >= 47 * 60 && passed < 62 * 60 ? Phase::BREAK : passed < 112 * 60 ? Phase::PLAY : Phase::NONE;
}
// Minutes played, 0-90. The service doesn't always give the minute. Then the clock is used: two halves of 45, and 17 minutes from the first to the second
inline int played(const Event &e, const Score *s, time_t now) {
  if (s && s->state == Score::DONE) return 90;
  if (s && s->state == Score::BREAK) return 45;
  int m = (int) ((now - e.at) / 60);
  if (s && s->state == Score::PLAY && s->minute > 0) m = s->minute;
  else m = m < 62 ? std::min(m, 45) : m - 17;
  return std::clamp(m, 0, 90);
}
// Who has scored since last time: 1 = home, -1 = away, 0 = nobody. A goal that is taken back is not a goal
inline int goal_in(const Score &before, const Score &now) {
  // An early goal can come with the service's first answer about the match. It counts when the bus also saw the match before it started
  if (!before.known() && before.at != 0 && before.at == now.at && before.state != Score::DONE && before.state != Score::OFF && now.state == Score::PLAY && now.h + now.a == 1) return now.h == 1 ? 1 : -1;
  if (!before.known() || !now.known() || now.h < before.h || now.a < before.a) return 0;
  return now.h > before.h ? 1 : now.a > before.a ? -1 : 0;
}

// A goal waiting to be shown
struct Goal {
  Event event;
  Score score;
  int side{0};
  bool followed{false};  // in the match of a club you follow
  size_t calendar{0};
  uint32_t ms{0};
  time_t seen{0};     // when the bus heard about it
  bool shown{false};  // it has been on the screen
  bool test{false};   // from the button on the settings page
  int film{0};        // drawings in the animation, to see that it ran
};
// The other matches in the leagues you have chosen. kept = the ones we know, and gets the new answer. Returns the goals since last time
inline std::vector<Goal> league_news(std::vector<Score> &kept, const std::vector<Score> &all, const std::vector<std::string> &leagues, const std::vector<Event> &mine, time_t now) {
  std::vector<Goal> goals;
  std::vector<const Score *> skip;
  for (auto &e : mine) skip.push_back(score_of(e, all));
  auto same = [](const Score &a, const Score &b) { return a.at == b.at && a.home == b.home && a.away == b.away; };
  for (auto &s : all) {
    if (std::find(leagues.begin(), leagues.end(), s.league) == leagues.end() || s.home_name.empty() || s.away_name.empty() || std::find(skip.begin(), skip.end(), &s) != skip.end()) continue;
    auto old = std::find_if(kept.begin(), kept.end(), [&](const Score &x) { return same(x, s); });
    if (old == kept.end()) {
      if (kept.size() < 40) kept.push_back(s);
      continue;
    }
    if (int side = goal_in(*old, s)) {
      Goal g;
      g.event.title = s.home_name + " - " + s.away_name;
      g.event.at = s.at;
      g.score = s;
      g.side = side;
      goals.push_back(g);
    }
    if (s.known() || !old->known()) *old = s;
  }
  std::erase_if(kept, [&](const Score &s) {
    if (now - s.at > 6 * 3600 || std::find(leagues.begin(), leagues.end(), s.league) == leagues.end()) return true;
    return std::any_of(skip.begin(), skip.end(), [&](const Score *x) { return x && same(*x, s); });
  });
  return goals;
}
// The project's own list of results, for when the service says nothing about a match that must be over
struct Result {
  Event event;
  int h{0}, a{0};
};
inline bool read_results(const std::string &json, std::vector<Result> &out) {
  JsonDocument d;
  if (deserializeJson(d, json) || !d["results"].is<JsonArray>()) return false;
  out.clear();
  for (JsonArray x : d["results"].as<JsonArray>()) {
    Result r;
    r.event.at = parse_time(x[0] | "");
    std::string home = clean(x[1] | "", 40), away = clean(x[2] | "", 40);
    r.event.title = home + " - " + away;
    if (r.event.at && !home.empty() && !away.empty() && sscanf(x[3] | "", "%d-%d", &r.h, &r.a) == 2 && r.h >= 0 && r.a >= 0 && out.size() < 80) out.push_back(r);
  }
  return true;
}
// Two hours after kick-off it is over, apart from extra time in the cups, which the list waits for
inline bool result_wanted(const Score &s, time_t now) { return !s.known() && s.state == Score::BEFORE && now - s.at >= 2 * 3600 && now - s.at < 6 * 3600; }
// Fills in the matches the service is silent about. Returns how many
inline int use_results(std::vector<Score> &kept, const std::vector<Result> &results, time_t now) {
  int n = 0;
  for (auto &r : results)
    if (const Score *s = score_of(r.event, kept); s && result_wanted(*s, now)) {
      Score &x = kept[s - kept.data()];
      x.h = r.h, x.a = r.a, x.state = Score::DONE;
      n++;
    }
  return n;
}
// Is one of them played now, or about to start? Then the service is asked every minute
inline bool league_live(const std::vector<Score> &kept, time_t now) {
  for (auto &s : kept)
    if (s.state != Score::DONE && s.state != Score::OFF && s.at <= now && now < s.at + 3 * 3600) return true;
  return false;
}

// A result is news until twelve o'clock the day after
inline bool result_fresh(const Event &e, const TimeZone &zone, time_t now) { return now >= e.at && to_local(zone, now) < (local_day(zone, e.at) + 1) * 86400 + 12 * 3600; }
// A win for this club stays as the big picture for about two hours after the match, that is four hours after kick-off
inline bool win_now(const Followed &x, const std::string &club, time_t now) {
  std::string home, away;
  if (club.empty() || !x.score.known() || x.score.state != Score::DONE || now < x.event.at || now >= x.event.at + 4 * 3600 || !teams(x.event.title, home, away)) return false;
  int h = same_club(club, home), a = same_club(club, away);
  return h > a ? x.score.h > x.score.a : a > h && x.score.a > x.score.h;
}

// Who scored, from the calendars. Empty until somebody has written it down
inline std::string scorers(const Event &e, const std::vector<const std::vector<Event> *> &calendars) {
  for (auto *k : calendars)
    for (auto &x : *k)
      if (!x.goals.empty() && x.at == e.at && x.title == e.title) return x.goals;
  return "";
}
// A match has been played, and its scorers are not here yet. Then the calendars are read more often
inline bool scorers_missing(const std::vector<Event> &all, const TimeZone &zone, time_t now) {
  return std::any_of(all.begin(), all.end(), [&](const Event &e) { return !e.all_day && e.goals.empty() && e.score != "0-0" && result_fresh(e, zone, now); });
}

// The last result in the calendars, for those without a key. The main club comes first
inline bool calendar_result(const std::vector<const std::vector<Event> *> &calendars, const TimeZone &zone, time_t now, Followed &out) {
  bool found = false;
  for (size_t i = 0; i < calendars.size() && !found; i++)
    for (auto &e : *calendars[i]) {
      int h, a;
      if (e.score.empty() || e.at + EVENT_ON > now || !result_fresh(e, zone, now) || sscanf(e.score.c_str(), "%d-%d", &h, &a) != 2) continue;
      out = {e, i, {}};
      out.score.state = Score::DONE, out.score.h = h, out.score.a = a;
      found = true;
    }
  return found;
}

// ---------- the answers. in can be a string, or read straight from the network ----------
template<class In> bool scores_read(In &&in, std::vector<Score> &out) {
  JsonDocument filter, d;
  JsonObject f = filter["matches"][0].to<JsonObject>();
  f["utcDate"] = f["status"] = f["minute"] = true;
  f["score"]["fullTime"] = f["competition"]["code"] = true;
  for (const char *k : {"homeTeam", "awayTeam"}) f[k]["name"] = f[k]["shortName"] = true;
  if (deserializeJson(d, in, DeserializationOption::Filter(filter), DeserializationOption::NestingLimit(12)) || !d["matches"].is<JsonArray>()) return false;
  out.clear();
  for (JsonObject m : d["matches"].as<JsonArray>()) {
    Score s;
    std::string state = m["status"] | "";
    s.state = state == "IN_PLAY" || state == "LIVE" ? Score::PLAY : state == "PAUSED" ? Score::BREAK : state == "FINISHED" || state == "AWARDED" ? Score::DONE : state == "SCHEDULED" || state == "TIMED" ? Score::BEFORE : Score::OFF;
    s.at = parse_time(m["utcDate"] | "");
    s.minute = m["minute"].is<int>() ? m["minute"].as<int>() : atoi(m["minute"] | "0");
    s.home = clean(m["homeTeam"]["name"] | "", 60) + " " + clean(m["homeTeam"]["shortName"] | "", 40);
    s.away = clean(m["awayTeam"]["name"] | "", 60) + " " + clean(m["awayTeam"]["shortName"] | "", 40);
    s.league = clean(m["competition"]["code"] | "", 8);
    s.home_name = clean(m["homeTeam"]["shortName"] | (m["homeTeam"]["name"] | ""), 30);
    s.away_name = clean(m["awayTeam"]["shortName"] | (m["awayTeam"]["name"] | ""), 30);
    if (s.state == Score::PLAY || s.state == Score::BREAK || s.state == Score::DONE) {
      s.h = m["score"]["fullTime"]["home"] | -1;
      s.a = m["score"]["fullTime"]["away"] | -1;
    }
    if (s.at && out.size() < 80) out.push_back(s);
  }
  return true;
}
template<class In> bool table_read(In &&in, std::vector<TableRow> &out) {
  JsonDocument filter, d;
  JsonObject f = filter["standings"][0].to<JsonObject>();
  f["type"] = true;
  JsonObject r = f["table"][0].to<JsonObject>();
  r["position"] = r["points"] = r["playedGames"] = true;
  r["team"]["name"] = r["team"]["shortName"] = true;
  if (deserializeJson(d, in, DeserializationOption::Filter(filter), DeserializationOption::NestingLimit(12)) || !d["standings"].is<JsonArray>()) return false;
  out.clear();
  for (JsonObject s : d["standings"].as<JsonArray>()) {
    if (strcmp(s["type"] | "", "TOTAL") != 0) continue;
    for (JsonObject x : s["table"].as<JsonArray>()) {
      TableRow t;
      t.place = x["position"] | 0;
      t.points = x["points"] | 0;
      t.played = x["playedGames"] | 0;
      std::string name = clean(x["team"]["name"] | "", 60);
      t.name = clean(x["team"]["shortName"] | name.c_str(), 30);
      t.names = name + " " + t.name;
      if (out.size() < 40) out.push_back(t);
    }
    break;
  }
  return true;
}
inline bool safe_key(const std::string &s) {
  if (s.size() < 16 || s.size() > 64) return false;
  for (unsigned char c : s)
    if (!isalnum(c)) return false;
  return true;
}
inline bool safe_league(const std::string &s) {
  if (s.size() < 2 || s.size() > 4) return false;
  for (unsigned char c : s)
    if (!isupper(c) && !isdigit(c)) return false;
  return true;
}
// "PL,CL" -> PL, CL
inline std::vector<std::string> leagues_of(const std::string &s) {
  std::vector<std::string> out;
  for (size_t from = 0; from <= s.size() && out.size() < 3;) {
    size_t to = std::min(s.find(',', from), s.size());
    std::string x = s.substr(from, to - from);
    if (safe_league(x) && std::find(out.begin(), out.end(), x) == out.end()) out.push_back(x);
    from = to + 1;
  }
  return out;
}
inline const char *league_name(const std::string &code) {
  static const char *const ALL[][2] = {{"PL", "Premier League"}, {"ELC", "Championship"}, {"CL", "Champions League"}, {"BL1", "Bundesliga"}, {"SA", "Serie A"}, {"PD", "La Liga"}, {"FL1", "Ligue 1"}, {"DED", "Eredivisie"}, {"PPL", "Primeira Liga"}, {"BSA", "Brasileir\u00e3o"}};
  for (auto &x : ALL)
    if (code == x[0]) return x[1];
  return "";
}
// The Champions League has one big table until everybody has played eight matches. After that it is knock-out
inline bool table_over(const std::string &league, const std::vector<TableRow> &rows) {
  return league == "CL" && !rows.empty() && std::all_of(rows.begin(), rows.end(), [](const TableRow &r) { return r.played >= 8; });
}
}  // namespace tinybus
