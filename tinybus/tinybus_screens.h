// The pictures on the round 240 x 240 screen.
// Canvas L needs: clear(), text(x,y,font,rgb,s), width(font,s), dot(x,y,r,rgb), box(x,y,w,h,rgb), qr(x,y,size)
#pragma once
#include "tinybus_news.h"
#include "tinybus_colours.h"
#include "tinybus_scores.h"
#include "tinybus_texts.h"
#include <cmath>

namespace tinybus {
enum FontSize { HUGE_ = 0, LARGE = 1, SMALL = 2, TINY = 3, TIME = 4 };

struct Picture {
  enum Type { MESSAGE, NOTE, GREETING, QR, NEXT, COUNTDOWN, LIST, EVENT, MATCH, OWN, TIMER, NEWS } type{MESSAGE};
  struct Row {
    std::string time, route, in;
    uint32_t c_time, c_route, c_in;
    bool operator==(const Row &o) const = default;
  };
  std::vector<Row> rows;
  std::string t1, t2, t3, t4, t5, qr;
  std::string tv;  // where the match is shown
  uint32_t c4{0x969696}, c5{0x969696};
  int played{0};  // minutes of the match, 0-90
  int own{0};  // your club in the result: 1 is the home team, 2 the away team
  int leave{0};
  int light{100};
  int language{0};
  bool test{false};  // preview of another time
  bool goal{false};  // a goal, all over the screen in c5
  uint32_t film{0};  // when the goal animation started, in ms. 0 = none
  bool lit{false};   // the whole screen in that colour, otherwise colour on black
  bool operator==(const Picture &o) const = default;
};

static constexpr uint32_t WHITE = 0xFFFFFF, GREY = 0x969696, GREEN = 0x28D25A, YELLOW = 0xFFC800, ORANGE = 0xFF7800, RED = 0xFF2828;
static constexpr uint32_t CLUB_COLOURS[6] = {YELLOW, RED, 0x4A9BFF, GREEN, ORANGE, 0xB97DFF};  // the same order as on the settings page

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

// "Saka 12, 45 (p), Rice 80" -> {"Saka 12, 45 (p)", "Rice 80"}, or only the names
inline std::vector<std::string> each_scorer(const std::string &all, bool minutes) {
  std::vector<std::string> out;
  for (size_t i = 0; i < all.size();) {
    size_t e = std::min(all.find(", ", i), all.size());
    std::string one = all.substr(i, e - i);
    i = e + 2;
    if (one.empty()) continue;
    if (!out.empty() && (one[0] == '(' || (one[0] >= '0' && one[0] <= '9'))) {
      if (minutes) out.back() += ", " + one;
      continue;
    }
    size_t cut = minutes ? std::string::npos : one.find_first_of("0123456789(");
    if (cut != std::string::npos) one.resize(cut);
    while (!one.empty() && one.back() == ' ') one.pop_back();
    out.push_back(one);
  }
  return out;
}
// Everybody who scored, over up to four rows, always inside the circle. First with minutes, and without them when there are many.
// Each team starts on a row of its own. Your own club has its colour and the other one is grey. Without a club of yours, the home team is white
template<class L, class C> void scorer_rows(L &l, const std::string &home, const std::string &away, const std::string &end, int own, uint32_t colour, C F) {
  static const int TOP = 157, STEP = 17, ROWS = 4;
  for (bool minutes : {true, false}) {
    std::vector<std::pair<std::string, bool>> rows;
    bool fits = true;
    for (bool second : {false, true}) {
      bool first = true;
      for (auto &one : each_scorer(second ? away : home, minutes)) {
        std::string longer = first ? one : rows.back().first + ", " + one;
        if (first || l.width(TINY, longer) > room(TOP + STEP * ((int) rows.size() - 1), 10, 104)) rows.push_back({one, second});
        else rows.back().first = longer;
        first = false;
        fits = fits && l.width(TINY, rows.back().first) <= room(TOP + STEP * ((int) rows.size() - 1), 10, 104);
      }
    }
    if (minutes && (!fits || rows.size() > ROWS)) continue;
    if (rows.size() > ROWS) rows.resize(ROWS), rows.back().first += ", …";
    for (size_t i = 0; i < rows.size(); i++) line(l, TOP + STEP * (int) i, F(own ? ((own == 2) == rows[i].second ? colour : 0xA0A0A0) : rows[i].second ? 0xA0A0A0 : WHITE), rows[i].first, 104, TINY);
    if (rows.size() < ROWS) line(l, 209, F(GREY), end, 104, TINY);
    return;
  }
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
    case Picture::NEWS:
      wrapped(l, F(WHITE), b.t1, 5, 112);
      line(l, 202, F(YELLOW), b.t2, 108, TINY);
      return;
    case Picture::TIMER:
      // leave = how much of the ring is lit, in degrees. t2 is the time
      for (int a = 0; a < 360; a += 3) {
        double r = (a - 90) * 3.14159265 / 180;
        int x = 120 + (int) std::lround(112 * std::cos(r)), y = 120 + (int) std::lround(112 * std::sin(r));
        if (a < b.leave) l.dot(x, y, 6, F(b.c4));
        else l.dot(x, y, 1, F(0x3C3C3C));
      }
      line(l, 64, F(WHITE), b.t1, 104);
      l.text(120, 118, b.t2.size() < 6 ? TIME : LARGE, F(b.c4), b.t2);
      line(l, 170, F(GREY), b.t3, 104);
      return;
    case Picture::OWN:
      l.own(b.light);
      return;
    case Picture::MATCH: {
      // t1 the teams, t2 big, t3 what the big number means, t4 when. leave = minutes on the ring, 0 = no ring
      if (b.goal) {
        uint32_t ink = b.lit ? ink_on(b.c5) : ink_on(b.c5) ? WHITE : b.c5;  // a dark colour can't be read on black
        if (b.lit) l.box(0, 0, 240, 240, F(b.c5));
        else ring_of_dots(l, 116, 4, 3, F(b.c5));
        l.text(120, 51, LARGE, F(ink), b.t3);
        l.text(120, 118, b.t2.size() < 5 ? HUGE_ : LARGE, F(ink), b.t2);
        line(l, 174, F(ink), b.t4, 104);
        line(l, 199, F(ink), b.t1, 104, TINY);
        return;
      }
      if (b.leave > 0) {
        for (int a = 0; a < 360; a += 3) {
          double r = (a - 90) * 3.14159265 / 180;
          int x = 120 + (int) std::lround(112 * std::cos(r)), y = 120 + (int) std::lround(112 * std::sin(r));
          if (a <= b.leave / 60.0 * 360) l.dot(x, y, 5, F(b.c4));
          else l.dot(x, y, 1, F(0x3C3C3C));
        }
      } else if (b.c4 == RED || b.c4 == GREEN) {
        // How much of the match has been played, from the top. It only closes when the match is over
        int to = b.c4 == GREEN ? 360 : std::min(b.played * 4, 351);
        for (int a = 0; a < 360; a += 3) {
          double r = (a - 90) * 3.14159265 / 180;
          int x = 120 + (int) std::lround(112 * std::cos(r)), y = 120 + (int) std::lround(112 * std::sin(r));
          if (a <= to) l.dot(x, y, 5, F(b.c4));
          else l.dot(x, y, a == 180 ? 3 : 1, F(a == 180 ? GREY : 0x3C3C3C));  // half-time is at the bottom
        }
      }
      wrapped(l, F(WHITE), b.t1, 2, b.t2.empty() ? 90 : 57);
      if (!b.t2.empty()) l.text(120, 119, b.t2.size() < 3 ? HUGE_ : LARGE, F(b.c4), b.t2);
      if (!b.t5.empty()) {  // who scored: the home team first
        auto wide = [&](int y, const std::string &all) { return l.width(TINY, all) > room(y, 10, 104); };
        if (wide(159, b.t3) || wide(181, b.t4)) return scorer_rows(l, b.t3, b.t4, b.t5, b.own, b.c5, F);
        // Both teams in the same size, the larger one only when it fits both
        int size = !b.t4.empty() && (l.width(SMALL, b.t3) > room(159, 17, 104) || l.width(SMALL, b.t4) > room(181, 17, 104)) ? TINY : SMALL;
        line(l, b.t4.empty() ? 166 : 159, F(b.own == 1 ? b.c5 : b.own == 2 ? 0xA0A0A0 : WHITE), b.t3, 104, size);
        line(l, 181, F(b.own == 2 ? b.c5 : b.own == 1 ? 0xA0A0A0 : WHITE), b.t4, 104, size);
        line(l, b.t4.empty() ? 192 : 203, F(GREY), b.t5, 104, TINY);
        return;
      }
      line(l, b.tv.empty() ? 164 : 160, F(GREY), b.t3, 104);
      line(l, b.tv.empty() ? 191 : 183, F(YELLOW), b.t4, 104);
      line(l, 205, F(WHITE), b.tv, 104, TINY);
      return;
    }
    case Picture::LIST: {
      if (b.test) l.text(120, 25, TINY, F(ORANGE), S.test);
      line(l, 46, F(GREY), b.t1, 114, TINY);
      // Five rows are closer together, and farther in from the round edge
      bool five = b.rows.size() > 4;
      int left = five ? 34 : 17, right = 240 - left, step = five ? 27 : 30, y = 126 - (int) (b.rows.size() - 1) * step / 2;
      for (auto &r : b.rows) {
        int wt = l.width(SMALL, r.time), wi = l.width(TINY, r.in);
        l.text(left + wt / 2, y, SMALL, F(r.c_time), r.time);
        l.text(right - wi / 2, y, TINY, F(r.c_in), r.in);
        int from = left + wt + 7, max = right - wi - 4 - from;
        std::string s = r.route, end;
        size_t n = s.size();
        if (n > 4 && s[n - 1] == ')' && s[n - 3] == '(') end = s.substr(n - 4), s.resize(n - 4);  // keep " (H)" when the name is too long
        while (!s.empty() && l.width(TINY, s + end) > max) drop_last_char(s);
        s += end;
        l.text(from + l.width(TINY, s) / 2, y, TINY, F(r.c_route), s);
        y += step;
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
inline std::string event_title(const std::string &s) {
  std::string home, away;
  return teams(s, home, away) ? home + " –\n" + away : s;
}
inline Picture news_picture(const std::string &title, const std::string &source) {
  Picture b;
  b.type = Picture::NEWS;
  b.t1 = title;
  b.t2 = source;
  return b;
}
// 30.12, or 12/30 with a 12-hour clock
inline std::string short_date(int64_t day, const Config &o) {
  int y, m, d;
  date_from_days(day, y, m, d);
  return o.clock12 ? std::to_string(m) + "/" + std::to_string(d) : std::to_string(d) + "." + std::to_string(m) + (o.language == 1 || o.language == 2 ? "." : "");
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

// ---------- the football bus ----------
// Who shows a tournament in Norway: a list of our own, from who has bought the rights, and nothing is fetched from the channels.
// To be checked before every season, so nothing is said about matches after this one
static constexpr time_t TV_CHECKED_UNTIL = 1814400000;  // 1 July 2027
inline std::string tv_channel(Cup cup, time_t at, const Config &o) {
  if (at >= TV_CHECKED_UNTIL) return "";
  int shown = (cup == PREMIER_LEAGUE ? 1 : cup == CHAMPIONS_LEAGUE ? 2 : cup == ENGLISH_CUP ? 3 : 0) & o.tv;
  return shown == 3 ? "Viaplay / TV 2" : shown == 2 ? "TV 2" : shown == 1 ? "Viaplay" : "";
}
template<class Clock> Picture match_picture(const Event &e, const Config &o, time_t now, Clock clock, const Score *score = nullptr) {
  const Strings &S = STRINGS[o.language];
  int64_t day = local_day(o.tz, e.at), days = day - local_day(o.tz, now);
  Picture b;
  b.type = Picture::MATCH;
  b.language = o.language;
  b.t1 = event_title(e.title);
  b.c4 = WHITE;
  if (!score || score->state != Score::DONE) b.tv = tv_channel(e.cup, e.at, o);
  // Extra time: the match goes on for as long as the service says so
  if (on_now(e, now) || (score && now >= e.at && (score->state == Score::PLAY || score->state == Score::BREAK))) {
    b.t2 = "LIVE";
    b.played = played(e, score, now);
    b.t3 = S.match_on;
    b.t4 = S.started + clock(e.at);
    b.c4 = RED;
    if (score && score->known()) {
      b.t2 = score->text();
      if (score->state == Score::BREAK) b.t3 = S.half_time;
      if (score->state == Score::PLAY && score->minute > 0) b.t3 = std::to_string(score->minute) + "'";
      if (score->state == Score::DONE) b.t3 = S.full_time, b.c4 = GREEN;
    }
    return b;
  }
  int minutes = (int) ((e.at - now + 59) / 60);
  b.t4 = days <= 0 ? S.today : days == 1 ? S.tomorrow : days < 7 ? S.weekday[weekday_of(day)] : short_date(day, o);
  if (!e.all_day) b.t4 += " " + clock(e.at);
  if (e.all_day || minutes > 24 * 60) {
    if (days > 0) {
      b.t2 = std::to_string(days);
      b.t3 = days == 1 ? S.day_left : S.days_left;
    }
  } else if (minutes > 60) {
    char s[12];
    snprintf(s, sizeof(s), "%d:%02d", minutes / 60, minutes % 60);
    b.t2 = s;
    b.t3 = S.to_start;
  } else {
    b.t2 = std::to_string(minutes);
    b.t3 = S.min_to_start;
    b.leave = minutes;
    b.c4 = minutes > 30 ? GREEN : minutes > 10 ? YELLOW : RED;
  }
  return b;
}
// "Club Brugge" -> Brugge, "Shakhtar Donetsk" -> Shakhtar, "Bodø/Glimt" -> Glimt
inline std::string short_club(const std::string &s) {
  static const char *const FRONT[] = {"Club", "Crystal", "Aston", "Real", "Eintracht", "Borussia", "FC", "SC", "SV", "RB", "RC", "VfL", "VfB", "TSG", "DSC", "1.", "Union", "Fortuna", "Dynamo", "Hapoel", "Slovan"};
  size_t slash = s.find('/');
  if (slash != std::string::npos && slash + 1 < s.size()) return s.substr(slash + 1);
  size_t space = s.find(' ');
  if (space == std::string::npos) return s;
  std::string first = s.substr(0, space);
  for (auto *x : FRONT)
    if (first == x) return s.substr(s.rfind(' ') + 1);
  return first;
}
// Both clubs on one row. The longest name is made shorter first
inline std::string both_clubs(std::string home, std::string away) {
  auto length = [](const std::string &s) { return std::count_if(s.begin(), s.end(), [](char c) { return (c & 0xC0) != 0x80; }); };
  bool home_first = length(home) >= length(away);
  for (bool turn : {true, false})
    if (length(home) + length(away) > 16) {
      std::string &x = turn == home_first ? home : away;
      x = short_club(x);
    }
  return home + "–" + away;
}
// The next four. With one club, the row shows who it meets, and H or A for home and away
template<class Clock> Picture fixtures_picture(const std::vector<Match> &all, const Config &o, Clock clock, const std::string &club = "") {
  const Strings &S = STRINGS[o.language];
  Picture b;
  b.type = Picture::LIST;
  b.language = o.language;
  b.t1 = S.fixtures;
  size_t n = std::min<size_t>(all.size(), 4);
  std::string home, away, own = club.empty() ? own_club({all.begin(), all.begin() + n}) : club;
  bool single = !own.empty();
  for (size_t i = 0; i < n; i++) {
    const Event &e = *all[i].event;
    Picture::Row r;
    r.time = short_date(local_day(o.tz, e.at), o);
    r.c_time = r.c_route = i == 0 ? WHITE : 0xB4B4B4;  // the next match is brighter. Yellow is kept for your clubs in the tables
    r.c_in = GREY;
    bool two = teams(e.title, home, away);
    if (single) {
      std::string other = home == own ? away : home;
      if (other.size() > 13 && other.rfind(' ', 13) != std::string::npos) other.resize(other.rfind(' ', 13));  // "Nottingham"
      r.route = other + " (" + (home == own ? S.home : S.away) + ")";
      if (!e.all_day) r.in = clock(e.at);
    } else {
      r.route = two ? both_clubs(home, away) : e.title;
    }
    b.rows.push_back(r);
  }
  return b;
}
// The kitchen timer. When it's finished, the whole ring blinks and the time since then is shown
template<class Clock> Picture timer_picture(const Timer &t, const Config &o, int64_t ms, time_t now, Clock clock) {
  const Strings &S = STRINGS[o.language];
  Picture b;
  b.type = Picture::TIMER;
  b.language = o.language;
  b.t1 = !t.name.empty() ? t.name : t.state == Timer::UP ? S.stopwatch : S.timer;
  if (t.state == Timer::DOWN) {
    int left = t.seconds_left(ms);
    b.t2 = time_text(left);
    b.leave = std::max(1, (int) ((int64_t) left * 360000 / std::max<int64_t>(1000, t.length)));
    b.c4 = t.paused ? GREY : left > 60 ? GREEN : left > 10 ? YELLOW : RED;
    b.t3 = t.paused ? S.paused : now > 1750000000 ? S.done_at + clock(now + left) : "";
  } else if (t.state == Timer::UP) {
    int s = (int) (t.passed(ms) / 1000);
    b.t2 = time_text(s);
    b.leave = s % 60 * 6 + 1;
    b.c4 = t.paused ? GREY : 0x4A9BFF;
    b.t3 = t.paused ? S.paused : "";
  } else {
    int s = (int) (t.passed(ms) / 1000);
    b.t2 = time_text(s);
    b.t3 = S.done;
    b.leave = s % 2 ? 0 : 360;
    b.c4 = s % 2 ? ORANGE : RED;
  }
  return b;
}
// The last result, for the rest of the day
inline Picture result_picture(const Event &e, const Score &score, const Config &o, bool win = false, const std::string &goals = "", const std::string &club = "") {
  const Strings &S = STRINGS[o.language];
  Picture b;
  b.type = Picture::MATCH;
  b.language = o.language;
  b.t1 = event_title(e.title);
  b.t2 = score.text();
  b.t3 = S.full_time;
  b.t4 = short_date(local_day(o.tz, e.at), o);
  b.c4 = win ? GREEN : WHITE;  // green has the ring around it
  size_t middle = goals.find(';');
  if (middle != std::string::npos && goals.size() > 1) {
    std::string home = goals.substr(0, middle), away = goals.substr(middle + 1);
    b.t5 = std::string(S.full_time) + " " + b.t4;
    b.t3 = home.empty() ? away : home;
    b.t4 = home.empty() ? "" : away;
    std::string first, second;
    if (!club.empty() && teams(e.title, first, second)) {
      int h = same_club(club, first), a = same_club(club, second);
      b.own = h > a ? 1 : a > h ? 2 : 0;
      b.c5 = CLUB_COLOURS[o.club];
      if (home.empty()) b.own = b.own == 2 ? 1 : b.own == 1 ? 2 : 0;  // only one team on the screen, in the first place
    }
  }
  return b;
}
// Your clubs in this table, the main club first
inline std::vector<Club> table_clubs(const std::vector<Club> &clubs, const std::vector<TableRow> &table) {
  std::vector<Club> out;
  for (auto &c : clubs)
    for (auto &r : table)
      if (!c.name.empty() && same_club(c.name, r.names) > 3) {
        out.push_back(c);
        break;
      }
  return out;
}
inline size_t table_place(const std::string &club, const std::vector<TableRow> &all) {
  size_t best = all.size();
  int most = 3;
  for (size_t i = 0; i < all.size() && !club.empty(); i++) {
    int k = same_club(club, all[i].names);
    if (k > most) most = k, best = i;
  }
  return best;
}
// Five places: the top, or the places around one of your clubs
inline Picture table_picture(const std::vector<TableRow> &all, const std::vector<Club> &clubs, const std::string &around, const Config &o, const std::string &title = "") {
  Picture b;
  b.type = Picture::LIST;
  b.language = o.language;
  b.t1 = title.empty() ? STRINGS[o.language].table : title;
  size_t n = std::min<size_t>(all.size(), 5), from = 0, middle = table_place(around, all);
  if (middle < all.size() && middle > 2) from = std::min(middle - 2, all.size() - n);
  for (size_t i = from; i < from + n; i++) {
    Picture::Row r;
    r.time = std::to_string(all[i].place);
    r.route = all[i].name;
    r.in = std::to_string(all[i].points);
    r.c_time = r.c_route = r.c_in = 0xC8C8C8;
    for (auto &c : clubs)
      if (table_place(c.name, all) == i) r.c_time = r.c_route = r.c_in = c.main || clubs.size() == 1 ? CLUB_COLOURS[o.club] : YELLOW;
    b.rows.push_back(r);
  }
  return b;
}
// Which tables to show, one picture each: the top, and the places around every club of yours that isn't up there
struct TablePage {
  size_t table;
  std::string around;
};
inline std::vector<TablePage> table_pages(size_t table, const std::vector<TableRow> &rows, const std::vector<Club> &clubs) {
  std::vector<TablePage> out;
  if (rows.empty()) return out;
  out.push_back({table, ""});
  std::vector<size_t> seen;
  for (auto &c : clubs) {
    size_t i = table_place(c.name, rows);
    if (i < 5 || i >= rows.size()) continue;
    bool near = false;  // already on the page of another club
    for (size_t k : seen) near = near || (i + 2 >= k && i <= k + 2);
    if (!near) seen.push_back(i), out.push_back({table, c.name});
  }
  return out;
}
// Everything your clubs play today, with the scores
template<class Clock> Picture today_picture(const std::vector<Followed> &all, const Config &o, Clock clock) {
  Picture b;
  b.type = Picture::LIST;
  b.language = o.language;
  b.t1 = STRINGS[o.language].today;
  for (auto &f : all) {
    if (b.rows.size() == 5) break;
    std::string home, away;
    Picture::Row r;
    bool known = !o.hide && f.score.known();
    r.time = known ? f.score.text() : clock(f.event.at);
    r.route = teams(f.event.title, home, away) ? both_clubs(home, away) : f.event.title;
    r.c_time = known && f.playing() ? RED : WHITE;
    r.c_route = 0xC8C8C8;
    r.c_in = GREY;
    b.rows.push_back(r);
  }
  return b;
}
// A goal takes the whole screen, in the colour of the club that scored. For your own club, a colour you have chosen comes first
inline Picture goal_picture(const Event &e, const Config &o, const Score &score, int side, bool ours, bool lit) {
  Picture b;
  b.type = Picture::MATCH;
  b.language = o.language;
  b.goal = true;
  b.lit = lit;
  b.t1 = event_title(e.title);
  b.t2 = score.text();
  b.t3 = STRINGS[o.language].goal;
  std::string home, away;
  if (teams(e.title, home, away)) b.t1 = both_clubs(home, away), b.t4 = side > 0 ? home : away;  // t4 = who scored
  b.c5 = ours && o.club ? CLUB_COLOURS[o.club] : club_colour(b.t4, ours ? CLUB_COLOURS[o.club] : WHITE);
  return b;
}
// The other matches in the league that are played now or have just finished, five at a time
inline std::vector<Picture> league_pages(const std::vector<Score> &all, const Config &o, time_t now) {
  std::vector<const Score *> on;
  for (auto &s : all)
    if (s.known() && s.at <= now && now - s.at < 4 * 3600) on.push_back(&s);
  std::vector<Picture> out;
  // The results stay until four hours after kick-off, also when nobody plays any more
  std::stable_sort(on.begin(), on.end(), [](const Score *a, const Score *b) { return a->league != b->league ? a->league < b->league : a->at < b->at; });
  for (auto *s : on) {
    std::string title = league_name(s->league);
    if (out.empty() || out.back().rows.size() == 5 || out.back().t1 != title) {
      out.push_back({});
      out.back().type = Picture::LIST;
      out.back().language = o.language;
      out.back().t1 = title;
    }
    Picture::Row r;
    r.time = s->text();
    r.route = both_clubs(s->home_name, s->away_name);
    r.c_time = s->state == Score::DONE ? WHITE : RED;
    r.c_route = 0xC8C8C8;
    r.c_in = GREY;
    out.back().rows.push_back(r);
  }
  return out;
}
// Looking up a club in the table takes some milliseconds on the bus, so what has been found is kept until the table changes
struct Places {
  std::vector<TableRow> rows;
  std::vector<std::pair<std::string, size_t>> found;
  size_t of(const std::string &club, const std::vector<TableRow> &now) {
    bool same = rows.size() == now.size();
    for (size_t i = 0; i < now.size() && same; i++) same = rows[i].names == now[i].names;
    if (!same) rows = now, found.clear();
    for (auto &x : found)
      if (x.first == club) return x.second;
    if (found.size() > 80) found.clear();
    found.push_back({club, table_place(club, now)});
    return found.back().second;
  }
};
// A match without your club that is worth the big picture: it is played now, or starts within half an hour
struct Rival {
  const Score *score;
  size_t row;  // the club in the table that it is about
};
static constexpr int ALL_CLUBS = 20, FEW_MATCHES = 3, REMIND = 30 * 60;
// Those of the nearest clubs in the table: the fewest points from yours, then the fewest places. quiet = your club doesn't play today,
// and then all the matches are shown when they are few
inline std::vector<Rival> rival_matches(const std::vector<Score> &all, const std::string &league, const std::vector<TableRow> &rows, const std::string &club, int many, bool quiet, time_t now, Places &places_of) {
  std::vector<Rival> out;
  size_t mine = places_of.of(club, rows);
  if (many <= 0 || mine >= rows.size()) return out;
  std::vector<const Score *> on;
  for (auto &s : all) {
    if (s.league != league) continue;
    bool playing = s.known() && (s.state == Score::PLAY || s.state == Score::BREAK) && s.at <= now && now - s.at < 3 * 3600;
    // The service can be late, or silent for a whole match. Then the clock decides, and the screen says LIVE without a score
    bool begun = s.state != Score::DONE && s.state != Score::OFF && !s.known() && s.at <= now && now - s.at < EVENT_ON;
    if (playing || begun || (s.state == Score::BEFORE && s.at > now && s.at - now <= REMIND)) on.push_back(&s);
  }
  if (on.empty()) return out;
  std::vector<size_t> near;
  for (size_t i = 0; i < rows.size(); i++)
    if (i != mine) near.push_back(i);
  auto places = [&](size_t i) { return i > mine ? i - mine : mine - i; };
  std::stable_sort(near.begin(), near.end(), [&](size_t a, size_t b) {
    int x = std::abs(rows[a].points - rows[mine].points), y = std::abs(rows[b].points - rows[mine].points);
    return x != y ? x < y : places(a) < places(b);
  });
  if (many < ALL_CLUBS && !(quiet && on.size() <= FEW_MATCHES) && near.size() > (size_t) many) near.resize(many);
  std::vector<std::pair<size_t, size_t>> clubs;
  for (auto *s : on) clubs.push_back({places_of.of(s->home, rows), places_of.of(s->away, rows)});
  for (size_t i : near)
    for (size_t k = 0; k < on.size(); k++)
      if (on[k] && (clubs[k].first == i || clubs[k].second == i)) out.push_back({on[k], i}), on[k] = nullptr;
  return out;
}
// "2. Man City (-3)": the place, and the points compared with yours
template<class Clock> Picture rival_picture(const Rival &r, const std::vector<TableRow> &rows, const std::string &club, const Config &o, time_t now, Clock clock) {
  Event e;
  e.title = r.score->home_name + " - " + r.score->away_name;
  e.at = r.score->at;
  e.cup = r.score->league == "PL" ? PREMIER_LEAGUE : r.score->league == "CL" ? CHAMPIONS_LEAGUE : NO_CUP;
  Picture b = match_picture(e, o, now, clock, r.score);
  int gap = rows[r.row].points - rows[table_place(club, rows)].points;
  b.t4 = std::to_string(rows[r.row].place) + ". " + rows[r.row].name + " (" + (gap > 0 ? "+" : "") + std::to_string(gap) + ")";
  return b;
}
}  // namespace tinybus
