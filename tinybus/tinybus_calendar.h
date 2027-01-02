// Calendars on the bus: football fixtures, bin collection, birthdays. Reads iCalendar (.ics) as a stream.
// No hardware in here, so the file can be tested on an ordinary computer (see tests/).
#pragma once
#include "tinybus_core.h"

namespace tinybus {

enum Cup { NO_CUP, PREMIER_LEAGUE, CHAMPIONS_LEAGUE, ENGLISH_CUP };
inline Cup cup_of(const std::string &description) {
  static const struct { const char *name; Cup cup; } ALL[] = {{"premier league", PREMIER_LEAGUE}, {"champions league", CHAMPIONS_LEAGUE}, {"uefa champions league", CHAMPIONS_LEAGUE}, {"fa cup", ENGLISH_CUP}, {"english fa cup", ENGLISH_CUP}, {"league cup", ENGLISH_CUP}, {"english league cup", ENGLISH_CUP}, {"efl cup", ENGLISH_CUP}, {"carabao cup", ENGLISH_CUP}};
  std::string s = lower(description);
  for (auto &x : ALL) {
    size_t n = strlen(x.name);
    // The whole name: "Premier League 2" is for the youngsters
    if (s.compare(0, n, x.name) == 0 && (s.size() == n || s.compare(n, 2, " |") == 0 || s[n] == ',')) return x.cup;
  }
  return NO_CUP;
}
struct Event {
  time_t at{0};         // all day: midnight where the bus is
  bool all_day{false};
  std::string title;
  std::string place;    // the address, as written in the calendar
  std::string score;    // "2-1", from our own match calendars when the match is over
  std::string goals;    // "Bassey 12;Hincapie 20, Tzolis 41", home and away. Comes some hours after the score
  Cup cup{NO_CUP};      // the tournament, when the description starts with one of those we know a channel for
};
static constexpr int RESULT_KEPT = 36 * 3600;  // a result is news until the day after
static constexpr int CALENDAR_DAYS = 7;  // how far ahead an event is shown

// ---------- local time ----------
inline void date_from_days(int64_t z, int &y, int &m, int &d) {
  z += 719468;
  int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned) (z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  d = (int) (doy - (153 * mp + 2) / 5 + 1);
  m = (int) (mp < 10 ? mp + 3 : mp - 9);
  y = (int) (yoe + era * 400 + (m <= 2));
}
inline int weekday_of(int64_t days) { return (int) (((days % 7) + 11) % 7); }  // 0 = Sunday
inline int days_in(int y, int m) { return (int) (days_from_1970(m == 12 ? y + 1 : y, m == 12 ? 1 : m + 1, 1) - days_from_1970(y, m, 1)); }
// Seconds since 1970 in local clock time for a rule like "last Sunday in March at 02:00"
inline int64_t rule_local(const int *r, int y) {
  int64_t first = days_from_1970(y, r[0], 1);
  int64_t day = first + (r[2] - weekday_of(first) + 7) % 7 + (r[1] - 1) * 7;
  while (day >= first + days_in(y, r[0])) day -= 7;
  return day * 86400 + r[3];
}
// Minutes east of UTC. local = seconds since 1970 on the clock on the wall
inline int offset_for_local(const TimeZone &z, int64_t local) {
  if (z.std == z.dst) return z.std;
  int y, m, d;
  date_from_days((local >= 0 ? local : local - 86399) / 86400, y, m, d);
  int64_t a = rule_local(z.start, y), b = rule_local(z.end, y);
  bool summer = a < b ? local >= a && local < b : local >= a || local < b;
  return summer ? z.dst : z.std;
}
inline time_t from_local(const TimeZone &z, int64_t local) { return (time_t) (local - offset_for_local(z, local) * 60); }
inline int64_t to_local(const TimeZone &z, time_t t) {
  int64_t local = (int64_t) t + z.std * 60;
  if (z.std == z.dst) return local;
  int y, m, d;
  date_from_days((local >= 0 ? local : local - 86399) / 86400, y, m, d);
  int64_t a = rule_local(z.start, y), b = rule_local(z.end, y) - (z.dst - z.std) * 60;  // both on the winter clock
  bool summer = a < b ? local >= a && local < b : local >= a || local < b;
  return local + (summer ? (z.dst - z.std) * 60 : 0);
}
inline int64_t local_day(const TimeZone &z, time_t t) {
  int64_t l = to_local(z, t);
  return (l >= 0 ? l : l - 86399) / 86400;
}
// The zones that calendars name most often. Anything else is taken as the zone of the bus
inline TimeZone zone_named(const std::string &name, const TimeZone &home) {
  TimeZone z;
  auto is = [&](std::initializer_list<const char *> all) {
    for (auto *x : all)
      if (name.find(x) != std::string::npos) return true;
    return false;
  };
  if (name == "UTC" || name == "GMT" || name == "Etc/UTC") {
    z.std = z.dst = 0;
  } else if (is({"Europe/"})) {
    if (is({"Moscow", "Istanbul", "Minsk"})) z.std = z.dst = 180;
    else z.std = is({"London", "Dublin", "Lisbon", "Belfast"}) ? 0 : is({"Helsinki", "Athens", "Kiev", "Kyiv", "Bucharest", "Sofia", "Riga", "Tallinn", "Vilnius"}) ? 120 : 60, z.dst = z.std + 60;
    if (z.std != 180) {  // the whole of Europe changes at 01:00 UTC
      z.start[3] = 3600 + z.std * 60;
      z.end[3] = 3600 + z.dst * 60;
    }
  } else if (is({"America/New_York", "America/Toronto", "America/Detroit", "America/Chicago", "America/Denver", "America/Los_Angeles", "America/Vancouver"})) {
    z.std = is({"Chicago"}) ? -360 : is({"Denver"}) ? -420 : is({"Los_Angeles", "Vancouver"}) ? -480 : -300;
    z.dst = z.std + 60;
    z.start[1] = 2;
    z.end[0] = 11, z.end[1] = 1, z.end[3] = 7200;
  } else {
    return home;
  }
  return z;
}

// ---------- text ----------
// Undoes the escapes, and drops emoji and other signs that aren't in the font
inline std::string calendar_text(const std::string &in, size_t max) {
  std::string s;
  for (size_t i = 0; i < in.size();) {
    unsigned char c = in[i];
    if (c == '\\' && i + 1 < in.size()) {
      char n = in[i + 1];
      s += n == 'n' || n == 'N' ? ' ' : n;
      i += 2;
      continue;
    }
    int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    uint32_t u = n == 1 ? c : c & (0xFF >> (n + 1));
    for (int k = 1; k < n && i + k < in.size(); k++) u = u << 6 | (in[i + k] & 0x3F);
    bool drawn = u < 0x250 || (u >= 0x2010 && u <= 0x2026) || u == 0x20AC;
    if (drawn && u >= 0x20 && u != 0x7F) s.append(in, i, n);
    i += n;
  }
  std::string out;
  for (char c : s)
    if (c != ' ' || (!out.empty() && out.back() != ' ')) out += c;
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return clean(out.c_str(), max);
}
// ---------- the reader ----------
class CalendarReader {
 public:
  // keep: how many seconds an event is kept after its start
  CalendarReader(const std::string &filter, const TimeZone &zone, time_t now, int keep = 0) : filter_(lower(filter)), zone_(zone), now_(now), keep_(keep), today_(local_day(zone, now)) {}
  std::vector<Event> out;  // the next ones, soonest first

  bool feed(const char *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
      char c = p[i];
      if (c == '\r') continue;
      if (c == '\n') {
        ended_ = true;
        continue;
      }
      if (ended_) {
        ended_ = false;
        if (c == ' ' || c == '\t') continue;  // the line goes on
        take_line();
      }
      if (line_.size() < 600) line_ += c;
    }
    return !bad_;
  }
  // Call when everything has been fed. False = this wasn't a calendar
  bool finish() {
    if (!line_.empty()) take_line();
    return calendar_ && !bad_;
  }

 private:
  static constexpr size_t KEEP = 6;
  struct Moment {
    bool known{false}, all_day{false};
    int64_t local{0};  // the clock on the wall, seconds since 1970
    TimeZone zone;
  };
  void take_line() {
    std::string s;
    s.swap(line_);
    if (!calendar_) {
      if (s.rfind("\xEF\xBB\xBF", 0) == 0) s.erase(0, 3);
      if (s.empty()) return;
      calendar_ = s == "BEGIN:VCALENDAR";
      bad_ = !calendar_;
      return;
    }
    // NAME;PARAM="a:b";PARAM=c:value
    size_t name = s.find_first_of(";:"), colon = 0;
    if (name == std::string::npos) return;
    bool quoted = false;
    for (colon = name; colon < s.size() && (quoted || s[colon] != ':'); colon++)
      if (s[colon] == '"') quoted = !quoted;
    if (colon >= s.size()) return;
    std::string key = s.substr(0, name), extra = s.substr(name, colon - name), value = s.substr(colon + 1);
    if (key == "BEGIN") {
      if (value == "VEVENT") {
        event_ = true;
        start_ = Moment();
        title_.clear(), rule_.clear(), place_.clear(), score_.clear(), goals_.clear();
        cup_ = NO_CUP;
        skip_.clear();
        match_ = filter_.empty();
        cancelled_ = false;
      } else if (event_) {
        inside_++;  // an alarm, for example
      }
      return;
    }
    if (key == "END") {
      if (value == "VEVENT") {
        if (event_) add_event();
        event_ = false;
        inside_ = 0;
      } else if (inside_ > 0) {
        inside_--;
      }
      return;
    }
    if (!event_ || inside_ > 0) return;
    if (key == "SUMMARY") {
      title_ = calendar_text(value, 90);
    }
    if (key == "DESCRIPTION") cup_ = cup_of(calendar_text(value, 60));
    if (key == "LOCATION") {
      // iPhones put the name and the address on separate lines
      for (size_t i = 0; (i = value.find("\\n", i)) != std::string::npos;) value.replace(i, 2, ", ");
      place_ = calendar_text(value, 140);
    }
    if (!match_ && (key == "SUMMARY" || key == "DESCRIPTION" || key == "CATEGORIES" || key == "LOCATION")) match_ = lower(calendar_text(value, 600)).find(filter_) != std::string::npos;
    if (key == "DTSTART") start_ = moment(extra, value);
    if (key == "RRULE") rule_ = value;
    if (key == "X-TINYBUS-SCORE") {
      int h, a, n = 0;
      if (value.size() < 6 && sscanf(value.c_str(), "%2d-%2d%n", &h, &a, &n) == 2 && n == (int) value.size() && h >= 0 && a >= 0) score_ = value;
    }
    if (key == "X-TINYBUS-GOALS") goals_ = clean(value.c_str(), 160);
    if (key == "STATUS") cancelled_ = value == "CANCELLED";
    if (key == "EXDATE")
      for (size_t i = 0; i < value.size() && skip_.size() < 40;) {
        size_t e = std::min(value.find(',', i), value.size());
        Moment m = moment(extra, value.substr(i, e - i));
        if (m.known) skip_.push_back(m.local / 86400);
        i = e + 1;
      }
  }
  Moment moment(const std::string &extra, const std::string &v) const {
    Moment m;
    int y, mo, d, h = 0, mi = 0, s = 0;
    if (sscanf(v.c_str(), "%4d%2d%2d", &y, &mo, &d) != 3 || y < 1971 || y > 2200 || mo < 1 || mo > 12 || d < 1 || d > 31) return m;
    m.all_day = v.size() < 13 || v[8] != 'T';
    if (!m.all_day && sscanf(v.c_str() + 9, "%2d%2d%2d", &h, &mi, &s) < 2) return m;
    m.known = true;
    m.local = days_from_1970(y, mo, d) * 86400 + h * 3600 + mi * 60 + s;
    m.zone = zone_;
    if (m.all_day) return m;
    if (v.back() == 'Z') {
      m.local = to_local(zone_, (time_t) m.local);  // repeats at the same time on the wall where the bus is
    } else {
      size_t t = extra.find("TZID=");
      if (t != std::string::npos) {
        std::string name = extra.substr(t + 5);
        name = name.substr(0, name.find(';'));
        m.zone = zone_named(name, zone_);
      }
    }
    return m;
  }
  std::string part(const char *name) const {
    std::string k = std::string(name) + "=", r = ";" + rule_;
    size_t i = r.find(";" + k);
    if (i == std::string::npos) return "";
    i += 1 + k.size();
    return r.substr(i, r.find(';', i) - i);
  }
  // False = it's too early or skipped, try the next one
  bool offer(int64_t local) {
    if (std::find(skip_.begin(), skip_.end(), local / 86400) != skip_.end()) return false;
    Event e;
    e.all_day = start_.all_day;
    e.at = from_local(start_.zone, local);
    if (e.all_day ? local / 86400 < today_ : e.at + (score_.empty() ? keep_ : std::max(keep_, RESULT_KEPT)) < now_) return false;
    e.title = title_;
    e.score = score_;
    if (!score_.empty()) e.goals = goals_;
    e.place = place_;
    e.cup = cup_;
    auto i = std::upper_bound(out.begin(), out.end(), e, [](const Event &a, const Event &b) { return a.at < b.at; });
    out.insert(i, e);
    if (out.size() > KEEP) out.pop_back();
    return e.all_day || e.at >= now_;  // when this one is on now, a repeat is wanted as well
  }
  void add_event() {
    if (!start_.known || !match_ || cancelled_ || title_.empty()) return;
    if (rule_.empty()) {
      offer(start_.local);
      return;
    }
    // Birthdays, bins and weekly practice. Rules like "the second Tuesday" are left out
    std::string freq = part("FREQ"), days = part("BYDAY"), until = part("UNTIL");
    int step = std::max(1, atoi(part("INTERVAL").c_str())), count = atoi(part("COUNT").c_str());
    int64_t end = INT64_MAX, day = start_.local / 86400, clock = start_.local % 86400;
    if (!until.empty()) {
      Moment m = moment("", until);
      if (m.known) end = m.local / 86400;
    }
    auto good = [&](int64_t d) { return d <= end && d <= today_ + 400; };
    if (freq == "DAILY" && days.empty()) {
      int64_t n = std::max<int64_t>(0, (today_ - day) / step - 1);
      for (int k = 0; k < 50; k++, n++) {
        int64_t d = day + n * step;
        if (!good(d) || (count > 0 && n >= count) || offer(d * 86400 + clock)) return;
      }
    } else if (freq == "WEEKLY") {
      static const char *const NAMES[] = {"MO", "TU", "WE", "TH", "FR", "SA", "SU"};
      int first = (weekday_of(day) + 6) % 7, per_week = 0;
      bool on[7]{};
      for (int i = 0; i < 7; i++) per_week += on[i] = days.empty() ? i == first : days.find(NAMES[i]) != std::string::npos;
      if (per_week == 0) return;
      int64_t monday = day - first;
      int64_t n = std::max<int64_t>(0, (today_ - monday) / (7 * step) - 1);
      int before = 0;  // days in the first week that came before the start
      for (int i = 0; i < first; i++) before += on[i];
      for (int k = 0; k < 60; k++, n++) {
        int nr = 0;
        for (int i = 0; i < 7; i++) {
          if (!on[i]) continue;
          int64_t d = monday + n * 7 * step + i, number = n * per_week + nr++ - before;
          if (d < day) continue;
          if (!good(d) || (count > 0 && number >= count) || offer(d * 86400 + clock)) return;
        }
      }
    } else if ((freq == "YEARLY" || freq == "MONTHLY") && days.empty() && part("BYSETPOS").empty()) {
      int y, m, d;
      date_from_days(day, y, m, d);
      int64_t months = freq == "YEARLY" ? 12 * step : step, passed = (today_ - day) / 31;
      int64_t n = std::max<int64_t>(0, passed / months - 1);
      for (int k = 0; k < 60; k++, n++) {
        int64_t at = y * 12 + m - 1 + n * months;
        int yy = (int) (at / 12), mm = (int) (at % 12) + 1;
        if (count > 0 && n >= count) return;
        if (d > days_in(yy, mm)) continue;  // 31 April, 29 February
        int64_t x = days_from_1970(yy, mm, d);
        if (!good(x) || offer(x * 86400 + clock)) return;
      }
    }
  }

  std::string filter_, line_, title_, rule_, place_, score_, goals_;
  Cup cup_{NO_CUP};
  TimeZone zone_;
  time_t now_;
  int keep_;
  int64_t today_;
  Moment start_;
  std::vector<int64_t> skip_;
  int inside_{0};
  bool calendar_{false}, bad_{false}, ended_{false}, event_{false}, match_{false}, cancelled_{false};
};

// The next event to show, or nullptr. An event that lasts all day is shown until midnight
inline const Event *next_event(const std::vector<Event> &all, const TimeZone &zone, time_t now) {
  int64_t today = local_day(zone, now);
  for (auto &e : all) {
    int64_t day = local_day(zone, e.at);
    if (e.all_day ? day < today : e.at < now) continue;
    return day - today < CALENDAR_DAYS ? &e : nullptr;
  }
  return nullptr;
}
// ---------- matches: every event from every calendar, however far ahead ----------
static constexpr int EVENT_ON = 2 * 3600;  // an event is on for two hours: a match with its break, and a little more
struct Match {
  const Event *event{nullptr};
  size_t calendar{0};
};
inline bool on_now(const Event &e, time_t now) { return !e.all_day && e.at <= now && now < e.at + EVENT_ON; }
inline std::vector<Match> matches(const std::vector<const std::vector<Event> *> &calendars, const TimeZone &zone, time_t now) {
  std::vector<Match> out;
  int64_t today = local_day(zone, now);
  for (size_t i = 0; i < calendars.size(); i++)
    for (auto &e : *calendars[i]) {
      if (e.all_day ? local_day(zone, e.at) < today : e.at + EVENT_ON <= now) continue;
      bool known = false;  // two clubs you follow can meet each other
      for (auto &m : out) known = known || (m.event->at == e.at && m.event->title == e.title);
      if (!known) out.push_back({&e, i});
    }
  std::stable_sort(out.begin(), out.end(), [](const Match &a, const Match &b) { return a.event->at < b.event->at; });
  return out;
}
// "Fulham vs Arsenal (A)" -> Fulham, Arsenal
inline bool teams(std::string s, std::string &home, std::string &away) {
  for (const char *between : {" vs ", " vs. ", " v ", " - ", " – "}) {
    size_t i = s.find(between), n = strlen(between);
    if (i == std::string::npos || i == 0 || s.find(between, i + n) != std::string::npos) continue;
    home = s.substr(0, i), away = s.substr(i + n);
    if (away.size() > 4 && (away.ends_with(" (A)") || away.ends_with(" (H)"))) away.resize(away.size() - 4);
    return true;
  }
  return false;
}
}  // namespace tinybus
