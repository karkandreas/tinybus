// The way to an event in a calendar, and the last departure home. Norway only: Entur finds the place and plans the trip.
// No hardware in here, so the file can be tested on an ordinary computer (see tests/).
#pragma once
#include "tinybus_calendar.h"
#include <cmath>

namespace tinybus {

struct Way {
  time_t leave{0};    // walk out of the door. 0 = no way found
  time_t home{0};     // the last departure home, 0 = unknown
  std::string line;   // the first one to take
};
static constexpr int MAX_WAY_KM = 60, MAX_WAY_MINUTES = 180;  // farther away, it's another place with the same name

// Lower case, Norwegian letters too
inline std::string fold(const std::string &in) {
  std::string s = lower(in);
  for (size_t i = 1; i < s.size(); i++)
    if ((unsigned char) s[i - 1] == 0xC3 && (unsigned char) s[i] >= 0x80 && (unsigned char) s[i] <= 0x9E && (unsigned char) s[i] != 0x97) s[i] = (char) (s[i] + 0x20);
  return s;
}
inline std::vector<std::string> words_of(const std::string &in) {
  std::vector<std::string> out{""};
  for (unsigned char c : fold(in)) {
    if (isalnum(c) || c >= 0x80) out.back() += (char) c;
    else if (!out.back().empty()) out.push_back("");
  }
  if (out.back().empty()) out.pop_back();
  return out;
}
// What to search for, best first. "Parken kulturhus, Parkgata 3B, 6003 Ålesund, Norge"
// gives "Parken kulturhus Ålesund" and "Parkgata 3B Ålesund"
inline std::vector<std::string> place_searches(const std::string &place) {
  std::vector<std::string> parts, out;
  if (place.find("://") != std::string::npos) return out;  // a meeting on the web
  for (size_t i = 0; i <= place.size();) {
    size_t e = std::min(place.find(',', i), place.size());
    std::string p = place.substr(i, e - i);
    while (!p.empty() && p.front() == ' ') p.erase(0, 1);
    while (!p.empty() && p.back() == ' ') p.pop_back();
    if (!p.empty()) parts.push_back(p);
    i = e + 1;
  }
  std::string town;
  for (size_t i = 0; i < parts.size() && town.empty(); i++) {
    const std::string &p = parts[i];
    size_t n = 0;
    while (n < p.size() && isdigit((unsigned char) p[n])) n++;
    if (n == 4 && p.size() > 5 && p[4] == ' ') {
      town = p.substr(5);
      parts.resize(i);  // the country comes after it
    }
  }
  auto add = [&](const std::string &p) {
    std::string s = town.empty() ? p : p + " " + town;
    if (s.size() >= 4 && std::find(out.begin(), out.end(), s) == out.end()) out.push_back(s);
  };
  if (!parts.empty()) add(parts[0]);
  for (size_t i = 1; i < parts.size() && i < 4; i++)
    if (parts[i].find_first_of("0123456789") != std::string::npos) add(parts[i]);
  if (town.empty() && parts.size() == 2 && out.size() == 1) add(parts[0] + " " + parts[1]);  // "Parken kulturhus, Ålesund"
  return out;
}
inline double km_between(const Position &a, const Position &b) {
  double k = 3.14159265 / 180e6, dy = (a.lat - b.lat) * k, dx = (a.lon - b.lon) * k * std::cos((a.lat + b.lat) / 2.0 * k);
  return 6371 * std::sqrt(dx * dx + dy * dy);
}
inline std::string place_url(const std::string &search, const Position &near) {
  return "https://api.entur.io/geocoder/v1/autocomplete?lang=no&size=5&focus.point.lat=" + degrees(near.lat) + "&focus.point.lon=" + degrees(near.lon) + "&text=" + url_encode(search);
}
// The first answer that has every word we asked for, and isn't too far away
inline Position place_read(const std::string &answer, const std::string &search, const Position &near) {
  JsonDocument d;
  if (deserializeJson(d, answer, DeserializationOption::NestingLimit(16))) return {};
  auto wanted = words_of(search);
  for (JsonObject f : d["features"].as<JsonArray>()) {
    auto has = words_of(f["properties"]["label"] | "");
    bool all = !wanted.empty();
    for (auto &w : wanted) all = all && std::find(has.begin(), has.end(), w) != has.end();
    Position p;
    p.lon = (int) std::lround((f["geometry"]["coordinates"][0] | 0.0) * 1e6);
    p.lat = (int) std::lround((f["geometry"]["coordinates"][1] | 0.0) * 1e6);
    if (all && p.known() && km_between(p, near) <= MAX_WAY_KM) return p;
  }
  return {};
}
inline std::string stop_query(const std::string &id) { return "{\"query\":\"{stopPlace(id:\\\"" + id + "\\\"){latitude longitude}}\"}"; }
inline Position stop_read(const std::string &answer) {
  JsonDocument d;
  Position p;
  if (deserializeJson(d, answer, DeserializationOption::NestingLimit(16))) return p;
  p.lat = (int) std::lround((d["data"]["stopPlace"]["latitude"] | 0.0) * 1e6);
  p.lon = (int) std::lround((d["data"]["stopPlace"]["longitude"] | 0.0) * 1e6);
  return p;
}
// Between our own stop and the place, to be there at the given time
inline std::string way_query(const std::string &stop, const Position &place, bool home, time_t there, int window) {
  std::string a = "{place:\\\"" + stop + "\\\"}", b = "{name:\\\"x\\\",coordinates:{latitude:" + degrees(place.lat) + ",longitude:" + degrees(place.lon) + "}}";
  return "{\"query\":\"{trip(arriveBy:true," + entur_when("dateTime", there) + "from:" + (home ? b : a) + ",to:" + (home ? a : b) +
         ",numTripPatterns:6,maximumTransfers:3,searchWindow:" + std::to_string(window) +
         "){tripPatterns{expectedEndTime legs{mode duration expectedStartTime line{publicCode} fromEstimatedCall{cancellation}}}}}\"}";
}
// False = the answer cannot be used. No way found leaves leave at 0.
// walk is the minutes to our own stop, 0 on the way home
inline bool way_read(const std::string &answer, int walk, time_t there, Way &out) {
  JsonDocument d;
  if (deserializeJson(d, answer, DeserializationOption::NestingLimit(16)) || d["data"]["trip"].isNull()) return false;
  out = Way{};
  for (JsonObject p : d["data"]["trip"]["tripPatterns"].as<JsonArray>()) {
    time_t end = parse_time(p["expectedEndTime"] | ""), leave = 0, ride = 0;
    std::string line;
    int on_foot = 0;
    bool cancelled = false;
    for (JsonObject l : p["legs"].as<JsonArray>()) {
      if (strcmp(l["mode"] | "", "foot") == 0) {
        if (!ride) on_foot += l["duration"] | 0;
        continue;
      }
      if (l["fromEstimatedCall"]["cancellation"] | false) cancelled = true;
      if (ride) continue;
      ride = parse_time(l["expectedStartTime"] | "");
      line = clean(l["line"]["publicCode"] | "", 10);
    }
    if (!ride) {
      if (on_foot > 0 && on_foot <= 20 * 60) {  // near enough to walk
        out = Way{};
        return true;
      }
      continue;
    }
    leave = ride - on_foot - walk * 60;
    if (cancelled || end == 0 || end > there || end - leave > MAX_WAY_MINUTES * 60 || leave <= out.leave) continue;
    out.leave = leave;
    out.home = ride;
    out.line = line;
  }
  return true;
}
}  // namespace tinybus
