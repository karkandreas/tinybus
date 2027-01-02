// TinyBus core: settings, requests to the timetable services, parsing and choice of departure.
// No hardware in here, so the file can be tested on an ordinary computer (see tests/).
#pragma once
#include <ArduinoJson.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

namespace tinybus {

static constexpr size_t MAX_TRIPS = 4;
static constexpr size_t MAX_CALENDARS = 6, MAX_NEWS = 3, MAX_CALENDAR_URL = 300;
enum Source { ENTUR = 0, TRANSITOUS = 1 };  // Norway / everywhere else
enum Mode { M_OTHER, M_BUS, M_TRAM, M_METRO, M_RAIL, M_BOAT };

// A position in millionths of a degree. 0, 0 = not known
struct Position {
  int lat{0}, lon{0};
  bool known() const { return lat != 0 || lon != 0; }
  bool operator==(const Position &o) const = default;
};

struct Trip {
  std::string from_id, from_name;
  std::string to_id, to_name;                // Entur only. Empty = all departures
  std::string platform, platform_name;       // one quay/platform, i.e. one direction
  Position from_at, platform_at;             // Transitous: stop ids can change when the timetables do, the place rarely does
  std::vector<std::string> towards;          // Transitous: headsigns, used when the stop has no platform ids
  std::vector<std::string> lines;            // Entur: line ids. Transitous: line names. Empty = all
  int walk{3};                               // minutes on foot
  bool changes{false};                       // Entur only: allow changes on the way
  int show_from{0}, show_to{0};              // minutes after midnight, equal = all day
  int days{127};                             // bit 0 = Monday
};

// Offsets are minutes east of UTC. A rule is month, week (5 = last), weekday (0 = Sunday), seconds after local midnight
struct TimeZone {
  int std{60}, dst{120};
  int start[4]{3, 5, 0, 7200}, end[4]{10, 5, 0, 10800};
};

struct Calendar {
  std::string url;     // .ics
  std::string filter;  // only events with this in the text. Empty = all
  bool way{false};     // Entur only: show how to get there
  int early{15};       // minutes to be there before it starts
  bool operator==(const Calendar &o) const = default;
};

enum { CITY = 0, FOOTBALL = 1 };
// The pictures that take turns, and how many seconds each of them stays. 0 = never
enum Show { SHOW_MAIN, SHOW_FIXTURES, SHOW_TABLE, SHOW_RESULT, SHOW_PICTURE, SHOW_BUS, SHOW_EVENT, SHOW_LIST, SHOW_NEWS, SHOW_LEAGUE, SHOWS };  // new ones last: the numbers are in the saved settings
static constexpr int SHOW_SECONDS[SHOWS] = {9, 9, 9, 10, 8, 12, 8, 7, 9, 9}, SHOW_MOST[SHOWS] = {60, 60, 60, 60, 24, 60, 24, 24, 24, 60};
struct Config {
  int mode{CITY};                            // what the screen is about: departures, or matches from the calendars
  std::string league;                        // football: the tables to show, up to three codes from football-data.org: "PL,CL"
  int club{0};                               // football: the colour of your own club in the table, see CLUB_COLOURS
  bool hide{false};                          // football: no scores and no table, for those who watch later
  int rivals{2};                             // football: the live matches of so many of the nearest clubs in the table, 0 none, 20 all
  int tv{0};                                 // football, Norway: the services you have, 1 Viaplay, 2 TV 2, 3 both. Their name is shown with the match
  bool match_only{true};                     // football: nothing but the match while it is played. Tables and the rest at half-time and afterwards
  int source{TRANSITOUS};
  int language{0};                           // 0 English, 1 Norwegian, 2 German, 3 Spanish
  bool clock12{false};
  TimeZone tz;
  std::string greeting;
  int light{100}, light_night{25};
  int night_from{23 * 60}, night_to{6 * 60};
  int list{1};                               // list of departures: 0 never, 1 in the period below, 2 always
  int list_from{17 * 60}, list_to{4 * 60};
  std::string mark, mark_name;               // departures towards "mark" are highlighted and shown as "mark_name"
  int show[SHOWS]{SHOW_SECONDS[0], SHOW_SECONDS[1], SHOW_SECONDS[2], SHOW_SECONDS[3], SHOW_SECONDS[4], SHOW_SECONDS[5], SHOW_SECONDS[6], SHOW_SECONDS[7], SHOW_SECONDS[8], SHOW_SECONDS[9]};
  std::vector<std::string> news;             // the addresses of news feeds (RSS or Atom). Empty = no news
  bool auto_update{true};                    // look for a new version once a day and install it. On for a new bus, but off when the saved settings are from before this existed
  bool beta{false};                          // which versions: the betas too, or only the tested ones
  std::string news_words;                    // only headlines with one of these. Empty = those that name your clubs
  std::vector<Trip> trips;
  std::vector<Calendar> calendars;
};

struct Departure {
  time_t at{0}, planned{0}, arrives{0};
  bool live{false}, cancelled{false};
  bool marked{false}, last{false};
  std::string line, to, stop;
  Mode mode{M_OTHER};
};

// ---------- text ----------
// Ids are sent to the services, so they are limited to harmless characters
inline bool safe_id(const std::string &s, int source) {
  if (s.empty() || s.size() > (source == ENTUR ? 60 : 160)) return false;
  for (unsigned char c : s) {
    if (source == TRANSITOUS) {  // is percent-encoded before use
      if (c < 0x20 || c == 0x7f) return false;
    } else if (!(isalnum(c) || c == ':' || c == '_' || c == '-' || c == '.')) {
      return false;
    }
  }
  return true;
}
// Cuts without splitting a UTF-8 character, and drops control characters
inline std::string clean(const char *in, size_t max) {
  std::string out;
  if (in == nullptr) return out;
  for (const char *p = in; *p; p++)
    if ((unsigned char) *p >= 0x20 && *p != 0x7f) out += *p;
  if (out.size() > max) {
    while (max > 0 && ((unsigned char) out[max] & 0xC0) == 0x80) max--;
    out.resize(max);
  }
  return out;
}
inline int clamp(int v, int low, int high) { return v < low ? low : (v > high ? high : v); }
inline std::string url_encode(const std::string &s) {
  std::string out;
  char b[4];
  for (unsigned char c : s) {
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += (char) c;
    } else {
      snprintf(b, sizeof(b), "%%%02X", c);
      out += b;
    }
  }
  return out;
}

inline std::string lower(std::string s) {
  for (auto &c : s) c = (char) tolower((unsigned char) c);
  return s;
}
// webcal:// is https:// under another name. Empty = not a link we can use
inline std::string calendar_url(std::string s) {
  while (!s.empty() && isspace((unsigned char) s.back())) s.pop_back();
  size_t i = 0;
  while (i < s.size() && isspace((unsigned char) s[i])) i++;
  s.erase(0, i);
  std::string l = lower(s.substr(0, 10));
  if (l.rfind("webcal://", 0) == 0) s = "https://" + s.substr(9);
  else if (l.rfind("webcals://", 0) == 0) s = "https://" + s.substr(10);
  else if (l.rfind("https://", 0) != 0 && l.rfind("http://", 0) != 0) return "";
  if (s.size() > MAX_CALENDAR_URL || s.size() < 12) return "";
  for (unsigned char c : s)
    if (c <= 0x20 || c >= 0x7f || c == '"' || c == '<' || c == '>' || c == '\\') return "";
  return s;
}

// ---------- your own picture: 240 x 240, one byte per pixel, 256 colours ----------
static constexpr int OWN_PARTS = 15, OWN_ROWS = 16, OWN_PART = OWN_ROWS * 240, OWN_COLOURS = 768;
inline bool base64_read(const char *in, std::string &out) {
  out.clear();
  uint32_t bits = 0;
  int n = 0;
  size_t len = strlen(in);
  while (len > 0 && in[len - 1] == '=') len--;
  out.reserve(len * 3 / 4);
  for (size_t i = 0; i < len; i++) {
    char c = in[i];
    int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
    if (v < 0) return false;
    bits = bits << 6 | (uint32_t) v;
    if ((n += 6) >= 8) out += (char) (bits >> (n -= 8) & 255);
  }
  return true;
}

inline std::string base64_write(const std::string &in) {
  static const char ABC[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve((in.size() + 2) / 3 * 4);
  for (size_t i = 0; i < in.size(); i += 3) {
    uint32_t v = 0;
    for (size_t k = 0; k < 3; k++) v = v << 8 | (i + k < in.size() ? (uint8_t) in[i + k] : 0);
    for (size_t k = 0; k < 4; k++) out += i + k > in.size() ? '=' : ABC[v >> (18 - 6 * k) & 63];
  }
  return out;
}

// ---------- settings ----------
inline void write_position(const Position &p, JsonArray a) {
  a.add(p.lat);
  a.add(p.lon);
}
inline Position read_position(JsonVariant v) {
  Position p;
  p.lat = v[0] | 0;
  p.lon = v[1] | 0;
  if (p.lat < -90000000 || p.lat > 90000000 || p.lon < -180000000 || p.lon > 180000000) p = Position();
  return p;
}
inline void write_config(const Config &o, JsonObject j) {
  j["mode"] = o.mode;
  j["league"] = o.league;
  j["club"] = o.club;
  j["hide"] = o.hide;
  j["matchOnly"] = o.match_only;
  j["rivals"] = o.rivals;
  j["tv"] = o.tv;
  j["source"] = o.source;
  j["language"] = o.language;
  j["clock12"] = o.clock12;
  JsonObject z = j["tz"].to<JsonObject>();
  z["std"] = o.tz.std;
  z["dst"] = o.tz.dst;
  for (int i = 0; i < 4; i++) {
    z["start"][i] = o.tz.start[i];
    z["end"][i] = o.tz.end[i];
  }
  j["greeting"] = o.greeting;
  j["light"] = o.light;
  j["lightNight"] = o.light_night;
  j["nightFrom"] = o.night_from;
  j["nightTo"] = o.night_to;
  j["list"] = o.list;
  j["listFrom"] = o.list_from;
  j["listTo"] = o.list_to;
  j["mark"] = o.mark;
  j["markName"] = o.mark_name;
  JsonArray n = j["news"].to<JsonArray>();
  for (auto &s : o.news) n.add(s);
  j["newsWords"] = o.news_words;
  j["autoUpdate"] = o.auto_update;
  j["beta"] = o.beta;
  for (int i = 0; i < SHOWS; i++) j["show"][i] = o.show[i];
  JsonArray a = j["trips"].to<JsonArray>();
  for (auto &r : o.trips) {
    JsonObject x = a.add<JsonObject>();
    x["fromId"] = r.from_id;
    x["from"] = r.from_name;
    x["toId"] = r.to_id;
    x["to"] = r.to_name;
    x["platformId"] = r.platform;
    x["platform"] = r.platform_name;
    write_position(r.from_at, x["fromAt"].to<JsonArray>());
    write_position(r.platform_at, x["platformAt"].to<JsonArray>());
    JsonArray t = x["towards"].to<JsonArray>();
    for (auto &s : r.towards) t.add(s);
    JsonArray l = x["lines"].to<JsonArray>();
    for (auto &s : r.lines) l.add(s);
    x["walk"] = r.walk;
    x["changes"] = r.changes;
    x["showFrom"] = r.show_from;
    x["showTo"] = r.show_to;
    x["days"] = r.days;
  }
  JsonArray k = j["calendars"].to<JsonArray>();
  for (auto &c : o.calendars) {
    JsonObject x = k.add<JsonObject>();
    x["url"] = c.url;
    x["filter"] = c.filter;
    x["way"] = c.way;
    x["early"] = c.early;
  }
}
inline std::string config_json(const Config &o) {
  JsonDocument d;
  write_config(o, d.to<JsonObject>());
  std::string s;
  serializeJson(d, s);
  return s;
}
inline bool read_config(const std::string &text, Config &out) {
  JsonDocument d;
  if (deserializeJson(d, text) || !d.is<JsonObject>()) return false;
  Config o;
  o.mode = clamp(d["mode"] | 0, 0, 1);
  o.league = clean(d["league"] | "", 14);
  for (unsigned char c : o.league)
    if (!isupper(c) && !isdigit(c) && c != ',') {
      o.league.clear();
      break;
    }
  o.club = std::clamp<int>(d["club"] | 0, 0, 5);
  o.hide = d["hide"] | false;
  o.match_only = d["matchOnly"] | true;
  o.rivals = clamp(d["rivals"] | 2, 0, 20);
  o.tv = clamp(d["tv"] | 0, 0, 3);
  o.source = clamp(d["source"] | (int) TRANSITOUS, 0, 1);
  o.language = clamp(d["language"] | 0, 0, 3);
  o.clock12 = d["clock12"] | false;
  JsonObject z = d["tz"];
  if (!z.isNull()) {
    o.tz.std = clamp(z["std"] | 60, -14 * 60, 15 * 60);
    o.tz.dst = clamp(z["dst"] | o.tz.std, -14 * 60, 15 * 60);
    static const int LOW[4] = {1, 1, 0, -7 * 86400}, HIGH[4] = {12, 5, 6, 7 * 86400};
    for (int i = 0; i < 4; i++) {
      o.tz.start[i] = clamp(z["start"][i] | 1, LOW[i], HIGH[i]);
      o.tz.end[i] = clamp(z["end"][i] | 1, LOW[i], HIGH[i]);
    }
  }
  o.greeting = clean(d["greeting"] | "", 40);
  o.light = clamp(d["light"] | 100, 10, 100);
  o.light_night = clamp(d["lightNight"] | 25, 0, 100);
  o.night_from = clamp(d["nightFrom"] | 1380, 0, 1439);
  o.night_to = clamp(d["nightTo"] | 360, 0, 1439);
  o.list = clamp(d["list"] | 1, 0, 2);
  o.list_from = clamp(d["listFrom"] | 1020, 0, 1439);
  o.list_to = clamp(d["listTo"] | 240, 0, 1439);
  o.mark = clean(d["mark"] | "", 30);
  o.mark_name = clean(d["markName"] | "", 20);
  o.auto_update = d["autoUpdate"] | false;
  o.beta = d["beta"] | false;
  o.news_words = clean(d["newsWords"] | "", 120);
  for (JsonVariant v : d["news"].as<JsonArray>()) {
    std::string s = calendar_url(v | "");
    if (!s.empty() && o.news.size() < MAX_NEWS && std::find(o.news.begin(), o.news.end(), s) == o.news.end()) o.news.push_back(s);
  }
  for (int i = 0; i < SHOWS; i++) {
    int s = d["show"][i] | SHOW_SECONDS[i];
    o.show[i] = s <= 0 && i != SHOW_MAIN ? 0 : clamp(s, 3, SHOW_MOST[i]);
  }
  for (JsonObject x : d["trips"].as<JsonArray>()) {
    if (o.trips.size() >= MAX_TRIPS) break;
    Trip r;
    r.from_id = x["fromId"] | "";
    if (!safe_id(r.from_id, o.source)) continue;
    r.from_name = clean(x["from"] | "", 60);
    if (o.source == ENTUR) {
      r.to_id = x["toId"] | "";
      if (!safe_id(r.to_id, o.source)) r.to_id.clear();
      r.to_name = clean(x["to"] | "", 60);
      r.changes = x["changes"] | false;
    } else {
      r.from_at = read_position(x["fromAt"]);
      r.platform_at = read_position(x["platformAt"]);
      for (JsonVariant v : x["towards"].as<JsonArray>()) {
        std::string s = clean(v | "", 80);
        if (!s.empty() && r.towards.size() < 8) r.towards.push_back(s);
      }
    }
    r.platform = x["platformId"] | "";
    if (!safe_id(r.platform, o.source)) r.platform.clear();
    r.platform_name = clean(x["platform"] | "", 60);
    for (JsonVariant v : x["lines"].as<JsonArray>()) {
      std::string s = v | "";
      if (safe_id(s, o.source) && r.lines.size() < 12) r.lines.push_back(s);
    }
    r.walk = clamp(x["walk"] | 3, 0, 60);
    r.show_from = clamp(x["showFrom"] | 0, 0, 1439);
    r.show_to = clamp(x["showTo"] | 0, 0, 1439);
    r.days = clamp(x["days"] | 127, 0, 127);
    o.trips.push_back(r);
  }
  for (JsonObject x : d["calendars"].as<JsonArray>()) {
    if (o.calendars.size() >= MAX_CALENDARS) break;
    Calendar c;
    c.url = calendar_url(x["url"] | "");
    c.filter = clean(x["filter"] | "", 40);
    c.way = x["way"] | false;
    c.early = clamp(x["early"] | 15, 0, 180);
    if (!c.url.empty()) o.calendars.push_back(c);
  }
  out = o;
  return true;
}

// Whose turn it is on the football bus. The big match comes back between all the others
struct Turn {
  int what{SHOW_MAIN};
  size_t slot{0};  // the number of the big picture in this round
  size_t round{0};  // so that lists with several pages can turn them
};
// news: how long the headlines need, when that is more than what is chosen
inline Turn turn_of(const Config &o, const bool (&have)[SHOWS], time_t now, int news = 0) {
  static const int ORDER[] = {SHOW_PICTURE, SHOW_LEAGUE, SHOW_FIXTURES, SHOW_RESULT, SHOW_TABLE, SHOW_NEWS, SHOW_BUS};
  auto seconds = [&](int i) { return i == SHOW_NEWS ? std::max(o.show[i], news) : o.show[i]; };
  int total = 0;
  for (int i : ORDER)
    if (have[i] && o.show[i] > 0) total += o.show[SHOW_MAIN] + seconds(i);
  Turn t;
  if (total == 0) {
    t.round = (size_t) (now / std::max(3, o.show[SHOW_MAIN]));
    return t;
  }
  t.round = (size_t) (now / total);
  int left = (int) (now % total);
  for (int i : ORDER) {
    if (!have[i] || o.show[i] <= 0) continue;
    if ((left -= o.show[SHOW_MAIN]) < 0) return t;
    if ((left -= seconds(i)) < 0) {
      t.what = i;
      return t;
    }
    t.slot++;
  }
  return t;
}

// ---------- kitchen timer and stopwatch. All times in milliseconds since power-up ----------
struct Timer {
  enum State { OFF, DOWN, UP, DONE } state{OFF};
  bool paused{false};
  int64_t from{0}, length{0}, kept{0};  // kept = what had passed when it was paused
  std::string name;
  int64_t passed(int64_t ms) const { return paused ? kept : ms - from; }
  int seconds_left(int64_t ms) const { return state == DOWN ? (int) std::max<int64_t>(0, (length - passed(ms) + 999) / 1000) : 0; }
  void start(int64_t ms, int seconds, const std::string &title) {
    *this = Timer();
    state = seconds > 0 ? DOWN : UP;
    from = ms;
    length = (int64_t) clamp(seconds, 0, 24 * 3600 - 1) * 1000;
    name = title;
  }
  void pause(int64_t ms) {
    if (state != DOWN && state != UP) return;
    if (paused) from = ms - kept;
    else kept = ms - from;
    paused = !paused;
  }
  // More time, also when it has just finished: then it runs for that long from now
  void add(int64_t ms, int seconds) {
    if (state == DONE) start(ms, std::max(1, seconds), std::string(name));
    else if (state == DOWN) length = std::clamp<int64_t>(length + (int64_t) seconds * 1000, passed(ms), 24 * 3600000 - 1000);
  }
  // Called often. True at the moment it finishes. The alarm stops by itself after ten minutes
  bool tick(int64_t ms) {
    if (state == DOWN && !paused && ms - from >= length) {
      state = DONE;
      from += length;
      return true;
    }
    if (state == DONE && ms - from > 600000) *this = Timer();
    return false;
  }
};
// 0:45, 12:05, 1:02:03
inline std::string time_text(int seconds) {
  char b[16];
  if (seconds < 3600) snprintf(b, sizeof(b), "%d:%02d", seconds / 60, seconds % 60);
  else snprintf(b, sizeof(b), "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
  return b;
}

// Is the time within [from, to)? Also works past midnight. Equal times = always.
inline bool in_period(int now, int from, int to) {
  if (from == to) return true;
  if (from < to) return now >= from && now < to;
  return now >= from || now < to;
}
// weekday: 0 = Monday
inline bool trip_shown(const Trip &r, int minute, int weekday) { return ((r.days >> weekday) & 1) && in_period(minute, r.show_from, r.show_to); }

// ---------- time ----------
inline int64_t days_from_1970(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned) (y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t) era * 146097 + (int64_t) doe - 719468;
}
// "2026-12-26T07:26:00+01:00", also with "Z" or without seconds -> seconds since 1970, 0 on error
inline time_t parse_time(const char *s) {
  int y, mo, d, h, mi, se = 0, oh = 0, om = 0, n = 0;
  if (s == nullptr || sscanf(s, "%4d-%2d-%2dT%2d:%2d%n", &y, &mo, &d, &h, &mi, &n) != 5) return 0;
  const char *p = s + n;
  if (*p == ':') {
    if (sscanf(p, ":%2d%n", &se, &n) != 1) return 0;
    p += n;
  }
  while (*p == '.' || (*p >= '0' && *p <= '9')) p++;
  int sign = 1;
  if (*p == '+' || *p == '-') {
    sign = *p == '-' ? -1 : 1;
    if (sscanf(p + 1, "%2d:%2d", &oh, &om) != 2 && sscanf(p + 1, "%2d%2d", &oh, &om) != 2) return 0;
  }
  return (time_t) (days_from_1970(y, mo, d) * 86400 + h * 3600 + mi * 60 + se - sign * (oh * 3600 + om * 60));
}
inline std::string iso_utc(time_t t) {
  char b[24];
  tm u;
  gmtime_r(&t, &u);
  strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%SZ", &u);
  return b;
}

// ---------- modes ----------
inline Mode mode_from(const char *m) {
  std::string s;
  for (; *m; m++) s += (char) tolower(*m);
  if (s == "bus" || s == "coach" || s == "trolleybus") return M_BUS;
  if (s == "tram") return M_TRAM;
  if (s == "metro" || s == "subway") return M_METRO;
  if (s == "water" || s == "ferry") return M_BOAT;
  if (s == "suburban" || s == "long_distance" || s.find("rail") != std::string::npos) return M_RAIL;
  return M_OTHER;
}

// ---------- Entur (Norway) ----------
inline std::string entur_lines(const Trip &r) {
  if (r.lines.empty()) return "";
  std::string s = ",whiteListed:{lines:[";
  for (size_t i = 0; i < r.lines.size(); i++) s += (i ? ",\\\"" : "\\\"") + r.lines[i] + "\\\"";
  return s + "]}";
}
inline std::string entur_when(const char *name, time_t start) { return start ? std::string(name) + ":\\\"" + iso_utc(start) + "\\\"," : ""; }
// GraphQL body. All ids have passed safe_id. window in minutes, start 0 = now.
inline std::string entur_query(const Trip &r, int window, time_t start = 0) {
  std::string q = "{\"query\":\"{";
  if (!r.to_id.empty()) {
    q += "trip(" + entur_when("dateTime", start) + "from:{place:\\\"" + r.from_id + "\\\"},to:{place:\\\"" + r.to_id + "\\\"},numTripPatterns:6,maximumTransfers:";
    q += r.changes ? "3" : "1";  // 0 gives nothing but walking; trips with changes are dropped below
    q += ",searchWindow:" + std::to_string(window) + entur_lines(r);
    q += "){tripPatterns{expectedEndTime legs{mode duration expectedStartTime aimedStartTime realtime line{publicCode} "
         "fromEstimatedCall{cancellation destinationDisplay{frontText} quay{stopPlace{name}}}}}}";
  } else {
    bool quay = !r.platform.empty();
    q += (quay ? "quay(id:\\\"" + r.platform : "stopPlace(id:\\\"" + r.from_id) + "\\\"){name estimatedCalls(" + entur_when("startTime", start) +
         "numberOfDepartures:8,timeRange:" + std::to_string(window * 60) + entur_lines(r);
    q += "){expectedDepartureTime aimedDepartureTime realtime cancellation destinationDisplay{frontText} "
         "serviceJourney{line{publicCode transportMode}}}}";
  }
  return q + "}\"}";
}
// false = the answer cannot be used. An empty list is a valid answer.
inline bool entur_read(const std::string &in, const Trip &r, std::vector<Departure> &out) {
  JsonDocument d;
  if (deserializeJson(d, in, DeserializationOption::NestingLimit(16))) return false;
  JsonObject data = d["data"];
  if (data.isNull()) return false;
  if (!r.to_id.empty()) {
    if (data["trip"].isNull()) return false;
    for (JsonObject p : data["trip"]["tripPatterns"].as<JsonArray>()) {
      JsonObject first;
      int rides = 0, walking = 0;
      for (JsonObject l : p["legs"].as<JsonArray>()) {
        if (strcmp(l["mode"] | "", "foot") == 0) {
          if (rides == 0) walking += l["duration"] | 0;
          continue;
        }
        if (rides++ == 0) first = l;
      }
      // Skip pure walks, unwanted changes, and trips that start from some other stop
      if (rides == 0 || (rides > 1 && !r.changes) || walking > 240) continue;
      Departure a;
      a.at = parse_time(first["expectedStartTime"] | "");
      a.planned = parse_time(first["aimedStartTime"] | "");
      a.arrives = parse_time(p["expectedEndTime"] | "");
      a.live = first["realtime"] | false;
      a.mode = mode_from(first["mode"] | "");
      a.line = clean(first["line"]["publicCode"] | "", 10);
      JsonObject c = first["fromEstimatedCall"];
      a.cancelled = c["cancellation"] | false;
      a.to = clean(c["destinationDisplay"]["frontText"] | "", 60);
      a.stop = clean(c["quay"]["stopPlace"]["name"] | r.from_name.c_str(), 60);
      if (a.at) out.push_back(a);
    }
    return true;
  }
  JsonObject s = data["quay"].isNull() ? data["stopPlace"] : data["quay"];
  if (s.isNull()) return false;
  std::string name = clean(s["name"] | r.from_name.c_str(), 60);
  for (JsonObject c : s["estimatedCalls"].as<JsonArray>()) {
    Departure a;
    a.at = parse_time(c["expectedDepartureTime"] | "");
    a.planned = parse_time(c["aimedDepartureTime"] | "");
    a.live = c["realtime"] | false;
    a.cancelled = c["cancellation"] | false;
    a.to = clean(c["destinationDisplay"]["frontText"] | "", 60);
    a.line = clean(c["serviceJourney"]["line"]["publicCode"] | "", 10);
    a.mode = mode_from(c["serviceJourney"]["line"]["transportMode"] | "");
    a.stop = name;
    if (a.at) out.push_back(a);
  }
  return true;
}

// ---------- Transitous (MOTIS 2 API, https://transitous.org/api/) ----------
// Some regions put the town after every name: "U Hermannplatz (Berlin)". The town of your own stop is left out on the screen.
inline std::string place_suffix(const std::string &name) {
  size_t at = name.rfind(" (");
  return at == std::string::npos || at == 0 || name.back() != ')' ? "" : name.substr(at);
}
// "NEW YORK PENN STATION" takes too much room. Long names in capitals only become "New York Penn Station".
// Words without a vowel (JFK) and names with letters outside A-Z are left alone.
inline std::string calm(std::string name) {
  int capitals = 0;
  for (unsigned char c : name) {
    if (c >= 0x80 || (c >= 'a' && c <= 'z')) return name;
    capitals += c >= 'A' && c <= 'Z';
  }
  if (capitals < 9) return name;
  auto letter = [](char c) { return c >= 'A' && c <= 'Z'; };
  for (size_t i = 0; i < name.size();) {
    size_t e = i;
    bool vowel = false;
    for (; e < name.size() && (letter(name[e]) || name[e] == '\''); e++) vowel = vowel || std::string("AEIOUY").find(name[e]) != std::string::npos;
    if (vowel || e - i == 2)
      for (size_t k = i + 1; k < e; k++) if (letter(name[k])) name[k] += 32;
    i = e + 1;
  }
  return name;
}
inline std::string without(const std::string &name, const std::string &suffix) {
  bool has = !suffix.empty() && name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
  return has ? name.substr(0, name.size() - suffix.size()) : name;
}
// Only what StopTimesReader uses, so that the service doesn't send the rest. The objects around these fields come along by themselves.
static constexpr const char *STOPTIMES_FIELDS =
    "&withFields=departure,scheduledDeparture,name,realTime,headsign,displayName,routeShortName,mode,cancelled,tripCancelled,pickupDropoffType&withoutFields=tripFrom";
inline std::string degrees(int millionths) {
  char s[16];
  unsigned v = millionths < 0 ? 0u - (unsigned) millionths : (unsigned) millionths;
  snprintf(s, sizeof(s), "%s%u.%06u", millionths < 0 ? "-" : "", v / 1000000, v % 1000000);
  return s;
}
// The service uses the place when it no longer knows the stop id
inline std::string center(const Position &p) { return p.known() ? "&center=" + degrees(p.lat) + "%2C" + degrees(p.lon) : ""; }
inline const Position &stop_position(const Trip &r) { return r.platform.empty() ? r.from_at : r.platform_at; }
inline std::string transitous_path(const Trip &r, int count, time_t start, bool place_only = false) {
  std::string s = "/api/v6/stoptimes?withAlerts=false" + std::string(STOPTIMES_FIELDS) + "&n=" + std::to_string(count) + "&time=" + url_encode(iso_utc(start));
  // place_only: the whole feed has a new name, and then the service refuses the id even when the place is there
  auto id = [&](const std::string &x) { return place_only ? std::string() : "&stopId=" + url_encode(x); };
  // One platform only, without the neighbours of the same name
  if (!r.platform.empty()) return s + id(r.platform) + center(r.platform_at) + (r.platform_at.known() ? "&radius=3" : "&radius=0") + "&exactRadius=true";
  return s + id(r.from_id) + (r.from_at.known() ? center(r.from_at) + "&radius=20" : "");
}
// An answer can be far larger than the free memory, so it is read as a stream:
// each object in "stopTimes" is cut out and parsed by itself.
class StopTimesReader {
 public:
  explicit StopTimesReader(const Trip &r, size_t want = 8) : r_(r), want_(want) {}
  // Returns false when there is no need to read any more
  bool feed(const char *p, size_t n) {
    for (size_t i = 0; i < n && !done_; i++) step(p[i]);
    return !done_;
  }
  bool ok() const { return started_ && (done_ || ended_) && !broken_; }
  int seen() const { return seen_; }
  std::vector<Departure> out;

 protected:
  static constexpr size_t MAX_OBJECT = 12000;
  void step(char c) {
    if (collecting_) {
      if (object_.size() < MAX_OBJECT) object_ += c;
      else too_big_ = true;
    }
    if (in_string_) {
      if (escape_) escape_ = false;
      else if (c == '\\') escape_ = true;
      else if (c == '"') in_string_ = false;
      if (in_string_ && !collecting_ && depth_ == 1 && key_.size() < 24) key_ += c;
      return;
    }
    switch (c) {
      case '"':
        in_string_ = true;
        if (!collecting_ && depth_ == 1) key_.clear();
        return;
      case '[':
        if (depth_ == 1 && key_ == "stopTimes") started_ = in_list_ = true;
        depth_++;
        return;
      case '{':
        if (in_list_ && depth_ == 2) {
          collecting_ = true;
          too_big_ = false;
          object_ = "{";
        }
        depth_++;
        return;
      case ']':
      case '}':
        depth_--;
        if (collecting_ && depth_ == 2) {
          collecting_ = false;
          read_object();
        } else if (in_list_ && depth_ == 1) {
          in_list_ = false;
        }
        if (depth_ == 0) ended_ = true;
        return;
    }
  }
  static bool has(const std::vector<std::string> &v, const std::string &s) { return std::find(v.begin(), v.end(), s) != v.end(); }
  void read_object() {
    seen_++;
    if (too_big_) return;
    JsonDocument filter, d;
    for (const char *k : {"realTime", "headsign", "displayName", "routeShortName", "mode", "cancelled", "tripCancelled", "pickupDropoffType"}) filter[k] = true;
    for (const char *k : {"departure", "scheduledDeparture", "name", "cancelled"}) filter["place"][k] = true;
    filter["tripTo"]["name"] = true;
    if (deserializeJson(d, object_, DeserializationOption::Filter(filter), DeserializationOption::NestingLimit(12))) {
      broken_ = true;
      return;
    }
    JsonObject p = d["place"];
    Departure a;
    std::string line = d["displayName"] | "";
    if (line.empty()) line = d["routeShortName"] | "";
    std::string to = clean(d["headsign"] | "", 80);
    if (to.empty()) to = clean(d["tripTo"]["name"] | "", 80);
    if (!r_.lines.empty() && !has(r_.lines, line)) return;
    if (!r_.towards.empty() && !has(r_.towards, to)) return;
    a.at = parse_time(p["departure"] | "");
    if (a.at == 0) return;
    a.planned = parse_time(p["scheduledDeparture"] | "");
    a.live = d["realTime"] | false;
    a.cancelled = (d["cancelled"] | false) || (d["tripCancelled"] | false) || (p["cancelled"] | false);
    // Ends here, or not allowed to board
    if (!a.cancelled && strcmp(d["pickupDropoffType"] | "", "NOT_ALLOWED") == 0) return;
    a.mode = mode_from(d["mode"] | "");
    a.line = clean(line.c_str(), 10);
    a.stop = r_.from_name.empty() ? clean(p["name"] | "", 60) : r_.from_name;
    std::string place = place_suffix(a.stop);
    a.to = calm(without(clean(to.c_str(), 60), place));
    a.stop = calm(without(a.stop, place));
    out.push_back(a);
    if (out.size() >= want_) done_ = true;
  }

  const Trip &r_;
  size_t want_;
  std::string object_, key_;
  int depth_{0}, seen_{0};
  bool in_string_{false}, escape_{false}, collecting_{false}, too_big_{false}, in_list_{false}, started_{false}, ended_{false}, done_{false}, broken_{false};
};

// ---------- the rest of the evening (Entur only) ----------
static constexpr int EVENING_MAX = 60;
struct Evening {
  time_t last{0};                // planned time of the last departure before the night break, 0 = unknown
  std::vector<time_t> marked;    // planned times of marked departures
};
inline bool is_marked(const std::string &to, const Config &o) { return !o.mark.empty() && to.find(o.mark) != std::string::npos; }
inline std::string entur_evening_query(const Trip &r, int minutes, time_t start = 0) {
  bool quay = !r.platform.empty();
  return "{\"query\":\"{" + std::string(quay ? "quay(id:\\\"" + r.platform : "stopPlace(id:\\\"" + r.from_id) + "\\\"){estimatedCalls(" +
         entur_when("startTime", start) + "numberOfDepartures:" + std::to_string(EVENING_MAX) + ",timeRange:" + std::to_string(minutes * 60) + entur_lines(r) +
         "){aimedDepartureTime cancellation destinationDisplay{frontText}}}}\"}";
}
// end = end of the period that was asked for
inline bool entur_read_evening(const std::string &in, const Config &o, time_t end, Evening &out) {
  JsonDocument d;
  if (deserializeJson(d, in, DeserializationOption::NestingLimit(12))) return false;
  JsonObject data = d["data"];
  JsonObject s = data["quay"].isNull() ? data["stopPlace"] : data["quay"];
  if (s.isNull()) return false;
  std::vector<time_t> all;
  int count = 0;
  for (JsonObject c : s["estimatedCalls"].as<JsonArray>()) {
    count++;
    time_t t = parse_time(c["aimedDepartureTime"] | "");
    if (t == 0 || (c["cancellation"] | false)) continue;
    all.push_back(t);
    if (is_marked(c["destinationDisplay"]["frontText"] | "", o)) out.marked.push_back(t);
  }
  std::sort(all.begin(), all.end());
  std::sort(out.marked.begin(), out.marked.end());
  bool full = count >= EVENING_MAX;  // there may be more than we got to see
  for (size_t i = 0; i < all.size(); i++) {
    bool final = i + 1 == all.size();
    if (final && full) break;
    if ((int64_t) (final ? end : all[i + 1]) - all[i] >= 150 * 60) {
      out.last = all[i];
      break;
    }
  }
  return true;
}

// ---------- choice of departure ----------
struct Choice {
  bool found{false};
  Departure a, next;
  bool has_next{false};
  bool cancelled_before{false};  // an earlier departure is cancelled
  time_t cancelled_at{0};
  int leave{0};                  // whole minutes until you must leave
  int in{0};                     // whole minutes until departure
  int late{0};
};
struct Board {
  int walk{0};
  std::vector<Departure> departures;
  Evening evening;
};
inline void mark_board(Board &l, const Config &o) {
  for (auto &a : l.departures) {
    a.last = l.evening.last != 0 && a.planned == l.evening.last;
    if ((a.marked = is_marked(a.to, o)) && !o.mark_name.empty()) a.to = o.mark_name;
  }
}
inline bool reachable(const Departure &a, int walk, time_t now) { return (int64_t) a.at - now - walk * 60 >= 0; }
// The earliest departure we can reach, across all the trips shown now
inline Choice choose(const std::vector<Board> &boards, time_t now) {
  struct Candidate { const Departure *a; int walk; };
  std::vector<Candidate> k;
  for (auto &l : boards)
    for (auto &a : l.departures)
      if (reachable(a, l.walk, now)) k.push_back({&a, l.walk});
  std::stable_sort(k.begin(), k.end(), [](const Candidate &x, const Candidate &y) { return x.a->at < y.a->at; });
  Choice v;
  for (auto &x : k) {
    if (x.a->cancelled) {
      if (!v.found && !v.cancelled_before) {
        v.cancelled_before = true;
        v.cancelled_at = x.a->planned ? x.a->planned : x.a->at;
      }
      continue;
    }
    if (!v.found) {
      v.found = true;
      v.a = *x.a;
      v.in = (int) ((x.a->at - now) / 60);
      v.leave = (int) ((x.a->at - now - x.walk * 60) / 60);
      if (x.a->planned) v.late = (int) ((x.a->at - x.a->planned + (x.a->at >= x.a->planned ? 30 : -30)) / 60);
      continue;
    }
    // The same bus can be in two trips (two stops on one line); show the next real departure
    if (x.a->line == v.a.line && x.a->to == v.a.to && x.a->at - v.a.at < 240) continue;
    v.next = *x.a;
    v.has_next = true;
    break;
  }
  return v;
}
// Next marked departure after a given time. 0 = not found.
inline time_t next_marked(const std::vector<Board> &boards, time_t now, time_t after) {
  time_t best = 0;
  for (auto &l : boards) {
    auto consider = [&](time_t t) {
      if (t > after && (int64_t) t - now - l.walk * 60 >= 0 && (best == 0 || t < best)) best = t;
    };
    time_t latest = 0;
    for (auto &a : l.departures) {
      latest = std::max(latest, a.planned);
      if (a.marked && !a.cancelled) consider(a.at);
    }
    for (time_t t : l.evening.marked)
      if (t > latest) consider(t);  // the nearest ones are already known with live times
  }
  return best;
}
inline bool same_bus(const Departure &a, const Departure &b) { return a.line == b.line && a.to == b.to && std::llabs((long long) a.at - b.at) < 240; }
inline bool nothing_reachable(const Board &l, time_t now) { return !choose({l}, now).found; }

// Seconds until the next request. These are free services run for everybody, so ask no more often than needed.
inline int fetch_pause(const Choice &v, int source, bool night) {
  if (source == TRANSITOUS) {
    if (!v.found) return 900;
    // Transitous counts requests per project, so every bus out there adds up
    int p = v.leave <= 10 ? 120 : v.leave <= 45 ? 300 : 900;
    return night ? std::max(p, 600) : p;
  }
  return !v.found ? 300 : v.in <= 15 ? 30 : v.in <= 90 ? 60 : 300;
}
}  // namespace tinybus
