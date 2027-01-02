// TinyBus on the ESP32-C3, as an ESPHome include. Fetches departures straight from the timetable service.
#pragma once
#include "tinybus_page.h"
#include "tinybus_screens.h"
#include "tinybus_goal.h"
#include "tinybus_update.h"

#include "esphome/components/display/display.h"
#include "esphome/components/font/font.h"
#include "esphome/components/network/util.h"
#include "esphome/components/ota/ota_backend_factory.h"
#include "esphome/components/qr_code/qr_code.h"
#include "esphome/components/time/posix_tz.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/components/wifi/scan_list.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"
#include "esphome/core/time.h"

#include <esp_crt_bundle.h>
#include <esp_heap_caps.h>
#include <esp_http_client.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <atomic>
#include <mutex>
#include <nvs.h>
#include <nvs_flash.h>

namespace tinybus {
using namespace esphome;

static const char *const TAG = "tinybus";
static const char *const AP_NAME = "TinyBus";

struct Canvas {
  display::Display &d;
  font::Font *const *f;
  qr_code::QrCode *q;
  static Color c(uint32_t v) { return Color((uint8_t) (v >> 16), (uint8_t) (v >> 8), (uint8_t) v); }
  void clear() { d.fill(Color::BLACK); }
  int width(int i, const std::string &s) {
    int w = 0, x = 0, b = 0, h = 0;
    f[i]->measure(s.c_str(), &w, &x, &b, &h);
    return w;
  }
  void text(int x, int y, int i, uint32_t v, const std::string &s) {
    if (!fast || (y + 34 >= top && y - 34 < end)) d.print(x, y, f[i], c(v), display::TextAlign::CENTER, s.c_str());
  }
  // The screen is drawn in strips, since there isn't memory for all of it. What lies outside the strip is skipped
  int top{0}, end{240};
  void dot(int x, int y, int r, uint32_t v) {
    if (!fast) return d.filled_circle(x, y, r, c(v));
    for (int i = std::max(y - r, top); i <= std::min(y + r, end - 1); i++) {
      int h = 0, left = r * r + r - (i - y) * (i - y);
      while ((h + 1) * (h + 1) <= left) h++;
      row(x - h, i, 2 * h + 1, v);
    }
  }
  void box(int x, int y, int w, int h, uint32_t v) {
    if (!fast) return d.filled_rectangle(x, y, w, h, c(v));
    for (int i = std::max(y, top); i < std::min(y + h, end); i++) row(x, i, w, v);
  }
  // A whole row at a time is copied into the buffer, much faster than pixel by pixel
  bool fast{false};
  void row(int x, int y, int w, uint32_t v) {
    static uint16_t ink[240];
    static uint32_t has = 1u << 31;
    if (x < 0) w += x, x = 0;
    w = std::min(w, 240 - x);
    if (w <= 0) return;
    if (v != has) {
      uint16_t k = display::ColorUtil::color_to_565(c(v));
      std::fill_n(ink, 240, (uint16_t) (k >> 8 | k << 8));
      has = v;
    }
    d.draw_pixels_at(x, y, w, 1, (const uint8_t *) ink, display::COLOR_BITNESS_565, true);
  }
  void fill(uint32_t v) { d.fill(c(v)); }
  void stroke(int x1, int y1, int x2, int y2, uint32_t v) {
    if (std::max(y1, y2) >= top && std::min(y1, y2) < end) d.line(x1, y1, x2, y2, c(v));
  }
  // A triangle, filled row by row inside the strip
  void wedge(int x1, int y1, int x2, int y2, int x3, int y3, uint32_t v) {
    const int px[3] = {x1, x2, x3}, py[3] = {y1, y2, y3};
    int a = std::max({std::min({y1, y2, y3}), top, 0}), b = std::min({std::max({y1, y2, y3}), end - 1, 239});
    for (int y = a; y <= b; y++) {
      int from = 999, to = -999;
      for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3, lo = std::min(py[i], py[j]), hi = std::max(py[i], py[j]);
        if (y < lo || y > hi || lo == hi) continue;
        int x = px[i] + (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]);
        from = std::min(from, x), to = std::max(to, x);
      }
      row(from, y, to - from + 1, v);
    }
  }
  void qr(int x, int y, int max) {
    int n = q->get_size();
    if (n <= 0) return;
    int s = max / n, k = n * s / 2;
    q->draw(&d, x - k, y - k, Color::BLACK, s);
  }
  // Read from the flash a few rows at a time, since there isn't memory for all of it
  void own(int light);
};
inline std::string read_nvs(const char *name) {
  nvs_handle_t h;
  std::string s;
  if (nvs_open("tinybus", NVS_READONLY, &h) != ESP_OK) return s;
  size_t n = 0;
  if (nvs_get_blob(h, name, nullptr, &n) == ESP_OK && n > 0 && n < 16000) {
    s.resize(n);
    if (nvs_get_blob(h, name, s.data(), &n) != ESP_OK) s.clear();
  }
  nvs_close(h);
  return s;
}
inline void Canvas::own(int light) {
  std::string colours = read_nvs("own_c");
  if (colours.size() != OWN_COLOURS) return;
  std::vector<Color> pal(256);
  for (int i = 0; i < 256; i++) pal[i] = c(dim((uint32_t) (uint8_t) colours[i * 3] << 16 | (uint32_t) (uint8_t) colours[i * 3 + 1] << 8 | (uint8_t) colours[i * 3 + 2], light));
  for (int p = 0; p < OWN_PARTS; p++) {
    std::string rows = read_nvs(("own_" + std::to_string(p)).c_str());
    if (rows.size() != OWN_PART) continue;
    for (int i = 0; i < OWN_PART; i++) {
      int x = i % 240, y = p * OWN_ROWS + i / 240;
      if ((2 * x - 239) * (2 * x - 239) + (2 * y - 239) * (2 * y - 239) < 240 * 240) d.draw_pixel_at(x, y, pal[(uint8_t) rows[i]]);
    }
  }
}

struct LeagueTable {
  std::string league;
  std::vector<TableRow> rows;
  uint32_t next{0};
  Places places{};
};

class TinyBus final : public AsyncWebHandler {
 public:
  // Called once, before wifi starts. contact = where the timetable services can reach the maker of this firmware
  void start(display::Display *screen, qr_code::QrCode *qr, font::Font *a, font::Font *b, font::Font *c, font::Font *d, font::Font *e, const char *version, const char *contact) {
    screen_ = screen;
    qr_ = qr;
    font_[0] = a; font_[1] = b; font_[2] = c; font_[3] = d; font_[4] = e;
    version_ = version;
    contact_ = contact;
    std::string s = read_nvs("config");
    if (!s.empty() && !read_config(s, config_)) ESP_LOGW(TAG, "Saved settings could not be read");
    use_time_zone(config_.tz);
    key_ = read_nvs("fd_key");
    just_updated_ = !read_nvs("updated").empty();
    own_ = read_nvs("own_c").size() == OWN_COLOURS ? 1 : 0;
    code_ = read_nvs("code");
    if (code_.size() != 8) {
      char k[9];
      snprintf(k, sizeof(k), "%08u", (unsigned) (esp_random() % 100000000u));
      code_ = k;
      write_nvs("code", code_);
    }
    wifi::WiFiAP ap = wifi::global_wifi_component->get_ap();
    ap.set_ssid(AP_NAME);
    ap.set_password(code_);
    wifi::global_wifi_component->set_ap(ap);
    web_server_base::global_web_server_base->add_handler(this);
  }

  // Called every second from the main loop
  void tick() {
    auto *w = wifi::global_wifi_component;
    uint32_t ms = millis();
    if (!running_) {
      running_ = true;
      web_server_base::global_web_server_base->init();
      xTaskCreate([](void *p) { static_cast<TinyBus *>(p)->fetch_loop(); }, "fetch", 9216, this, 1, &task_);
      started_ = ms;
    }
    do_pending();
    {
      std::lock_guard<std::mutex> lock(m_);
      if (shift_ != wanted_shift_) {
        shift_ = wanted_shift_;
        forget_boards();
        if (task_) xTaskNotifyGive(task_);
      }
    }
    bool online = w->is_connected();
    if (online && !was_online_) {
      online_ms_ = ms;
      has_been_online_ = true;
      if (task_) xTaskNotifyGive(task_);
    }
    was_online_ = online;
    if (just_updated_) check_update(online, ms);

    Picture b;
    turn_ = Turn();
    time_t now = clock_now();
    bool clock_ok = now > 1750000000;
    ESPTime t = clock_ok ? ESPTime::from_epoch_local(now) : ESPTime{};
    {
      std::lock_guard<std::mutex> lock(m_);
      bool portal = w->is_ap_active();
      if (preview_ && (int32_t) (preview_until_ - ms) <= 0) {
        preview_ = false;
        wanted_shift_ = 0;
      }
      std::string ssid = w->has_sta() ? w->get_sta().get_ssid().str() : "";
      status_ap_ = portal && !online;
      status_ssid_ = ssid;
      status_ip_ = online ? ip() : "";
      if (clock_ok) {
        minute_ = t.hour * 60 + t.minute;
        weekday_ = (t.day_of_week + 5) % 7;  // ESPHome: 1 = Sunday
      }
      online_ = online;
      clock_ok_ = clock_ok;
      uint8_t mask = mask_now();
      if (clock_ok && mask != mask_fetched_ && mask != mask_asked_) {
        mask_asked_ = mask;
        if (task_) xTaskNotifyGive(task_);
      }
      bool night = clock_ok && config_.night_from != config_.night_to && in_period(minute_, config_.night_from, config_.night_to);
      auto clock = [this](time_t x) { return clock_text(x, config_.clock12); };
      Choice v;
      bool fresh = fetched_ != 0 && mask == mask_fetched_ && now - fetched_ < 1500;
      if (fresh) v = choose(boards_, now);
      if (fresh && !v.found && !empty_) {
        // The last known departure just left. Fetch more instead of saying that there is nothing.
        fresh = false;
        fetched_ = 0;
        if (task_) xTaskNotifyGive(task_);
      }
      bool football = config_.mode == FOOTBALL;
      std::vector<Match> games = all_matches(now);
      const Departure *tip = fresh ? prefer_main_stop(boards_, now, v) : nullptr;
      if (fresh) pause_ = fetch_pause(v, config_.source, night);
      b = pick_picture(ms, online, portal, ssid, clock_ok, mask, fresh, v, now, clock, games);
      if (tip != nullptr && b.type == Picture::COUNTDOWN && !v.a.last) {
        b.t5 = tip->stop + " " + clock(tip->at);
        b.c5 = YELLOW;
      }
      // Now and then a list of the next departures, but never when it's nearly time to leave
      bool list_now = config_.list == 2 || (config_.list == 1 && in_period(minute_, config_.list_from, config_.list_to));
      if (b.type == Picture::COUNTDOWN && list_now && v.leave >= 10 && now % 32 >= 32 - config_.show[SHOW_LIST]) {
        auto pages = list_pages(boards_, now);
        if (!pages.empty()) {
          auto &p = pages[(size_t) (now / 32) % pages.size()];
          b = list_picture(p, now, config_, clock, next_marked(boards_, now, p.departures.back()->at));
        }
      }
      b.test = shift_ != 0;
      b.language = config_.language;
      next_text_ = v.found ? (shift_ ? "TEST: " : "") + v.a.line + " " + v.a.to + ", " + clock(v.a.at) + ", " + v.a.stop : "";
      message_ = b.type == Picture::MESSAGE ? b.t1 : "";
      next_ = Next{};
      if (v.found && !shift_) next_ = {true, v.a.live, v.leave, v.late, v.a.line.empty() ? v.a.to : v.a.line + " " + v.a.to, v.a.stop, clock(v.a.at)};
      // Extra info: 6 of 128 seconds, never at night or when it's nearly time to leave
      event_ = NextEvent{};
      if (clock_ok && !shift_ && !games.empty()) {
        const Event &e = *headline(games, now)->event;
        event_ = {e.title, iso_utc(e.at), (int) std::max<int64_t>(0, (e.at - now + 59) / 60), on_now(e, now), ""};
        const Followed *f = nullptr;  // this match, or the last one of today
        for (auto &x : followed_)
          if (x.score.known() && x.event.at + 3 * 3600 > now && (!f || x.same(e) || (!f->same(e) && x.calendar < f->calendar))) f = &x;
        if (!config_.hide && f) event_.score = f->score.text();
      }
      bool calm = (b.type == Picture::MATCH && b.leave == 0 && !b.goal) || b.type == Picture::NEXT || (b.type == Picture::COUNTDOWN && v.leave >= 10);
      if (info_on_ && !info_.empty() && calm && !night && ms - info_seen_ms_ < 90000 && now % 128 >= 8 && now % 128 < 14) {
        b = Picture{};
        std::string *lines[] = {&b.t1, &b.t2, &b.t3};
        size_t from = 0;
        for (auto *l : lines) {
          size_t to = info_.find('|', from);
          *l = info_.substr(from, to == std::string::npos ? to : to - from);
          if (to == std::string::npos) break;
          from = to + 1;
        }
      }
      // The next event from a calendar, half a round later. Several calendars take turns
      if (!football && info_on_ && calm && !night && config_.show[SHOW_EVENT] && now % 128 >= 72 && now % 128 < 74 + config_.show[SHOW_EVENT]) {
        std::vector<const Event *> soon;
        for (auto &k : calendars_)
          if (const Event *e = next_event(k.events, config_.tz, now)) soon.push_back(e);
        if (!soon.empty()) {
          const Event &e = *soon[(size_t) (now / 128) % soon.size()];
          Picture p = event_picture(e, config_, now, clock, way_to(e));
          p.test = b.test;
          if (now % 128 < 72 + config_.show[SHOW_EVENT] + (p.t3.empty() ? 0 : 2)) b = p;  // the way there takes longer to read
        }
      }
      // A headline, in the first half of the round
      if (!football && info_on_ && calm && !night && !news_.empty() && config_.show[SHOW_NEWS] && now % 128 >= 40 && now % 128 < 40 + std::max(config_.show[SHOW_NEWS], news_seconds(news_))) {
        bool test = b.test;
        auto &h = news_[(size_t) (now / 128) % news_.size()];
        b = news_picture(h.title, h.source);
        b.test = test;
      }
      // The last hour before we leave for an event: every half minute, whatever else is on
      if (info_on_ && !night && !b.goal && now % 32 >= 20 && now % 32 < 30 && (b.type == Picture::NEXT || b.type == Picture::COUNTDOWN || b.type == Picture::LIST || b.type == Picture::MATCH || b.type == Picture::NEWS)) {
        const Event *first = nullptr;
        for (auto &k : calendars_) {
          const Event *e = next_event(k.events, config_.tz, now);
          const Way *w = e ? way_to(*e) : nullptr;
          if (w && w->leave > now && w->leave - now <= 3600 && (!first || e->at < first->at)) first = e;
        }
        if (first) {
          bool test = b.test;
          b = event_picture(*first, config_, now, clock, way_to(*first));
          b.test = test;
        }
      }
      // Your own picture: when nothing is urgent, and at once when it has just been sent
      bool own_turn = football ? turn_.what == SHOW_PICTURE : now % 128 >= 104 && now % 128 < 104 + config_.show[SHOW_PICTURE];
      if (own_ != 0 && b.type != Picture::QR && b.type != Picture::GREETING && ((int32_t) (own_until_ - ms) > 0 || (own_turn && info_on_ && calm && !night))) {
        b = Picture{};
        b.type = Picture::OWN;
        b.leave = own_;
      }
      // Codes and the greeting must be readable at night too
      if (b.type != Picture::QR && b.type != Picture::GREETING) {
        if (!note_.empty() && (int32_t) (note_until_ - ms) > 0) {
          b = Picture{};
          b.type = Picture::NOTE;
          b.t1 = note_;
        } else {
          note_.clear();
        }
        b.light = !screen_on_ ? 0 : night ? config_.light_night : config_.light;
        // Somebody is waiting for this one, so it takes the whole screen, also at night
        int64_t up = esp_timer_get_time() / 1000;
        timer_.tick(up);
        if (timer_.state != Timer::OFF) {
          b = timer_picture(timer_, config_, up, now, clock);
          b.light = config_.light;
        }
      }
      // Is this a good moment for an update? Not when somebody follows a match, a timer or the next departure
      bool match_near = football && (event_.on || (!event_.title.empty() && event_.minutes < 60));
      for (auto &x : followed_) match_near = match_near || (now >= x.event.at && now - x.event.at < 3 * 3600);
      bool leaving = !night && next_.found && next_.leave < 5;
      quiet_ = timer_.state == Timer::OFF && !preview_ && !match_near;
      very_quiet_ = quiet_ && !leaving;
      if (update_percent_ >= 0) {
        b = message(STRINGS[config_.language].updating, std::to_string((int) update_percent_) + " %", STRINGS[config_.language].keep_power);
        b.light = std::max(30, config_.light);
      }
    }
    if (!drawn_ || !(b == picture_)) {
      if (b.type == Picture::QR && b.qr != qr_text_) {
        qr_text_ = b.qr;
        qr_->set_value(b.qr);
        qr_->generate_qr_code();
      }
      picture_ = b;
      drawn_ = true;
      film_ms_ = b.film && b.light > 0 ? (int) (millis() - b.film) : GOAL_MS;
      show();
    }
  }

  void draw_screen(display::Display &d) {
    Canvas l{d, font_, qr_};
    if (film_ms_ < GOAL_MS && picture_.goal) {
      l.top = strip_ * 60, l.end = l.top + 60;
      if (strip_ >= 3) l.end = 240;
      strip_++;
      l.fast = true;
      return goal_show(l, picture_, film_ms_);
    }
    draw(l, picture_);
  }
  // The next drawing of the goal animation, as often as the chip can manage
  void animate() {
    if (!drawn_ || film_ms_ >= GOAL_MS) return;
    film_ms_ = std::min<uint32_t>(GOAL_MS, millis() - picture_.film);
    if (film_ms_ < GOAL_MS) film_frames_++;
    else film_last_ = film_frames_, film_frames_ = 0;
    show();
  }

  // ---- for Home Assistant. The bus works the same without it ----
  struct Next {
    bool found{false}, live{false};
    int leave{0}, late{0};
    std::string line, stop, at;
  };
  // The next event in the calendars, or the one that is on now
  struct NextEvent {
    std::string title, start;
    int minutes{0};
    bool on{false};
    std::string score;  // empty when results are hidden
  };
  NextEvent next_event_info() {
    std::lock_guard<std::mutex> lock(m_);
    return event_;
  }
  Next next() {
    std::lock_guard<std::mutex> lock(m_);
    return next_;
  }
  std::string next_text() {
    std::lock_guard<std::mutex> lock(m_);
    return next_text_;
  }
  bool contact_ok() {
    std::lock_guard<std::mutex> lock(m_);
    return errors_ < 3;
  }
  // Shown on top of the departures for a while
  void show_note(const std::string &text, int seconds) {
    std::lock_guard<std::mutex> lock(m_);
    note_ = clean(text.c_str(), 120);
    note_until_ = millis() + (uint32_t) clamp(seconds, 1, 3600) * 1000;
  }
  // Up to three lines with "|" between them, shown for a few seconds every other minute. Empty or "-" = nothing
  void set_info(const std::string &text) {
    std::lock_guard<std::mutex> lock(m_);
    info_ = text == "-" || text == "unknown" || text == "unavailable" ? "" : clean(text.c_str(), 120);
  }
  void set_info_on(bool on) { info_on_ = on; }
  bool info_on() const { return info_on_; }
  // Old news is not shown when Home Assistant is away
  void seen_home_assistant() { info_seen_ms_ = millis(); }
  void set_screen(bool on) { screen_on_ = on; }
  bool screen_on() const { return screen_on_; }
  int walk(size_t i) {
    std::lock_guard<std::mutex> lock(m_);
    const Config &c = has_new_config_ ? new_config_ : config_;
    return i < c.trips.size() ? c.trips[i].walk : -1;
  }
  void set_walk(size_t i, int minutes) {
    change([&](Config &c) {
      if (i < c.trips.size() && c.trips[i].walk != minutes) c.trips[i].walk = clamp(minutes, 0, 60), refetch_ = true;
    });
  }
  bool hide() {
    std::lock_guard<std::mutex> lock(m_);
    return (has_new_config_ ? new_config_ : config_).hide;
  }
  void set_hide(bool on) {
    change([&](Config &c) { c.hide = on; });
  }
  int light(bool night) {
    std::lock_guard<std::mutex> lock(m_);
    const Config &c = has_new_config_ ? new_config_ : config_;
    return night ? c.light_night : c.light;
  }
  void set_light(bool night, int percent) {
    change([&](Config &c) { night ? c.light_night = clamp(percent, 0, 100) : c.light = clamp(percent, 10, 100); });
  }

  // ---- kitchen timer and stopwatch ----
  void start_timer(int seconds, const std::string &name) {  // 0 seconds = stopwatch
    std::lock_guard<std::mutex> lock(m_);
    timer_.start(esp_timer_get_time() / 1000, seconds, clean(name.c_str(), 24));
  }
  void stop_timer() {
    std::lock_guard<std::mutex> lock(m_);
    timer_ = Timer();
  }
  void pause_timer() {
    std::lock_guard<std::mutex> lock(m_);
    timer_.pause(esp_timer_get_time() / 1000);
  }
  void add_to_timer(int seconds) {
    std::lock_guard<std::mutex> lock(m_);
    timer_.add(esp_timer_get_time() / 1000, seconds);
  }
  Timer timer() {
    std::lock_guard<std::mutex> lock(m_);
    return timer_;
  }
  static const char *timer_state(const Timer &t) { return t.state == Timer::OFF ? "off" : t.state == Timer::DONE ? "finished" : t.paused ? "paused" : t.state == Timer::UP ? "stopwatch" : "running"; }
  std::string timer_ends() {
    Timer t = timer();
    time_t now = ::time(nullptr);
    return t.state != Timer::DOWN || t.paused || now < 1750000000 ? "" : iso_utc(now + t.seconds_left(esp_timer_get_time() / 1000));
  }

  // ---- settings page ----
  bool canHandle(AsyncWebServerRequest *r) const override {
    if (r->method() == HTTP_GET) return true;
    if (r->method() != HTTP_POST) return false;
    char buf[AsyncWebServerRequest::URL_BUF_SIZE];
    std::string u = r->url_to(buf).c_str();
    // Firmware uploads belong to ESPHome, but not when some other web page sends them
    if (u == "/update") return !same_origin(r);
    return u.rfind("/api/", 0) == 0;
  }
  void handleBody(AsyncWebServerRequest *, uint8_t *data, size_t len, size_t index, size_t) override {
    if (index == 0) body_.clear();
    if (body_.size() + len <= 8192) body_.append((const char *) data, len);
  }
  void handleRequest(AsyncWebServerRequest *r) override {
    char buf[AsyncWebServerRequest::URL_BUF_SIZE];
    std::string u = r->url_to(buf).c_str();
    if (r->method() == HTTP_POST) {
      std::string k = std::move(body_);
      body_.clear();
      if (!same_origin(r)) {
        r->send(403, "application/json", "{\"ok\":false}");
        return;
      }
      bool ok = post(u, k);
      r->send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
      return;
    }
    if (u.rfind("/api/", 0) == 0) {
      JsonDocument d;
      if (u == "/api/status") {
        std::lock_guard<std::mutex> lock(m_);
        d["ap"] = status_ap_;
        d["ssid"] = status_ssid_;
        d["ip"] = status_ip_;
        d["version"] = version_;
        d["contact"] = contact_;
        d["next"] = next_text_;
        d["message"] = message_;
        d["event"] = event_.title;
        d["picture"] = own_ != 0;
        d["key"] = !key_.empty();
        d["scores"] = (int) scores_status_;
        d["free"] = (uint32_t) heap_caps_get_free_size(MALLOC_CAP_8BIT);
        d["freeLowest"] = (uint32_t) heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT);
        d["errors"] = errors_;
        d["httpStatus"] = (int) http_status_;
        d["update"]["percent"] = (int) update_percent_;
        d["update"]["failed"] = (bool) update_failed_;
        d["update"]["possible"] = !release_base(contact_).empty();
        int64_t up = esp_timer_get_time() / 1000;
        d["timer"]["state"] = timer_state(timer_);
        d["timer"]["up"] = timer_.state == Timer::UP;
        d["timer"]["seconds"] = timer_.state == Timer::DOWN ? timer_.seconds_left(up) : timer_.state == Timer::OFF ? 0 : (int) (timer_.passed(up) / 1000);
        d["timer"]["name"] = timer_.name;
        d["film"] = (int) film_last_;
        if (!config_.hide)
          for (auto it = goal_log_.rbegin(); it != goal_log_.rend(); ++it) {
            JsonObject x = d["goals"].add<JsonObject>();
            std::string home, away;
            x["at"] = clock_text(it->seen, config_.clock12);
            x["match"] = it->event.title;
            x["score"] = it->score.text();
            x["who"] = teams(it->event.title, home, away) ? it->side > 0 ? home : away : "";
            x["shown"] = it->shown;
            x["film"] = it->film;
          }
        // What the service says about the other matches, to find out why one of them isn't on the screen
        time_t at = ::time(nullptr);
        if (!config_.hide)
          for (auto &x : league_) {
            if (x.at > at || at - x.at > 6 * 3600) continue;
            static const char *const STATES[] = {"before", "play", "break", "done", "off"};
            d["league"].add(x.home_name + " - " + x.away_name + ": " + STATES[x.state] + " " + x.text());
          }
        JsonArray n = d["news"].to<JsonArray>();
        for (auto &f : feeds_) {
          JsonObject x = n.add<JsonObject>();
          x["url"] = f.url;
          x["ok"] = f.ok;
          x["source"] = f.source;
          x["seen"] = f.seen;
          JsonArray k = x["titles"].to<JsonArray>();
          for (auto &q : f.titles) k.add(q);
        }
        JsonArray a = d["calendars"].to<JsonArray>();
        time_t now = clock_now();
        for (auto &k : calendars_) {
          JsonObject x = a.add<JsonObject>();
          x["url"] = k.from.url;
          x["ok"] = k.ok;
          if (const Event *e = next_event(k.events, config_.tz, now)) {
            Picture b = event_picture(*e, config_, now, [this](time_t t) { return clock_text(t, config_.clock12); }, way_to(*e));
            std::replace(b.t1.begin(), b.t1.end(), '\n', ' ');
            x["next"] = b.t1 + ", " + b.t2;
            if (!b.t3.empty()) x["way"] = b.t3 + (b.t4.empty() ? "" : ", " + b.t4);
            for (auto &w : ways_)
              if (k.from.way && w.at == e->at && w.place == e->place) x["place"] = w.spot.known();
          } else if (config_.mode == FOOTBALL) {
            auto all = matches({&k.events}, config_.tz, now);
            if (!all.empty()) {
              std::string title = event_title(all[0].event->title);
              std::replace(title.begin(), title.end(), '\n', ' ');
              x["next"] = title + ", " + short_date(local_day(config_.tz, all[0].event->at), config_) + (all[0].event->all_day ? "" : " " + clock_text(all[0].event->at, config_.clock12));
            }
          }
        }
      } else if (u == "/api/config") {
        std::lock_guard<std::mutex> lock(m_);
        write_config(has_new_config_ ? new_config_ : config_, d.to<JsonObject>());
      } else if (u == "/api/networks") {
        JsonArray a = d.to<JsonArray>();
        wifi::ScanResultsLock lock(wifi::global_wifi_component);
        const auto &all = wifi::global_wifi_component->get_scan_result();
        for (const auto &s : all) {
          bool locked = false;
          if (!wifi::should_show_scan_entry(all, s, locked)) continue;
          JsonObject x = a.add<JsonObject>();
          x["ssid"] = s.get_ssid().str();
          x["rssi"] = s.get_rssi();
          x["locked"] = locked;
        }
      } else if (u.rfind("/api/picture/", 0) == 0) {  // the picture in the same parts as it was sent, for the setup file
        int part = atoi(u.c_str() + 13);
        std::string data = own_ == 0 || part < 0 || part > OWN_PARTS ? "" : read_nvs(part < OWN_PARTS ? ("own_" + std::to_string(part)).c_str() : "own_c");
        d["data"] = base64_write(data);
      } else {
        r->send(404);
        return;
      }
      std::string s;
      serializeJson(d, s);
      auto *answer = r->beginResponse(200, "application/json", s);
      answer->addHeader("Cache-Control", "no-store");
      r->send(answer);
      return;
    }
    if (u == "/favicon.ico") {
      r->send(404);
      return;
    }
    // Everything else gives the page. That makes phones open it by themselves when they join the "TinyBus" network.
    auto *answer = r->beginResponse(200, "text/html; charset=utf-8", PAGE_GZ, sizeof(PAGE_GZ));
    answer->addHeader("Content-Encoding", "gzip");
    answer->addHeader("Cache-Control", "no-store");
    answer->addHeader("X-Frame-Options", "DENY");
    r->send(answer);
  }

 protected:
  template<class F> void change(F f) {
    std::lock_guard<std::mutex> lock(m_);
    if (!has_new_config_) new_config_ = config_;
    f(new_config_);
    has_new_config_ = true;
  }
  // Browsers always say which page a POST comes from. Programs such as curl don't, and are let through.
  static bool same_origin(AsyncWebServerRequest *r) {
    auto origin = r->get_header("Origin");
    if (!origin.has_value()) return true;
    auto host = r->get_header("Host");
    return host.has_value() && *origin == "http://" + *host;
  }
  bool post(const std::string &u, const std::string &k) {
    if (u == "/api/config") {
      // A settings page that was open during an update knows other settings than this version, and would delete the new ones
      JsonDocument page, only;
      only["page"] = true;
      if (deserializeJson(page, k, DeserializationOption::Filter(only)) || strcmp(version_, page["page"] | "") != 0) return false;
      Config o;
      if (!read_config(k, o)) return false;
      std::lock_guard<std::mutex> lock(m_);
      new_config_ = std::move(o);
      has_new_config_ = true;
      refetch_ = true;
      return true;
    }
    JsonDocument d;
    if (deserializeJson(d, k)) return false;
    if (u == "/api/wifi") {
      std::string s = d["ssid"] | "", p = d["password"] | "";
      if (s.empty() || s.size() > 32 || p.size() > 64) return false;
      std::lock_guard<std::mutex> lock(m_);
      new_ssid_ = s;
      new_password_ = p;
      new_wifi_ms_ = millis();
      return true;
    }
    if (u == "/api/timer") {
      std::string what = d["do"] | "";
      int seconds = d["seconds"] | 0;
      if (what == "start" && seconds > 0 && seconds < 24 * 3600) start_timer(seconds, d["name"] | "");
      else if (what == "stopwatch") start_timer(0, d["name"] | "");
      else if (what == "add" && std::abs(seconds) < 24 * 3600) add_to_timer(seconds);
      else if (what == "pause") pause_timer();
      else if (what == "stop") stop_timer();
      else return false;
      return true;
    }
    if (u == "/api/goal") {  // show what a goal looks like
      std::lock_guard<std::mutex> lock(m_);
      if (config_.mode != FOOTBALL || config_.hide || calendars_.empty()) return false;
      goal_test_ = true;
      return true;
    }
    if (u == "/api/update") {  // the newest version of the chosen kind, now, also when that is an older one
      if (!d["beta"].is<bool>() || release_base(contact_).empty()) return false;
      std::lock_guard<std::mutex> lock(m_);
      update_beta_ = d["beta"];
      update_wanted_ = true;
      update_failed_ = false;
      if (task_) xTaskNotifyGive(task_);
      return true;
    }
    if (u == "/api/preview") {  // pretend that it's another time for three minutes, with real departures for that time
      if (!d["minutes"].is<int>()) return false;
      std::lock_guard<std::mutex> lock(m_);
      wanted_shift_ = clamp(d["minutes"] | 0, 0, 14 * 24 * 60) * 60;
      preview_until_ = millis() + 180000;
      preview_ = wanted_shift_ != 0;
      return true;
    }
    // The picture comes in fifteen parts and then the colours. Without the colours there is no picture
    if (u == "/api/picture") {
      int part = d["part"] | -1;
      std::string data;
      if (d["remove"] | false) {
        own_ = 0;
        forget_nvs("own_c");
        for (int i = 0; i < OWN_PARTS; i++) forget_nvs(("own_" + std::to_string(i)).c_str());
        return true;
      }
      if (part < 0 || part > OWN_PARTS || !base64_read(d["data"] | "", data) || data.size() != (part < OWN_PARTS ? OWN_PART : OWN_COLOURS)) return false;
      if (part < OWN_PARTS) {
        own_ = 0;
        if (part == 0) forget_nvs("own_c");
        return write_nvs(("own_" + std::to_string(part)).c_str(), data);
      }
      if (!write_nvs("own_c", data)) return false;
      own_ = 1 + (int) (esp_random() >> 8);  // another number, so that the screen is drawn again
      own_until_ = millis() + 8000;
      return true;
    }
    if (u == "/api/key") {  // the key is written here, and never sent back
      std::string k = d["key"] | "";
      if (!k.empty() && !safe_key(k)) return false;
      if (k.empty()) forget_nvs("fd_key");
      else if (!write_nvs("fd_key", k)) return false;
      {
        std::lock_guard<std::mutex> lock(m_);
        key_ = k;
        tables_.clear();
      }
      scores_status_ = 0;
      scores_again_ = true;
      if (task_) xTaskNotifyGive(task_);
      return true;
    }
    if (u == "/api/forget") {
      std::string h = d["what"] | "";
      if (h != "wifi" && h != "all") return false;
      std::lock_guard<std::mutex> lock(m_);
      forget_ = h == "all" ? 2 : 1;
      forget_ms_ = millis();
      return true;
    }
    return false;
  }
  static void use_time_zone(const TimeZone &z) {
    esphome::time::ParsedTimezone p{};
    p.std_offset_seconds = -z.std * 60;  // POSIX counts west as positive
    p.dst_offset_seconds = -z.dst * 60;
    auto rule = [](const int *r) {
      esphome::time::DSTRule d{};
      d.type = esphome::time::DSTRuleType::MONTH_WEEK_DAY;
      d.month = r[0]; d.week = r[1]; d.day_of_week = r[2]; d.time_seconds = r[3];
      return d;
    };
    if (z.std != z.dst) {
      p.dst_start = rule(z.start);
      p.dst_end = rule(z.end);
    }
    esphome::time::set_global_tz(p);
  }
  static std::string clock_text(time_t t, bool clock12) {
    ESPTime l = ESPTime::from_epoch_local(t);
    char b[8];
    if (clock12) snprintf(b, sizeof(b), "%d:%02d", (l.hour + 11) % 12 + 1, l.minute % 60);
    else snprintf(b, sizeof(b), "%02d:%02d", l.hour % 24, l.minute % 60);
    return b;
  }
  static std::string ip() {
    char b[network::IP_ADDRESS_BUFFER_SIZE];
    for (auto &a : wifi::global_wifi_component->wifi_sta_ip_addresses())
      if (a.is_set() && a.is_ip4()) return a.str_to(b);
    return "";
  }
  // These need m_
  uint8_t mask_now() const {
    uint8_t m = 0;
    for (size_t i = 0; i < config_.trips.size(); i++)
      if (trip_shown(config_.trips[i], minute_, weekday_)) m |= 1 << i;
    return m;
  }
  void forget_boards() {
    fetched_ = 0;
    boards_.clear();
    edition_++;
    errors_ = 0;
  }
  static Picture message(const char *a, const std::string &b = "", const char *c = "") {
    Picture x;
    x.t1 = a; x.t2 = b; x.t3 = c;
    return x;
  }
  Picture wifi_code(const char *title) const {
    Picture b;
    b.type = Picture::QR;
    b.t1 = title;
    b.qr = std::string("WIFI:T:WPA;S:") + AP_NAME + ";P:" + code_ + ";;";
    b.t2 = std::string(STRINGS[config_.language].network) + AP_NAME;
    b.t3 = code_;
    return b;
  }
  template<class Clock> Picture pick_picture(uint32_t ms, bool online, bool portal, const std::string &ssid, bool clock_ok, uint8_t mask, bool fresh, const Choice &v, time_t now, Clock clock, const std::vector<Match> &games) {
    const Strings &S = STRINGS[config_.language];
    bool football = config_.mode == FOOTBALL;
    bool arrival = false;
    for (size_t i = 0; i < config_.trips.size(); i++)
      if ((mask >> i & 1) && !config_.trips[i].to_id.empty()) arrival = true;
    if (ms - started_ < 5000 && !config_.greeting.empty()) {
      Picture b;
      b.type = Picture::GREETING;
      b.t1 = config_.greeting;
      return b;
    }
    if (!online) {
      if (football && clock_ok && has_been_online_ && !games.empty()) return game_picture(games, now, clock);
      if (fresh && v.found && has_been_online_) return countdown_picture(v, arrival, config_, clock, next_marked(boards_, now, v.a.at));
      if (ssid.empty()) return wifi_code(S.join_wifi);
      if (portal) return wifi_code(S.no_wifi);
      return message(S.joining, ssid);
    }
    bool missing = config_.trips.empty() && (!football || config_.calendars.empty());
    if (!status_ip_.empty() && (missing || (ms - online_ms_ < 15000 && !address_shown_))) {
      Picture b;
      b.type = Picture::QR;
      b.t1 = missing ? (football ? S.add_calendar : S.pick_stop) : S.settings;
      b.qr = "http://" + status_ip_ + "/";
      b.t2 = status_ip_;
      b.t3 = S.on_phone;
      return b;
    }
    if (!missing) address_shown_ = true;  // only once after power-up
    if (!clock_ok) return message(S.clock);
    if (football && !config_.calendars.empty()) {
      // A stop is optional here. When there is one, the bus gets its turn, but not in the last hour before a match
      bool close = !games.empty() && !games[0].event->all_day && games[0].event->at > now && games[0].event->at - now <= 3600;
      Picture b = game_picture(games, now, clock, fresh && v.found && !close);
      return turn_.what == SHOW_BUS ? countdown_picture(v, arrival, config_, clock, next_marked(boards_, now, v.a.at)) : b;
    }
    if (mask == 0) return message(S.no_trips, S.shown_now);
    if (!fresh) return errors_ >= 3 ? message(S.no_contact, S.timetable, S.retrying) : message(S.fetching);
    return countdown_picture(v, arrival, config_, clock, v.found ? next_marked(boards_, now, v.a.at) : 0);
  }

  std::vector<Match> all_matches(time_t now) const {
    std::vector<const std::vector<Event> *> all;
    for (auto &k : calendars_) all.push_back(&k.events);
    return matches(all, config_.tz, now);
  }
  template<class Clock> Picture game_picture(const std::vector<Match> &games, time_t now, Clock clock, bool bus = false) {
    const Strings &S = STRINGS[config_.language];
    if (games.empty()) {
      if (calendars_.empty()) return message(S.getting_matches);
      for (auto &k : calendars_)
        if (k.ok) return message(S.no_matches, S.in_calendar);
      return message(S.no_contact, S.from_calendar, S.retrying);
    }
    const Match &m = *headline(games, now);
    const Followed *f = nullptr, *last = nullptr;
    for (auto &x : followed_) {
      if (x.same(*m.event)) f = &x;
      if (x.playing() && x.calendar == 0 && x.open(now) && !on_now(*m.event, now)) f = &x;  // extra time for the main club
      if (x.score.state == Score::DONE && x.score.known() && result_fresh(x.event, config_.tz, now) && (!last || x.calendar < last->calendar || (x.calendar == last->calendar && x.event.at > last->event.at))) last = &x;
    }
    const Event &e = f ? f->event : *m.event;
    bool show = !config_.hide && f && f->score.known();
    Picture b = match_picture(e, config_, now, clock, show ? &f->score : nullptr);
    std::vector<Club> clubs;
    for (size_t i = 0; i < calendars_.size(); i++) clubs.push_back({calendar_club(games, i, calendars_[i].from.url), i == 0});
    // Goals first, one after the other. A goal that had to wait too long is old news
    if (config_.hide) goals_.clear();
    if (goal_test_ && goals_.empty()) {
      Goal g;
      std::string home, away;
      g.event = *m.event, g.score.h = 1, g.score.a = 0, g.side = 1, g.followed = g.test = true, g.ms = millis();
      if (!clubs.empty() && teams(g.event.title, home, away) && same_club(clubs[0].name, away) > same_club(clubs[0].name, home)) std::swap(g.score.h, g.score.a), g.side = -1;
      goals_.push_back(g);
      g.event.title = "Leeds - Everton", g.score.h = 2, g.score.a = 1, g.side = 1, g.followed = false;
      goals_.push_back(g);
    }
    goal_test_ = false;
    while (!goals_.empty()) {
      const Goal &g = goals_.front();
      if (goal_until_ == 0 && millis() - g.ms < 180000) goal_until_ = std::max<uint32_t>(1, millis() + goal_time(g));
      if (goal_until_ != 0 && (int32_t) (goal_until_ - millis()) > 0) {
        std::string home, away, own = g.followed && g.calendar < clubs.size() ? clubs[g.calendar].name : "";
        bool ours = !own.empty() && teams(g.event.title, home, away) && same_club(own, g.side > 0 ? home : away) > same_club(own, g.side > 0 ? away : home);
        turn_ = Turn();
        if (screen_on_)
          for (auto &x : goal_log_)
            if (x.ms == g.ms && x.event.title == g.event.title) x.shown = true, x.film = std::max(x.film, film_frames_);
        // The animation first, for every team, and then the picture stays. It is lit all the time, so nothing blinks
        Picture p = goal_picture(g.event, config_, g.score, g.side, ours || (g.test && g.followed), true);
        uint32_t start = goal_until_ - goal_time(g);
        p.film = std::max<uint32_t>(1, start + (millis() - start) / GOAL_ROUND * GOAL_ROUND);
        return p;
      }
      goals_.erase(goals_.begin());
      goal_until_ = 0;
    }
    if (b.leave > 0) return b;
    // While the match is played there is nothing else, only a look now and then at your other teams that play at the same time
    if (config_.match_only && phase_of(e, f ? &f->score : nullptr, now) == Phase::PLAY) {
      turn_ = Turn();
      std::vector<const Followed *> others;
      if (!config_.hide)
        for (auto &x : followed_)
          if (&x != f && x.playing() && x.score.known() && x.open(now)) others.push_back(&x);
      if (others.empty() || now % 40 < 32) return b;
      auto &x = *others[(size_t) (now / 40) % others.size()];
      return match_picture(x.event, config_, now, clock, &x.score);
    }
    std::vector<TablePage> pages;
    if (!config_.hide)
      for (size_t i = 0; i < tables_.size(); i++)
        if (!table_over(tables_[i].league, tables_[i].rows))
          for (auto &p : table_pages(i, tables_[i].rows, clubs)) pages.push_back(p);
    // Without a key: the result from the calendar, a little later
    Followed old;
    std::vector<const std::vector<Event> *> all;
    for (auto &k : calendars_) all.push_back(&k.events);
    if (!last && calendar_result(all, config_.tz, now, old)) last = &old;
    bool have[SHOWS]{};
    have[SHOW_FIXTURES] = games.size() > 1;
    std::vector<Picture> league;
    if (!config_.hide) league = league_pages(league_, config_, now);
    have[SHOW_LEAGUE] = !league.empty();
    have[SHOW_TABLE] = !pages.empty();
    have[SHOW_RESULT] = last && !config_.hide && last != f;
    have[SHOW_PICTURE] = own_ != 0 && info_on_;
    have[SHOW_NEWS] = !news_.empty() && !config_.hide && info_on_;  // a headline can give the score away
    have[SHOW_BUS] = bus;
    // Your main club has won: the result is the big picture for a while, and the next match takes its place among the others
    bool win = have[SHOW_RESULT] && config_.show[SHOW_RESULT] > 0 && last->calendar == 0 && !clubs.empty() && !on_now(e, now) && win_now(*last, clubs[0].name, now);
    turn_ = turn_of(config_, have, now, news_seconds(news_));
    size_t turn = turn_.round;
    // Other matches that matter for the table take every other turn as the big picture
    if (turn_.what == SHOW_MAIN && (turn_.slot + turn) % 2 == 0 && !config_.hide && config_.show[SHOW_LEAGUE] > 0 && config_.rivals > 0 && !clubs.empty() && !on_now(e, now)) {
      bool quiet = true;
      for (auto &g : games) quiet = quiet && !(g.calendar == 0 && !g.event->all_day && local_day(config_.tz, g.event->at) == local_day(config_.tz, now));
      for (auto &x : followed_) quiet = quiet && !(x.calendar == 0 && local_day(config_.tz, x.event.at) == local_day(config_.tz, now));
      std::vector<std::pair<const LeagueTable *, Rival>> rivals;
      for (auto &x : tables_)
        if (!table_over(x.league, x.rows))
          for (auto &r : rival_matches(league_, x.league, x.rows, clubs[0].name, config_.rivals, quiet, now, x.places)) rivals.push_back({&x, r});
      if (!rivals.empty()) {
        auto &r = rivals[(turn_.slot + turn) / 2 % rivals.size()];
        return rival_picture(r.second, r.first->rows, clubs[0].name, config_, now, clock);
      }
    }
    if (turn_.what == SHOW_NEWS) return news_picture(news_[turn % news_.size()].title, news_[turn % news_.size()].source);
    if (turn_.what == SHOW_LEAGUE) return league[turn % league.size()];
    if (win ? turn_.what == SHOW_MAIN : turn_.what == SHOW_RESULT) return result_picture(last->event, last->score, config_, win, scorers(last->event, all), last->calendar < clubs.size() ? clubs[last->calendar].name : "");
    if (turn_.what == SHOW_TABLE) {
      auto &p = pages[turn % pages.size()];
      return table_picture(tables_[p.table].rows, table_clubs(clubs, tables_[p.table].rows), p.around, config_, league_name(tables_[p.table].league));
    }
    if (turn_.what == SHOW_FIXTURES) {
      std::vector<Followed> today;
      for (auto &x : followed_)
        if (local_day(config_.tz, x.event.at) == local_day(config_.tz, now)) today.push_back(x);
      std::vector<Match> main, others;
      std::vector<bool> had(calendars_.size());
      for (auto &g : games) {
        bool known = false;
        for (auto &x : today) known = known || x.same(*g.event);
        if (!known && !g.event->all_day && local_day(config_.tz, g.event->at) == local_day(config_.tz, now)) today.push_back({*g.event, g.calendar, {}});
        if (g.calendar == 0) main.push_back(g);
        else if (!had[g.calendar]) had[g.calendar] = true, others.push_back(g);  // the next one for each of the other clubs
      }
      if (today.size() > 1 && turn % 2 == 0) return today_picture(today, config_, clock);
      size_t page = today.size() > 1 ? turn / 2 : turn;
      if (!others.empty() && (main.empty() || page % 2 == 1)) return fixtures_picture(main.empty() ? games : others, config_, clock);
      if (main.size() > 1) return fixtures_picture(main, config_, clock, clubs[0].name);
      return fixtures_picture(games, config_, clock);
    }
    return b;
  }

  void do_pending() {
    std::string ssid, password, text;
    int forget = 0;
    bool save = false;
    TimeZone zone;
    {
      std::lock_guard<std::mutex> lock(m_);
      uint32_t ms = millis();
      if (has_new_config_) {
        config_ = std::move(new_config_);
        has_new_config_ = false;
        save = true;
        text = config_json(config_);
        zone = config_.tz;
        if (refetch_) forget_boards();
        refetch_ = false;
      }
      if (!new_ssid_.empty() && ms - new_wifi_ms_ > 1500) {  // let the answer reach the phone first
        ssid.swap(new_ssid_);
        password.swap(new_password_);
      }
      if (forget_ && ms - forget_ms_ > 1500) forget = forget_;
    }
    if (save) {
      use_time_zone(zone);
      write_nvs("config", text);
      if (task_) xTaskNotifyGive(task_);
    }
    if (!ssid.empty()) wifi::global_wifi_component->save_wifi_sta(ssid.c_str(), password.c_str());
    if (restart_) App.safe_reboot();
    if (forget) {
      // ESPHome keeps wifi in its own area, the trips are in ours
      erase_nvs("esphome");
      if (forget == 2) erase_nvs("tinybus");
      esp_restart();
    }
  }

  // ---- storage ----
  static std::string read_nvs(const char *name) { return tinybus::read_nvs(name); }
  static bool write_nvs(const char *name, const std::string &s) {
    nvs_handle_t h;
    if (nvs_open("tinybus", NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = nvs_set_blob(h, name, s.data(), s.size()) == ESP_OK && nvs_commit(h) == ESP_OK;
    if (!ok) ESP_LOGE(TAG, "Could not save %s", name);
    nvs_close(h);
    return ok;
  }
  static void forget_nvs(const char *name) {
    nvs_handle_t h;
    if (nvs_open("tinybus", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_erase_key(h, name);
    nvs_commit(h);
    nvs_close(h);
  }
  static void erase_nvs(const char *area) {
    nvs_handle_t h;
    if (nvs_open(area, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_erase_all(h);
    nvs_commit(h);
    nvs_close(h);
  }

  // ---- fetching, in a task of its own so that the screen never stops ----
  time_t clock_now() const { return ::time(nullptr) + shift_; }
  // Runs one request and hands the answer over piece by piece. sink returns false when it has enough.
  template<class Sink> bool request(esp_http_client_handle_t c, const std::string &send, Sink sink) {
    http_status_ = 0;
    if (esp_http_client_open(c, send.size()) != ESP_OK) return false;
    bool ok = (send.empty() || esp_http_client_write(c, send.data(), send.size()) == (int) send.size()) && esp_http_client_fetch_headers(c) >= 0;
    http_status_ = esp_http_client_get_status_code(c);
    ok = ok && http_status_ == 200;
    bool enough = false;
    char buf[512];
    while (ok && !enough) {
      int n = esp_http_client_read(c, buf, sizeof(buf));
      if (n < 0) ok = false;
      if (n <= 0) break;
      enough = !sink(buf, (size_t) n);
    }
    ok = ok && (enough || esp_http_client_is_complete_data_received(c));
    esp_http_client_close(c);
    return ok;
  }
  bool entur(esp_http_client_handle_t c, const std::string &query, std::string &answer) {
    answer.clear();
    bool fits = true;
    bool ok = request(c, query, [&](const char *p, size_t n) {
      fits = answer.size() + n <= 16384;
      if (fits) answer.append(p, n);
      return fits;
    });
    return ok && fits;
  }
  bool transitous(esp_http_client_handle_t c, const Trip &r, int count, time_t start, std::vector<Departure> &out, int &seen) {
    const std::string &id = r.platform.empty() ? r.from_id : r.platform;
    bool lost = std::find(lost_ids_.begin(), lost_ids_.end(), id) != lost_ids_.end();
    std::string url = "https://api.transitous.org" + transitous_path(r, count, start, lost && stop_position(r).known());
    esp_http_client_set_url(c, url.c_str());
    StopTimesReader reader(r);
    bool ok = request(c, "", [&](const char *p, size_t n) { return reader.feed(p, n); }) && reader.ok();
    // Ask by place alone from the next time on, so that a dead id isn't sent again and again
    if (http_status_ == 404 && !lost && stop_position(r).known() && lost_ids_.size() < 16) lost_ids_.push_back(id);
    seen = reader.seen();
    out = std::move(reader.out);
    return ok;
  }
  bool fetch() {
    std::vector<Trip> trips;
    uint8_t mask;
    uint32_t edition;
    int minute, shift, source;
    Config some;  // only what's needed for lists and marking
    std::vector<Evening> evenings;
    {
      std::lock_guard<std::mutex> lock(m_);
      mask = mask_now();
      edition = edition_;
      minute = minute_;
      shift = shift_;
      source = config_.source;
      some.list = config_.list;
      some.mark = config_.mark;
      some.mark_name = config_.mark_name;
      for (size_t i = 0; i < config_.trips.size(); i++)
        if (mask >> i & 1) trips.push_back(config_.trips[i]);
    }
    if (trips.empty()) return true;
    time_t start = clock_now(), asked = shift ? start : 0;
    // The rest of the evening is asked for rarely, and only from the afternoon on
    bool evening = source == ENTUR && some.list != 0 && (minute >= 16 * 60 || minute < 4 * 60);
    bool new_evening = evening && !(evening_edition_ == edition && evening_mask_ == mask && start - evening_fetched_ < 1200 && evenings_.size() == trips.size());
    if (evening && !new_evening) evenings = evenings_;
    std::string agent = std::string("TinyBus/") + version_ + " (" + contact_ + ")";
    esp_http_client_config_t cfg = {};
    cfg.url = source == ENTUR ? "https://api.entur.io/journey-planner/v3/graphql" : "https://api.transitous.org/";
    cfg.method = source == ENTUR ? HTTP_METHOD_POST : HTTP_METHOD_GET;
    cfg.user_agent = agent.c_str();
    cfg.timeout_ms = 15000;
    cfg.buffer_size = 1536;
    cfg.buffer_size_tx = 1536;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == nullptr) return false;
    if (source == ENTUR) {
      esp_http_client_set_header(c, "Content-Type", "application/json");
      esp_http_client_set_header(c, "ET-Client-Name", "tinybus-diy");
    }
    std::vector<Board> boards;
    std::string answer;
    bool ok = true;
    for (auto &r : trips) {
      Board l;
      l.walk = r.walk;
      if (source == TRANSITOUS) {
        bool filtered = !r.lines.empty() || !r.towards.empty();
        time_t from = start + r.walk * 60;  // earlier ones can't be reached anyway
        int seen = 0, count = filtered ? 50 : 10;
        ok = transitous(c, r, count, from, l.departures, seen);
        // Busy stop where our line is rare: look further, once
        if (ok && filtered && seen >= count && nothing_reachable(l, clock_now())) ok = transitous(c, r, 200, from, l.departures, seen);
      } else {
        // Look three hours ahead first, and a whole day only when that is empty
        ok = entur(c, entur_query(r, 180, asked), answer) && entur_read(answer, r, l.departures);
        if (ok && nothing_reachable(l, clock_now())) {
          l.departures.clear();
          ok = entur(c, entur_query(r, 1440, asked), answer) && entur_read(answer, r, l.departures);
        }
      }
      if (!ok) break;
      if (evening && !new_evening) l.evening = evenings[boards.size()];
      if (new_evening) {
        // An extra: if this fails, the departures are shown all the same
        int left = (5 * 60 - minute + 1440) % 1440;
        if (r.to_id.empty() && entur(c, entur_evening_query(r, left, asked), answer)) entur_read_evening(answer, some, start + left * 60, l.evening);
        evenings.push_back(l.evening);
      }
      mark_board(l, some);
      boards.push_back(std::move(l));
    }
    esp_http_client_cleanup(c);
    if (ok && new_evening) {
      evenings_ = evenings;
      evening_fetched_ = start;
      evening_edition_ = edition;
      evening_mask_ = mask;
    }
    std::lock_guard<std::mutex> lock(m_);
    if (!ok) {
      errors_++;
      ESP_LOGW(TAG, "No usable answer from the timetable service (try %d, HTTP %d)", errors_, (int) http_status_);
      return false;
    }
    if (edition != edition_) return true;  // the settings changed meanwhile, will be fetched again
    boards_ = std::move(boards);
    mask_fetched_ = mask;
    fetched_ = clock_now();
    empty_ = !choose(boards_, fetched_).found;
    errors_ = 0;
    return true;
  }
  // ---- calendars: every six hours, and right after they are changed ----
  struct CalendarState {
    Calendar from;
    std::vector<Event> events;
    bool ok{false};
  };
  bool read_calendar(const Calendar &from, const TimeZone &zone, std::vector<Event> &out) {
    std::string agent = std::string("TinyBus/") + version_ + " (" + contact_ + ")";
    esp_http_client_config_t cfg = {};
    cfg.url = from.url.c_str();
    cfg.user_agent = agent.c_str();
    cfg.timeout_ms = 15000;
    cfg.buffer_size = 1536;
    cfg.buffer_size_tx = 2048;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == nullptr) return false;
    esp_http_client_set_header(c, "Accept", "text/calendar, */*;q=0.5");
    CalendarReader reader(from.filter, zone, ::time(nullptr), EVENT_ON);
    size_t total = 0;
    bool ok = false;
    for (int jump = 0; jump < 5; jump++) {
      ok = request(c, "", [&](const char *p, size_t n) {
        total += n;
        return total < 3000000 && reader.feed(p, n);
      });
      int s = http_status_;
      if (s != 301 && s != 302 && s != 303 && s != 307 && s != 308) break;
      if (esp_http_client_set_redirection(c) != ESP_OK) break;
    }
    ok = ok && reader.finish();
    ESP_LOGI(TAG, "Calendar: HTTP %d, %u bytes, %u events", (int) http_status_, (unsigned) total, (unsigned) reader.out.size());
    esp_http_client_cleanup(c);
    if (ok) out = std::move(reader.out);
    return ok;
  }
  void fetch_calendars() {
    std::vector<Calendar> want;
    TimeZone zone;
    {
      std::lock_guard<std::mutex> lock(m_);
      want = config_.calendars;
      zone = config_.tz;
      if (want.empty()) {
        calendars_.clear();
        calendars_asked_.clear();
        return;
      }
    }
    uint32_t ms = millis();
    bool changed = want != calendars_asked_;
    if (!changed && (int32_t) (ms - calendars_next_) < 0) return;
    calendars_asked_ = want;
    bool all = true;
    std::vector<CalendarState> fresh;
    for (auto &k : want) {
      CalendarState s;
      s.from = k;
      s.ok = read_calendar(k, zone, s.events);
      if (!s.ok) {
        all = false;
        std::lock_guard<std::mutex> lock(m_);
        for (auto &old : calendars_)  // yesterday's fixtures are better than nothing
          if (old.from == k) s.events = old.events;
      }
      fresh.push_back(std::move(s));
    }
    time_t now = ::time(nullptr);
    if (std::any_of(fresh.begin(), fresh.end(), [&](const CalendarState &s) { return scorers_missing(s.events, zone, now); })) all = false;
    calendars_next_ = millis() + (all ? 6 * 3600 + esp_random() % 1200 : 3600 + esp_random() % 300) * 1000;
    std::lock_guard<std::mutex> lock(m_);
    calendars_ = std::move(fresh);
  }
  // ---- news: twice an hour, and right after it is changed ----
  void read_news(NewsFeed &f, const std::vector<std::string> &clubs, const std::string &words) {
    std::string agent = std::string("TinyBus/") + version_ + " (" + contact_ + ")";
    esp_http_client_config_t cfg = {};
    cfg.url = f.url.c_str();
    cfg.user_agent = agent.c_str();
    cfg.timeout_ms = 15000;
    cfg.buffer_size = 1536;
    cfg.buffer_size_tx = 2048;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    NewsReader reader;
    reader.clubs = clubs;
    reader.words = words;
    size_t total = 0;
    bool ok = false;
    if (c != nullptr) {
      esp_http_client_set_header(c, "Accept", "application/rss+xml, application/atom+xml, application/xml;q=0.9, */*;q=0.5");
      for (int jump = 0; jump < 5; jump++) {
        ok = request(c, "", [&](const char *p, size_t n) {
          total += n;
          return total < 1000000 && reader.feed(p, n);
        });
        int s = http_status_;
        if (s != 301 && s != 302 && s != 303 && s != 307 && s != 308) break;
        if (esp_http_client_set_redirection(c) != ESP_OK) break;
      }
      esp_http_client_cleanup(c);
    }
    ok = ok && reader.ok();
    ESP_LOGI(TAG, "News: HTTP %d, %u bytes, %u headlines", (int) http_status_, (unsigned) total, (unsigned) reader.out.size());
    f.ok = ok;
    f.seen = reader.seen;
    if (!ok) return;  // the old headlines are kept
    f.titles = std::move(reader.out);
    f.source = reader.source;
  }
  void fetch_news() {
    std::vector<std::string> want, clubs;
    std::vector<NewsFeed> feeds;
    std::string words;
    {
      std::lock_guard<std::mutex> lock(m_);
      want = config_.news;
      for (auto &u : want) {
        NewsFeed f;
        f.url = u;
        for (auto &old : feeds_)
          if (old.url == u) f = old;
        feeds.push_back(f);
      }
      words = config_.news_words;
      if (config_.mode == FOOTBALL && words.empty() && !want.empty()) {
        time_t now = ::time(nullptr);
        auto games = all_matches(now);
        for (size_t i = 0; i < calendars_.size(); i++) {
          std::string c = calendar_club(games, i, calendars_[i].from.url);
          if (!c.empty()) clubs.push_back(c);
        }
      }
      if (want.empty()) {
        feeds_.clear();
        news_.clear();
      }
    }
    std::vector<std::string> asked = want;  // other clubs or words need another look at the feeds
    asked.push_back(words);
    asked.insert(asked.end(), clubs.begin(), clubs.end());
    bool changed = asked != news_asked_, all = true;
    news_asked_ = asked;
    if (want.empty() || (!changed && (int32_t) (millis() - news_next_) < 0)) return;
    for (auto &f : feeds) read_news(f, clubs, words), all = all && f.ok;
    news_next_ = millis() + ((all ? 1800 : 3600) + esp_random() % 300) * 1000;
    auto round = news_round(feeds);
    std::lock_guard<std::mutex> lock(m_);
    feeds_ = std::move(feeds);
    news_ = std::move(round);
  }
  // ---- the way to the events: Entur only, for calendars where it's chosen ----
  struct WayState {
    time_t at{0};
    std::string place, from;
    int early{0}, walk{0};
    Position spot;
    Way way;
    uint32_t next_ms{0};
  };
  const Way *way_to(const Event &e) const {
    for (auto &w : ways_)
      if (w.at == e.at && w.place == e.place && w.way.leave) return &w.way;
    return nullptr;
  }
  bool ask(const std::string &url, const std::string &query, std::string &answer) {
    std::string agent = std::string("TinyBus/") + version_ + " (" + contact_ + ")";
    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.method = query.empty() ? HTTP_METHOD_GET : HTTP_METHOD_POST;
    cfg.user_agent = agent.c_str();
    cfg.timeout_ms = 15000;
    cfg.buffer_size = 1536;
    cfg.buffer_size_tx = 1536;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == nullptr) return false;
    if (!query.empty()) esp_http_client_set_header(c, "Content-Type", "application/json");
    esp_http_client_set_header(c, "ET-Client-Name", "tinybus-diy");
    bool ok = entur(c, query, answer);
    esp_http_client_cleanup(c);
    return ok;
  }
  bool find_way(WayState &w, const TimeZone &zone) {
    static const char *const PLANNER = "https://api.entur.io/journey-planner/v3/graphql";
    std::string answer;
    if (own_stop_id_ != w.from) {
      if (!ask(PLANNER, stop_query(w.from), answer)) return false;
      own_stop_ = stop_read(answer);
      if (!own_stop_.known()) return false;
      own_stop_id_ = w.from;
    }
    if (!w.spot.known()) {
      for (auto &s : place_searches(w.place)) {
        if (!ask(place_url(s, own_stop_), "", answer)) return false;
        w.spot = place_read(answer, s, own_stop_);
        if (w.spot.known()) break;
      }
      if (!w.spot.known()) return true;  // not a place Entur knows
    }
    time_t there = w.at - w.early * 60;
    Way way, back;
    if (!ask(PLANNER, way_query(w.from, w.spot, false, there, 180), answer) || !way_read(answer, w.walk, there, way)) return false;
    if (way.leave) {
      // The last one home is before four in the morning
      int64_t local = to_local(zone, w.at);
      time_t four = from_local(zone, (local + 20 * 3600) / 86400 * 86400 + 4 * 3600);
      if (ask(PLANNER, way_query(w.from, w.spot, true, four, 600), answer)) way_read(answer, 0, four, back);
      way.home = back.home > w.at ? back.home : 0;
    }
    w.way = way;
    return true;
  }
  void fetch_ways() {
    std::vector<WayState> want, old;
    TimeZone zone;
    time_t now = clock_now();
    {
      std::lock_guard<std::mutex> lock(m_);
      old = ways_;
      zone = config_.tz;
      if (config_.source == ENTUR && !config_.trips.empty())
        for (auto &k : calendars_) {
          const Event *e = k.from.way ? next_event(k.events, zone, now) : nullptr;
          if (!e || e->all_day || e->place.empty()) continue;
          WayState w;
          w.at = e->at;
          w.place = e->place;
          w.from = config_.trips[0].from_id;
          w.walk = config_.trips[0].walk;
          w.early = k.from.early;
          want.push_back(w);
        }
    }
    for (auto &w : want) {
      bool known = false;
      for (auto &o : old)
        if (o.at == w.at && o.place == w.place && o.from == w.from && o.walk == w.walk && o.early == w.early) w = o, known = true;
      if (known && (int32_t) (millis() - w.next_ms) < 0) continue;
      bool ok = find_way(w, zone);
      time_t left = (w.way.leave ? w.way.leave : w.at) - now;
      uint32_t pause = !ok ? 600 : !w.spot.known() ? 6 * 3600 : left < 2 * 3600 ? 300 : left < 24 * 3600 ? 1800 : 6 * 3600;
      w.next_ms = millis() + (pause + esp_random() % 60) * 1000;
      ESP_LOGI(TAG, "Way to an event: %s", !ok ? "no answer" : !w.spot.known() ? "place not found" : w.way.leave ? "found" : "nothing goes there");
    }
    std::lock_guard<std::mutex> lock(m_);
    ways_ = std::move(want);
  }
  // ---- scores and table: football-data.org, only with the user's own key ----
  struct NetReader {
    esp_http_client_handle_t c;
    char buf[256];
    int n{0}, i{0};
    int read() {
      if (i >= n) {
        n = esp_http_client_read(c, buf, sizeof(buf));
        i = 0;
        if (n <= 0) return n = 0, -1;
      }
      return (uint8_t) buf[i++];
    }
    size_t readBytes(char *to, size_t want) {
      size_t got = 0;
      for (int x; got < want && (x = read()) >= 0;) to[got++] = (char) x;
      return got;
    }
  };
  static esp_err_t scores_header(esp_http_client_event_t *e) {
    if (e->event_id != HTTP_EVENT_ON_HEADER) return ESP_OK;
    auto *self = static_cast<TinyBus *>(e->user_data);
    if (strcasecmp(e->header_key, "X-Requests-Available-Minute") == 0) self->calls_left_ = atoi(e->header_value);
    if (strcasecmp(e->header_key, "X-RequestCounter-Reset") == 0) self->calls_reset_ = clamp(atoi(e->header_value), 0, 3600);
    return ESP_OK;
  }
  template<class Read> bool ask_scores(const std::string &path, const std::string &key, Read read) {
    std::string url = "https://api.football-data.org/v4/" + path, agent = std::string("TinyBus/") + version_ + " (" + contact_ + ")";
    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.user_agent = agent.c_str();
    cfg.timeout_ms = 15000;
    cfg.buffer_size = 1536;
    cfg.buffer_size_tx = 1024;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.event_handler = scores_header;
    cfg.user_data = this;
    calls_left_ = 10;
    calls_reset_ = 60;
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == nullptr) return false;
    esp_http_client_set_header(c, "X-Auth-Token", key.c_str());
    int status = 0;
    bool ok = false;
    if (esp_http_client_open(c, 0) == ESP_OK && esp_http_client_fetch_headers(c) >= 0) {
      status = esp_http_client_get_status_code(c);
      NetReader in{c};
      ok = status == 200 && read(in);
      esp_http_client_close(c);
    }
    esp_http_client_cleanup(c);
    scores_status_ = status;
    // The service says how many calls are left this minute, and we listen
    int quiet = status == 400 || status == 401 || status == 403 ? 1800 : status == 429 ? calls_reset_ + 5 : status == 200 && calls_left_ <= 1 ? calls_reset_ + 1 : 0;
    scores_quiet_ = millis() + (uint32_t) quiet * 1000;
    ESP_LOGI(TAG, "football-data.org: HTTP %d, %d calls left", status, calls_left_);
    return ok;
  }
  void remember(const Goal &g, time_t now) {
    goal_log_.push_back(g);
    goal_log_.back().seen = now;
    if (goal_log_.size() > 10) goal_log_.erase(goal_log_.begin());
  }
  // When the service is silent about a match that must be over
  void fetch_results(time_t now) {
    if (release_base(contact_).empty() || (int32_t) (millis() - results_next_) < 0) return;
    {
      std::lock_guard<std::mutex> lock(m_);
      bool want = std::any_of(league_.begin(), league_.end(), [&](const Score &s) { return result_wanted(s, now); });
      for (auto &x : followed_) want = want || (x.score.at != 0 && result_wanted(x.score, now));
      if (!want) return;
    }
    results_next_ = millis() + 600000;
    std::string base = release_base(contact_), list;
    std::vector<Result> results;
    bool ok = download(base.substr(0, base.size() - 5) + "fixtures/results.json", [&](char *p, size_t n) {
      list.append(p, n);
      return list.size() < 12288;
    });
    if (!ok || !read_results(list, results)) return;
    std::lock_guard<std::mutex> lock(m_);
    use_results(league_, results, now);
    for (auto &x : followed_) {
      std::vector<Score> one{x.score};
      if (x.score.at != 0 && use_results(one, results, now)) x.score = one[0];
    }
  }
  // Returns seconds until it wants to be called again, 0 = no hurry
  int fetch_scores() {
    std::string key;
    std::vector<std::string> days, leagues;
    std::vector<Followed> open;
    std::vector<Event> mine;  // these are shown as before, not among the others in the league
    bool league = false, live = false;
    time_t now = ::time(nullptr);
    {
      std::lock_guard<std::mutex> lock(m_);
      key = key_;
      leagues = leagues_of(config_.league);
      std::string home, away;
      for (auto &g : all_matches(now)) {
        if (std::llabs((long long) g.event->at - now) < 86400) mine.push_back(*g.event);
        bool known = false;
        for (auto &x : followed_)
          if (x.same(*g.event)) known = true, x.calendar = g.calendar;
        if (!known && on_now(*g.event, now) && teams(g.event->title, home, away) && followed_.size() < 10) followed_.push_back({*g.event, g.calendar, {}});
      }
      std::erase_if(followed_, [&](const Followed &x) { return (now - x.event.at > 14 * 3600 && !(x.score.state == Score::DONE && result_fresh(x.event, config_.tz, now))) || x.calendar >= calendars_.size(); });
      for (auto &x : followed_) {
        if (x.open(now)) open.push_back(x);
        mine.push_back(x.event);
      }
      league = config_.show[SHOW_LEAGUE] > 0 && !config_.hide && !leagues.empty();
      if (!league) league_.clear(), league_next_ = 0;
      live = league_live(league_, now);
      std::erase_if(tables_, [&](const LeagueTable &t) { return std::find(leagues.begin(), leagues.end(), t.league) == leagues.end(); });
      for (auto &l : leagues)
        if (std::none_of(tables_.begin(), tables_.end(), [&](const LeagueTable &t) { return t.league == l; })) tables_.push_back({l, {}, millis()});
      if (scores_again_.exchange(false)) {
        scores_quiet_ = scores_next_ = millis();
        league_next_ = 0;
        for (auto &t : tables_) t.next = millis();
      }
    }
    if (key.empty()) return 0;
    auto due = [](uint32_t t) { return (int32_t) (millis() - t) >= 0; };
    bool look = league && (live || league_next_ == 0 || due(league_next_));
    if ((!open.empty() || look) && due(scores_next_) && due(scores_quiet_)) {
      if (look) days.push_back(iso_utc(now).substr(0, 10));
      for (auto &x : open) {
        std::string day = iso_utc(x.event.at).substr(0, 10);
        if (std::find(days.begin(), days.end(), day) == days.end() && days.size() < 2) days.push_back(day);
      }
      bool found = false;
      for (auto &day : days) {
        std::vector<Score> all;
        if (!due(scores_quiet_) || !ask_scores("matches?date=" + day, key, [&](NetReader &in) { return scores_read(in, all); })) {
          found = found || live;  // no answer in the middle of a match: try again in a minute, not in five
          continue;
        }
        std::lock_guard<std::mutex> lock(m_);
        if (league) {
          for (auto &g : league_news(league_, all, leagues, mine, now)) {
            if (goals_.size() >= 8) break;
            goals_.push_back(g);
            goals_.back().ms = millis();
            remember(goals_.back(), now);
          }
          // The next look: when one of them starts, or in some hours
          int64_t next = 3 * 3600 + (int) (esp_random() % 600);
          for (auto &x : league_)
            if (x.at > now) next = std::min<int64_t>(next, x.at - now + 30);
          league_next_ = std::max<uint32_t>(1, millis() + (uint32_t) next * 1000);
          live = league_live(league_, now);
          found = found || live;
        }
        for (auto &x : followed_) {
          const Score *s = x.open(now) ? score_of(x.event, all) : nullptr;
          if (!s) continue;
          found = true;
          if (s->state == Score::BEFORE) {
            if (!x.score.known()) x.score = *s;  // seen before the start, so an early goal is news
            continue;
          }
          if (int side = goal_in(x.score, *s)) {
            Goal g;
            g.event = x.event, g.score = *s, g.side = side, g.followed = true, g.calendar = x.calendar, g.ms = millis();
            // Your own clubs before the others, but not in front of the one on the screen
            auto place = std::find_if(goals_.begin() + (goal_until_ != 0 && !goals_.empty() ? 1 : 0), goals_.end(), [](const Goal &o) { return !o.followed; });
            goals_.insert(place, g);
            remember(g, now);
          }
          x.score = *s;
          if (s->state == Score::DONE)
            for (auto &t : tables_) t.next = millis() + 600000;  // the tables change after the match
        }
      }
      scores_next_ = millis() + (found ? 60 : 300) * 1000;
    }
    fetch_results(now);
    // One table at a time
    bool more = false;
    for (auto &l : leagues) {
      bool now_due = false;
      {
        std::lock_guard<std::mutex> lock(m_);
        for (auto &t : tables_)
          if (t.league == l) now_due = due(t.next);
      }
      if (!now_due || !due(scores_quiet_)) continue;
      if (more) return 3;
      std::vector<TableRow> rows;
      bool ok = ask_scores("competitions/" + l + "/standings", key, [&](NetReader &in) { return table_read(in, rows); });
      more = true;
      std::lock_guard<std::mutex> lock(m_);
      for (auto &t : tables_)
        if (t.league == l) {
          t.next = millis() + (ok ? 3 * 3600 + esp_random() % 600 : 1800) * 1000;
          if (ok) t.rows = std::move(rows);
        }
    }
    if (!open.empty() || live) return 30;
    // Wake up for the first match in the league too
    if (league && league_next_ != 0) return std::max<int32_t>(30, (int32_t) (league_next_ - millis()) / 1000);
    return league ? 60 : 0;
  }
  // ---- new versions, from the project's own files on GitHub ----
  template<class Sink> bool download(const std::string &url, Sink sink) {
    std::string agent = std::string("TinyBus/") + version_ + " (" + contact_ + ")";
    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.user_agent = agent.c_str();
    cfg.timeout_ms = 20000;
    cfg.buffer_size = 2048;
    cfg.buffer_size_tx = 3072;  // GitHub sends us on to a very long address
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == nullptr) return false;
    int before = http_status_;
    bool ok = false;
    for (int jump = 0; jump < 4; jump++) {
      ok = request(c, "", sink);
      int s = http_status_;
      if ((s != 301 && s != 302 && s != 303 && s != 307 && s != 308) || esp_http_client_set_redirection(c) != ESP_OK) break;
    }
    ESP_LOGI(TAG, "%s: HTTP %d", url.c_str(), (int) http_status_);
    http_status_ = before;
    esp_http_client_cleanup(c);
    return ok;
  }
  bool install(const Release &r) {
    auto backend = ota::make_ota_backend();
    if (backend->begin(r.size) != ota::OTA_RESPONSE_OK) return false;
    backend->set_update_md5(r.md5.c_str());
    size_t done = 0;
    bool ok = true;
    update_percent_ = 0;
    auto take = [&](char *p, size_t n) {
      ok = done + n <= r.size && backend->write((uint8_t *) p, n) == ota::OTA_RESPONSE_OK;
      done += n;
      update_percent_ = (int) (done * 100 / r.size);
      return ok;
    };
    bool got = download(release_page(contact_, r), take);
    if (!got && done == 0) got = download(release_base(contact_) + r.file, take);
    ok = got && ok && done == r.size;
    if (ok) ok = backend->end() == ota::OTA_RESPONSE_OK;  // also checks the fingerprint of the file
    else backend->abort();
    if (!ok) update_percent_ = -1;
    return ok;
  }
  void fetch_update() {
    bool wanted, beta, automatic;
    {
      std::lock_guard<std::mutex> lock(m_);
      wanted = update_wanted_;
      update_wanted_ = false;
      automatic = config_.auto_update;
      beta = wanted ? update_beta_ : config_.beta;
    }
    if (restart_ || release_base(contact_).empty()) return;
    if (update_next_ == 0) update_next_ = std::max<uint32_t>(1, millis() + (600 + esp_random() % 600) * 1000);  // let the bus settle first
    if (!wanted && (!automatic || (int32_t) (millis() - update_next_) < 0)) return;
    auto later = [&](uint32_t seconds) { update_next_ = std::max<uint32_t>(1, millis() + seconds * 1000); };
    if (wanted || release_.version.empty() || release_beta_ != beta) {
      std::string list;
      bool ok = download(release_base(contact_) + "firmware/latest.json", [&](char *p, size_t n) {
        list.append(p, n);
        return list.size() < 4096;
      });
      release_beta_ = beta;
      if (!ok || !read_release(list, beta, release_)) {
        release_ = Release();
        if (wanted) update_failed_ = true;
        else later(3600);
        return;
      }
      release_seen_ = millis();
    }
    if (!wanted) {
      // A version that has been tried once is not tried again by itself. Then a bad one can't come back every night
      if (compare_versions(release_.version, version_) <= 0 || read_nvs("tried") == release_.version) {
        release_ = Release();
        return later(24 * 3600 + esp_random() % 3600);
      }
      bool long_wait = millis() - release_seen_ > 36 * 3600000u;
      if (!(very_quiet_ || (long_wait && quiet_))) return later(240);
    }
    ESP_LOGI(TAG, "Updating from %s to %s", version_, release_.version.c_str());
    write_nvs("tried", release_.version);
    if (install(release_)) {
      write_nvs("updated", "1");
      vTaskDelay(pdMS_TO_TICKS(1500));  // so that the phone sees 100 %
      restart_ = true;
      return;
    }
    update_failed_ = true;
    forget_nvs("tried");  // the download failed, not the version
    release_ = Release();
    later(6 * 3600);
  }
  // After an update: a version that crashes is taken back by the start-up program. One that can't get on wifi is taken back here
  void check_update(bool online, uint32_t ms) {
    if (online && ms - online_ms_ > 60000) {
      just_updated_ = false;
      forget_nvs("updated");
    } else if (!has_been_online_ && ms - started_ > 15 * 60000) {
      just_updated_ = false;
      forget_nvs("updated");
      const esp_partition_t *old = esp_ota_get_next_update_partition(nullptr);
      ESP_LOGW(TAG, "No wifi after the update, going back");
      if (old != nullptr && esp_ota_set_boot_partition(old) == ESP_OK) App.safe_reboot();
    }
  }
  void fetch_loop() {
    uint32_t wait = 1, buses_next = 0;
    bool ok = true;
    while (true) {
      bool woken = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(wait * 1000)) > 0;
      bool ready, football, connected;
      {
        std::lock_guard<std::mutex> lock(m_);
        ready = online_ && clock_ok_ && (!config_.trips.empty() || !config_.calendars.empty());
        football = config_.mode == FOOTBALL;
        connected = online_ && clock_ok_;
      }
      if (connected) fetch_update();
      if (!ready) {
        wait = 2;
        continue;
      }
      // During a match the loop runs often, but the timetable is asked as seldom as always
      bool due = !football || woken || buses_next == 0 || (int32_t) (millis() - buses_next) >= 0;
      if (due) ok = fetch();
      int status = http_status_;
      if (ok || football) fetch_calendars(), fetch_ways(), fetch_news();  // the matches don't need the timetable service
      int hurry = football ? fetch_scores() : 0;
      vTaskDelay(pdMS_TO_TICKS(1500));  // lets the main loop work out the next pause
      std::lock_guard<std::mutex> lock(m_);
      http_status_ = status;
      if (!due) wait = std::max<int32_t>(1, (int32_t) (buses_next - millis()) / 1000);
      else if (ok) wait = pause_ + esp_random() % 5;  // spread many devices a little
      else if (status == 429 || status == 403) wait = 1800;  // we are asked to stay away
      else if (status == 404 && errors_ >= 3) wait = 1800;  // the stop is gone, asking often doesn't help
      else wait = errors_ < 3 ? 20 : errors_ < 6 ? 120 : 600;
      if (due) buses_next = std::max<uint32_t>(1, millis() + wait * 1000);
      if (hurry > 0) wait = std::min<uint32_t>(wait, hurry);
    }
  }

  display::Display *screen_{nullptr};
  qr_code::QrCode *qr_{nullptr};
  font::Font *font_[5]{};
  const char *version_{""}, *contact_{""};
  TaskHandle_t task_{nullptr};
  Picture picture_;
  std::string qr_text_, code_, body_;
  bool just_updated_{false};
  bool running_{false}, drawn_{false}, was_online_{false}, has_been_online_{false}, address_shown_{false};
  uint32_t started_{0}, online_ms_{0};

  // Used by the fetch task only
  std::vector<Evening> evenings_;
  std::vector<std::string> lost_ids_;  // unknown to the service, until the next restart
  time_t evening_fetched_{0};
  uint32_t evening_edition_{0};
  uint8_t evening_mask_{0};
  std::vector<Calendar> calendars_asked_;
  std::vector<std::string> news_asked_;
  uint32_t news_next_{0}, calendars_next_{0}, scores_next_{0}, scores_quiet_{0};
  Release release_;
  bool release_beta_{false};
  uint32_t update_next_{0}, release_seen_{0};
  int calls_left_{10}, calls_reset_{60};
  std::string own_stop_id_;
  Position own_stop_;

  std::atomic<int> shift_{0}, http_status_{0};
  std::atomic<bool> screen_on_{true}, info_on_{true};
  std::atomic<uint32_t> info_seen_ms_{0}, own_until_{0};
  std::atomic<int> scores_status_{0};
  std::atomic<bool> scores_again_{false};
  std::atomic<int> update_percent_{-1};  // -1 = no update is running
  std::atomic<bool> update_failed_{false}, restart_{false}, quiet_{false}, very_quiet_{false};
  std::atomic<int> own_{0};  // 0 = no picture
  std::mutex m_;  // everything below is shared between the tasks
  Config config_, new_config_;
  Timer timer_;
  Turn turn_;  // main loop only
  void show() {
    strip_ = 0;
    screen_->update();
  }
  static int goal_time(const Goal &g) { return g.followed && !g.test ? 2 * GOAL_ROUND : GOAL_ROUND; }
  int film_ms_{GOAL_MS}, strip_{0}, film_frames_{0};
  std::atomic<int> film_last_{0};  // how many drawings the last animation had
  bool goal_test_{false};
  std::vector<Goal> goal_log_;  // the last ones, for the settings page
  std::vector<Goal> goals_;  // waiting to be shown, the first one is on the screen when goal_until_ is set
  uint32_t goal_until_{0};
  std::vector<Score> league_;  // the other matches today in the leagues that are chosen
  uint32_t league_next_{0};
  uint32_t results_next_{0};
  bool update_wanted_{false}, update_beta_{false};
  bool has_new_config_{false}, refetch_{false}, online_{false}, clock_ok_{false}, status_ap_{false}, empty_{false}, preview_{false};
  std::string new_ssid_, new_password_, status_ssid_, status_ip_, next_text_, message_, note_, info_;
  Next next_;
  NextEvent event_;
  std::string key_;
  std::vector<Followed> followed_;
  std::vector<LeagueTable> tables_;
  uint32_t note_until_{0};
  uint32_t new_wifi_ms_{0}, forget_ms_{0}, edition_{0}, preview_until_{0};
  int wanted_shift_{0}, forget_{0}, minute_{0}, weekday_{0}, pause_{60}, errors_{0};
  uint8_t mask_fetched_{0}, mask_asked_{0};
  time_t fetched_{0};
  std::vector<Board> boards_;
  std::vector<CalendarState> calendars_;
  std::vector<NewsFeed> feeds_;
  std::vector<Headline> news_;
  std::vector<WayState> ways_;
};

inline TinyBus app;
}  // namespace tinybus
