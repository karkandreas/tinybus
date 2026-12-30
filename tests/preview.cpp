// Draws the screens to text commands for tests/preview.py
#include "../tinybus/tinybus_screens.h"
#include <fstream>
#include <iostream>
#include <map>
using namespace tinybus;
std::map<std::string, double> W[5];
struct Out {
  void clear() { puts("N"); }
  int width(int f, const std::string &s) { double w = 0; for (size_t i = 0; i < s.size();) { size_t n = 1; while (i + n < s.size() && (s[i + n] & 0xC0) == 0x80) n++; w += W[f][s.substr(i, n)]; i += n; } return (int) std::ceil(w); }
  void text(int x, int y, int f, uint32_t c, const std::string &s) { printf("T\t%d\t%d\t%d\t%u\t%s\n", x, y, f, c, s.c_str()); if (f < 2 && width(f, s) > 226) fprintf(stderr, "too wide: %s\n", s.c_str()); }
  void dot(int x, int y, int r, uint32_t c) { printf("S\t%d\t%d\t%d\t%u\n", x, y, r, c); }
  void box(int x, int y, int w, int h, uint32_t c) { printf("R\t%d\t%d\t%d\t%d\t%u\n", x, y, w, h, c); }
  void qr(int, int, int) {}
  void own(int) {}
};
static std::string clk(time_t t) { char b[8]; tm u; gmtime_r(&t, &u); strftime(b, 8, "%H:%M", &u); return b; }
static Departure dep(time_t at, const char *line, const char *to, const char *stop, int late = 0, bool live = true) { Departure d; d.at = at + late * 60; d.planned = at; d.line = line; d.to = to; d.stop = stop; d.live = live; d.mode = M_BUS; return d; }
int main(int, char **a) {
  std::ifstream f(a[1]); int k; std::string c; double w;
  while (f >> k >> c >> w) W[k][c == "SP" ? " " : c] = w;
  Out l;
  time_t t0 = 1798266000;  // 06:20
  struct Place { const char *stop, *l1, *t1, *l2, *t2; } P[4] = {{"Market Street", "12", "City Centre", "N7", "Harbour"}, {"Torget", "12", "Sentrum", "31", "Havna"}, {"Marktplatz", "12", "Hauptbahnhof", "M4", "Hafen"}, {"Plaza Mayor", "12", "Centro", "N7", "Puerto"}};
  for (int g = 0; g < 4; g++) {
    Config o; o.language = g; auto &p = P[g];
    Board b; b.walk = 4;
    b.departures = {dep(t0 + 1680, p.l1, p.t1, p.stop), dep(t0 + 2580, p.l2, p.t2, p.stop, 0, false), dep(t0 + 3480, p.l1, p.t1, p.stop), dep(t0 + 4680, p.l2, p.t2, p.stop)};
    auto show = [&](time_t now) { draw(l, countdown_picture(choose({b}, now), false, o, clk, 0)); };
    show(t0); show(t0 + 1080);
    b.departures[0].at += 180; show(t0 + 1320); b.departures[0].at -= 180;
    show(t0 + 1435); show(t0 - 9000);
    draw(l, list_picture(list_pages({b}, t0)[0], t0, o, clk, 0));
    Choice v = choose({b}, t0); v.a.last = true; draw(l, countdown_picture(v, false, o, clk, 0));
    Picture q; q.type = Picture::QR; q.language = g; q.t1 = STRINGS[g].pick_stop; q.t2 = "192.168.1.50"; q.t3 = STRINGS[g].on_phone; draw(l, q);
    Picture m; m.language = g; m.t1 = STRINGS[g].no_contact; m.t2 = STRINGS[g].timetable; m.t3 = STRINGS[g].retrying; draw(l, m);
    Picture s = countdown_picture(choose({b}, t0), false, o, clk, 0); s.test = true; draw(l, s);
  }
}
