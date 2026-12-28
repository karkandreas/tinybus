// The pictures on the round 240 x 240 screen.
// Canvas L needs: clear(), text(x,y,font,rgb,s), width(font,s), dot(x,y,r,rgb), box(x,y,w,h,rgb), qr(x,y,size)
#pragma once
#include "tinybus_way.h"
#include "tinybus_texts.h"
#include <cmath>

namespace tinybus {
enum FontSize { HUGE_ = 0, LARGE = 1, SMALL = 2, TINY = 3 };

struct Picture {
  enum Type { MESSAGE, NOTE, GREETING, QR, NEXT, COUNTDOWN, LIST, EVENT } type{MESSAGE};
  struct Row {
    std::string time, route, in;
    uint32_t c_time, c_route, c_in;
    bool operator==(const Row &o) const = default;
  };
  std::vector<Row> rows;
  std::string t1, t2, t3, t4, t5, qr;
  uint32_t c4{0x969696}, c5{0x969696};
  int leave{0};
  int light{100};
  int language{0};
  bool test{false};  // preview of another time
  bool operator==(const Picture &o) const = default;
};

static constexpr uint32_t WHITE = 0xFFFFFF, GREY = 0x969696, GREEN = 0x28D25A, YELLOW = 0xFFC800, ORANGE = 0xFF7800, RED = 0xFF2828;

inline uint32_t dim(uint32_t f, int light) {
  auto k = [&](int s) { return (((f >> s) & 255) * (uint32_t) light / 100) << s; };
  return k(16) | k(8) | k(0);
}
// Room across the circle for a line of text with its middle at y
inline int room(int y, int height, int radius) {
  int d = std::abs(y - 120) + height / 2;
  return d >= radius ? 0 : (int) (2 * std::sqrt((double) (radius * radius - d * d)));
}
inline void drop_last_char(std::string &s) {
  size_t n = s.size() - 1;
  while (n > 0 && ((unsigned char) s[n] & 0xC0) == 0x80) n--;
  s.resize(n);
}
// Centered text. Goes down to the smaller font, and is then cut with "…"
template<class L> void line(L &l, int y, uint32_t color, std::string s, int radius = 106, int first = SMALL) {
  if (s.empty()) return;
  for (int f = first; f <= TINY; f++)
    if (l.width(f, s) <= room(y, f == SMALL ? 17 : 10, radius)) return l.text(120, y, f, color, s);
  int max = room(y, 10, radius);
  while (!s.empty() && l.width(TINY, s + "…") > max) drop_last_char(s);
  while (!s.empty() && s.back() == ' ') s.pop_back();
  l.text(120, y, TINY, color, s + "…");
}
template<class L> void ring_of_dots(L &l, int radius, int step, int size, uint32_t color) {
  for (int a = 0; a < 360; a += step) {
    double r = a * 3.14159265 / 180;
    l.dot(120 + (int) std::lround(radius * std::cos(r)), 120 + (int) std::lround(radius * std::sin(r)), size, color);
  }
}

// Free text over as many lines as there is room for, in the middle of the screen.
// Returns the height of the next line
template<class L> int wrapped(L &l, uint32_t color, const std::string &s, size_t max = 5, int middle = 120) {
  std::vector<std::string> rows{""};
  bool next = false;  // a new line was asked for
  for (size_t i = 0; i < s.size();) {
    size_t e = s.find_first_of(" \n", i);
    if (e == std::string::npos) e = s.size();
    std::string word = s.substr(i, e - i);
    bool fresh = next;
    next = e < s.size() && s[e] == '\n';
    i = e + 1;
    if (word.empty()) continue;
    std::string longer = rows.back().empty() ? word : rows.back() + " " + word;
    if (rows.back().empty() || (!fresh && l.width(SMALL, longer) <= 176)) rows.back() = longer;
    else if (rows.size() < max) rows.push_back(word);
    else {
      rows.back() += "…";
      break;
    }
  }
  int y = middle - (int) (rows.size() - 1) * 13;
  for (auto &r : rows) line(l, y, color, r, 108), y += 26;
  return y;
}

template<class L> void draw(L &l, const Picture &b) {
  auto F = [&](uint32_t f) { return dim(f, b.light); };
  const Strings &S = STRINGS[b.language];
  l.clear();
  if (b.light <= 0) return;
  // A preview must never be mistaken for real departures
  if (b.test && b.type != Picture::COUNTDOWN) ring_of_dots(l, 118, 3, 2, F(ORANGE));
  switch (b.type) {
    case Picture::MESSAGE:
      line(l, 96, F(WHITE), b.t1, 114);
      line(l, 124, F(GREY), b.t2, 114);
      line(l, 148, F(GREY), b.t3, 114);
      return;
    case Picture::NOTE:
      ring_of_dots(l, 113, 6, 3, F(YELLOW));
      wrapped(l, F(WHITE), b.t1);
      return;
    case Picture::EVENT: {
      bool way = !b.t3.empty();
      int y = wrapped(l, F(WHITE), b.t1, way ? 2 : 3, way ? 74 : 106);
      line(l, y + 6, F(YELLOW), b.t2, 108);
      line(l, y + 42, F(GREEN), b.t3, 112);
      line(l, y + 68, F(GREY), b.t4, 112, TINY);
      return;
    }
    case Picture::LIST: {
      if (b.test) l.text(120, 25, TINY, F(ORANGE), S.test);
      line(l, 46, F(GREY), b.t1, 114, TINY);
      int y = 126 - (int) (b.rows.size() - 1) * 15;
      for (auto &r : b.rows) {
        int wt = l.width(SMALL, r.time), wi = l.width(TINY, r.in);
        l.text(17 + wt / 2, y, SMALL, F(r.c_time), r.time);
        l.text(223 - wi / 2, y, TINY, F(r.c_in), r.in);
        int from = 17 + wt + 7, max = 223 - wi - 4 - from;
        std::string s = r.route;
        while (!s.empty() && l.width(TINY, s) > max) drop_last_char(s);
        l.text(from + l.width(TINY, s) / 2, y, TINY, F(r.c_route), s);
        y += 30;
      }
      line(l, 206, F(b.c5), b.t5, 114, TINY);
      return;
    }
    case Picture::GREETING:
      for (int k = 0; k < 3; k++)
        for (int a = k * 12; a < 360; a += 36) {
          double r = a * 3.14159265 / 180;
          l.dot(120 + (int) std::lround(112 * std::cos(r)), 120 + (int) std::lround(112 * std::sin(r)), 4, F(k == 0 ? GREEN : k == 1 ? YELLOW : RED));
        }
      line(l, 120, F(WHITE), b.t1);
      return;
    case Picture::QR:
      line(l, 24, F(WHITE), b.t1, 117, TINY);
      l.box(43, 40, 154, 154, 0xFFFFFF);
      l.qr(120, 117, 144);
      line(l, 206, F(WHITE), b.t2, 118, TINY);
      line(l, 223, F(GREY), b.t3, 119, TINY);
      return;
    case Picture::NEXT:
      if (b.test) l.text(120, 30, TINY, F(ORANGE), S.test);
      line(l, 58, F(GREY), b.t1, 114);
      l.text(120, 106, LARGE, F(WHITE), b.t2);
      line(l, 150, F(WHITE), b.t3, 114);
      line(l, 175, F(GREY), b.t4, 114);
      line(l, 200, F(b.c5), b.t5, 114, TINY);
      return;
    case Picture::COUNTDOWN: {
      uint32_t ring = b.test ? ORANGE : b.leave >= 10 ? GREEN : b.leave >= 4 ? YELLOW : RED;
      double part = b.leave >= 30 ? 1.0 : b.leave / 30.0;
      for (int a = 0; a < 360; a += 3) {
        double r = (a - 90) * 3.14159265 / 180;
        int x = 120 + (int) std::lround(112 * std::cos(r)), y = 120 + (int) std::lround(112 * std::sin(r));
        if (b.leave > 0 && a <= part * 360) l.dot(x, y, 5, F(ring));
        else l.dot(x, y, b.test ? 3 : 1, F(b.test ? 0x7A3A00 : 0x3C3C3C));
      }
      line(l, 42, F(WHITE), b.t1);
      if (b.leave == 0) {
        l.text(120, 98, LARGE, F(RED), S.go_now);
        if (b.test) line(l, 138, F(ORANGE), S.simulated);
      } else {
        l.text(120, 92, HUGE_, F(ring), std::to_string(b.leave));
        line(l, 138, F(b.test ? ORANGE : GREY), b.test ? S.simulated : S.min_to_leave);
      }
      line(l, 163, F(WHITE), b.t2);
      line(l, 187, F(b.c4), b.t4);
      line(l, 205, F(b.c5), b.t5, 106, TINY);
      return;
    }
  }
}

// ---------- main stop and backup stop ----------
// Trip 1 is the main stop. If the same buses also leave from the stop of a later trip, that stop is a backup:
// the main stop keeps the countdown, and the backup is mentioned when a bus from there leaves earlier.
// When two buses are close, the nearest in time is the same bus.
inline bool found_in(const Board &main, const Board &l, const Departure &a) {
  auto apart = [](const Departure &x, const Departure &y) { return std::llabs((long long) x.at - y.at); };
  for (auto &x : main.departures) {
    if (!same_bus(x, a)) continue;
    bool nearest = true;
    for (auto &b : l.departures)
      if (same_bus(x, b) && apart(x, b) < apart(x, a)) nearest = false;
    if (nearest) return true;
  }
  // After the last known departure from the main stop we cannot tell
  return !main.departures.empty() && a.at > main.departures.back().at + 240;
}
inline bool is_backup(const Board &main, const Board &l) {
  for (auto &a : l.departures)
    for (auto &x : main.departures)
      if (same_bus(x, a)) return true;
  return false;
}
// Lets the main stop keep the countdown. Returns the earlier bus from the backup if it can be reached, or nullptr.
inline const Departure *prefer_main_stop(const std::vector<Board> &boards, time_t now, Choice &v) {
  if (boards.size() < 2) return nullptr;
  Choice h = choose({boards[0]}, now);
  if (!h.found || h.in > 90) return nullptr;
  const Departure *tip = nullptr;
  for (size_t i = 1; i < boards.size(); i++) {
    if (!is_backup(boards[0], boards[i])) {
      // A different stop altogether counts as usual
      if (!boards[i].departures.empty() && v.a.stop == boards[i].departures.front().stop && v.a.at < h.a.at) return nullptr;
      continue;
    }
    for (auto &a : boards[i].departures)
      if (!a.cancelled && reachable(a, boards[i].walk, now) && a.at < h.a.at && !found_in(boards[0], boards[i], a) && (tip == nullptr || a.at < tip->at)) tip = &a;
  }
  v = h;
  return tip;
}
// One page of departures per stop
struct Page {
  std::vector<const Departure *> departures;
  time_t last{0};
};
inline std::vector<Page> list_pages(const std::vector<Board> &boards, time_t now) {
  std::vector<Page> out;
  for (auto &l : boards) {
    Page s;
    s.last = l.evening.last;
    for (auto &a : l.departures)
      if (reachable(a, l.walk, now) && a.at - now <= 300 * 60) s.departures.push_back(&a);
    std::stable_sort(s.departures.begin(), s.departures.end(), [](const Departure *x, const Departure *y) { return x->at < y->at; });
    if (s.departures.size() > 4) s.departures.resize(4);
    if (s.departures.size() >= 2) out.push_back(s);
  }
  return out;
}

// ---------- from choice to picture ----------
template<class Clock> Picture countdown_picture(const Choice &v, bool show_arrival, const Config &o, Clock clock, time_t marked_at) {
  Picture b;
  const Strings &S = STRINGS[o.language];
  b.language = o.language;
  if (!v.found) {
    b.t1 = v.cancelled_before ? S.cancelled : S.none;
    b.t2 = v.cancelled_before ? S.at + clock(v.cancelled_at) : S.next_24h;
    return b;
  }
  std::string route = v.a.line.empty() ? v.a.to : v.a.line + " " + v.a.to;
  if (v.cancelled_before) {
    b.t5 = clock(v.cancelled_at) + " " + S.cancelled;
    b.c5 = ORANGE;
  } else if (v.a.last) {
    b.t5 = S.last_tonight;
    b.c5 = ORANGE;
  } else if (!v.a.marked && marked_at && !o.mark_name.empty()) {
    b.t5 = o.mark_name + " " + clock(marked_at);
  } else if (show_arrival && v.a.arrives) {
    b.t5 = S.arrives + clock(v.a.arrives);
  } else if (v.has_next) {
    b.t5 = S.then + clock(v.next.at);
  }
  if (v.in > 90) {
    b.type = Picture::NEXT;
    b.t1 = S.next[v.a.mode];
    b.t2 = clock(v.a.at);
    b.t3 = route;
    b.t4 = v.a.stop;
    return b;
  }
  b.type = Picture::COUNTDOWN;
  b.leave = v.leave;
  b.t1 = v.a.stop;
  b.t2 = route;
  b.t4 = clock(v.a.at);
  b.c4 = v.a.live ? GREEN : GREY;
  if (v.a.live && v.late > 0) {
    // Planned time and delay, as on the sign at the stop
    b.t4 = clock(v.a.planned) + "  +" + std::to_string(v.late);
    b.c4 = ORANGE;
  }
  return b;
}
template<class Clock> Picture list_picture(const Page &p, time_t now, const Config &o, Clock clock, time_t marked_at) {
  Picture b;
  const Strings &S = STRINGS[o.language];
  b.language = o.language;
  b.type = Picture::LIST;
  b.t1 = p.departures.front()->stop;
  bool marks = !o.mark.empty(), has_last = false, has_marked = false;
  for (auto *a : p.departures) {
    int in = (int) ((a->at - now) / 60);
    char buf[16];
    if (in < 100) snprintf(buf, sizeof(buf), "%d min", in);
    else snprintf(buf, sizeof(buf), "%dh %02d", in / 60, in % 60);
    Picture::Row r;
    r.time = clock(a->at);
    r.route = a->line.empty() ? a->to : a->line + " " + a->to;
    r.in = a->cancelled ? S.cancelled : a->last ? S.last : buf;
    while (!r.in.empty() && r.in.back() == ' ') r.in.pop_back();
    // Unmarked routes are grey when marking is in use
    r.c_route = marks && a->marked ? GREEN : marks ? GREY : WHITE;
    r.c_time = a->cancelled ? GREY : WHITE;
    r.c_in = a->cancelled || a->last ? ORANGE : GREY;
    b.rows.push_back(r);
    has_last = has_last || a->last;
    has_marked = has_marked || (a->marked && !a->cancelled);
  }
  if (marks && !has_marked && marked_at && !o.mark_name.empty()) b.t5 = o.mark_name + " " + clock(marked_at), b.c5 = GREEN;
  else if (!has_last && p.last) b.t5 = S.last + clock(p.last), b.c5 = GREY;
  return b;
}

// "Fulham vs Arsenal (A)" -> "Fulham –", "Arsenal"
inline std::string event_title(std::string s) {
  for (const char *between : {" vs ", " vs. ", " v ", " - ", " – "}) {
    size_t i = s.find(between), n = strlen(between);
    if (i == std::string::npos || i == 0 || s.find(between, i + n) != std::string::npos) continue;
    std::string home = s.substr(0, i), away = s.substr(i + n);
    if (away.size() > 4 && (away.ends_with(" (A)") || away.ends_with(" (H)"))) away.resize(away.size() - 4);
    return home + " –\n" + away;
  }
  return s;
}
// The event, and "Wednesday 20:30"
template<class Clock> Picture event_picture(const Event &e, const Config &o, time_t now, Clock clock, const Way *way = nullptr) {
  const Strings &S = STRINGS[o.language];
  int64_t day = local_day(o.tz, e.at), days = day - local_day(o.tz, now);
  Picture b;
  b.type = Picture::EVENT;
  b.language = o.language;
  b.t1 = event_title(e.title);
  b.t2 = days <= 0 ? S.today : days == 1 ? S.tomorrow : S.weekday[weekday_of(day)];
  if (!e.all_day) b.t2 += " " + clock(e.at);
  if (way && way->leave > now) {
    b.t3 = S.leave_at + clock(way->leave) + (way->line.empty() ? "" : std::string(", ") + S.line + way->line);
    if (way->home) b.t4 = S.last_home + clock(way->home);
  }
  return b;
}
}  // namespace tinybus
