// Scores and league tables from football-data.org, with the user's own key.
// No hardware in here, so the file can be tested on an ordinary computer (see tests/).
#pragma once
#include "tinybus_way.h"

namespace tinybus {

struct Score {
  enum State { BEFORE, PLAY, BREAK, DONE, OFF } state{BEFORE};
  time_t at{0};
  std::string home, away;  // every name the service has for the club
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

// ---------- the answers. in can be a string, or read straight from the network ----------
template<class In> bool scores_read(In &&in, std::vector<Score> &out) {
  JsonDocument filter, d;
  JsonObject f = filter["matches"][0].to<JsonObject>();
  f["utcDate"] = f["status"] = f["minute"] = true;
  f["score"]["fullTime"] = true;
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
}  // namespace tinybus
