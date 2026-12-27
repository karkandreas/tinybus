// g++ -std=c++20 -I <ArduinoJson/src> -o /tmp/t tests/test_core.cpp && /tmp/t
#include "../tinybus/tinybus_screens.h"
#include <iostream>
using namespace tinybus;
static int good = 0, bad = 0;
#define CHECK(x) do { if (x) good++; else { bad++; std::cout << "line " << __LINE__ << ": " #x "\n"; } } while (0)
static std::string clock_(time_t t) { char b[8]; tm u; gmtime_r(&t, &u); strftime(b, 8, "%H:%M", &u); return b; }
static std::string stoptime(const char *at, const char *planned, const char *line, const char *to, const char *extra = "", const char *stop = "S1") {
  return std::string("{\"place\":{\"name\":\"Main \\\"St]reet\\\" {1}\",\"stopId\":\"") + stop + "\",\"lat\":1.5,\"lon\":2,\"departure\":\"" + at + "\",\"scheduledDeparture\":\"" + planned +
         "\",\"modes\":[\"BUS\"]},\"mode\":\"BUS\",\"realTime\":true,\"headsign\":\"" + to + "\",\"tripFrom\":{\"name\":\"A\"},\"tripTo\":{\"name\":\"End }\"},\"displayName\":\"" + line +
         "\",\"routeShortName\":\"x\",\"cancelled\":false,\"tripCancelled\":false,\"pickupDropoffType\":\"NORMAL\"" + extra + "}";
}
int main() {
  // time
  CHECK(parse_time("2026-12-26T07:26:00+01:00") == 1798266360);
  CHECK(parse_time("2026-12-26T06:26:00Z") == 1798266360);
  CHECK(parse_time("2026-12-26T06:26Z") == 1798266360);
  CHECK(parse_time("2026-12-26T01:26:00.000-05:00") == 1798266360);
  CHECK(parse_time("nonsense") == 0 && parse_time(nullptr) == 0);
  CHECK(iso_utc(1798266360) == "2026-12-26T06:26:00Z");
  CHECK(in_period(60, 1380, 360) && !in_period(720, 1380, 360) && in_period(5, 0, 0));
  // text
  CHECK(clean("abcæ", 4) == "abc" && clean("a\nb", 9) == "ab");
  CHECK(url_encode("de-DELFI_de:11000:9 æ&") == "de-DELFI_de%3A11000%3A9%20%C3%A6%26");
  CHECK(safe_id("NSR:Quay:1", ENTUR) && !safe_id("a\"b", ENTUR) && safe_id("fr x\"y", TRANSITOUS) && !safe_id("a\nb", TRANSITOUS) && !safe_id("", TRANSITOUS));
  CHECK(mode_from("REGIONAL_RAIL") == M_RAIL && mode_from("SUBWAY") == M_METRO && mode_from("FERRY") == M_BOAT && mode_from("water") == M_BOAT && mode_from("AIRPLANE") == M_OTHER);

  // settings survive a round trip, and rubbish is refused or limited
  Config c;
  CHECK(!read_config("[]", c) && !read_config("{", c));
  CHECK(read_config(R"({"source":1,"language":9,"clock12":true,"light":500,"tz":{"std":-300,"dst":-240,"start":[3,2,0,7200],"end":[11,1,0,7200]},"trips":[{"fromId":"us x:1","from":"5 Av","walk":99,"towards":["Up","Down"],"lines":["M 1"]},{"fromId":""}]})", c));
  CHECK(c.language == 3 && c.light == 100 && c.tz.std == -300 && c.tz.start[1] == 2 && c.tz.end[0] == 11 && c.trips.size() == 1 && c.trips[0].walk == 60 && c.trips[0].towards.size() == 2);
  Config c2;
  CHECK(read_config(config_json(c), c2) && config_json(c) == config_json(c2));

  // Transitous: streamed in pieces of every size, with brackets and quotes inside texts
  time_t now = parse_time("2026-12-26T12:00:00Z");
  std::string s = "{\"stopTimes\":[" + stoptime("2026-12-26T12:10:00Z", "2026-12-26T12:07:00Z", "M4", "Hackescher Markt") + "," +
                  stoptime("2026-12-26T12:12:00Z", "2026-12-26T12:12:00Z", "200", "Zoo", ",\"tripCancelled\":true") + " , " +
                  stoptime("2026-12-26T12:13:00Z", "2026-12-26T12:13:00Z", "300", "Ends here", ",\"pickupDropoffType\":\"NOT_ALLOWED\"") + "," +
                  stoptime("2026-12-26T12:20:00Z", "2026-12-26T12:20:00Z", "200", "") + "],\"place\":{\"name\":\"stopTimes\",\"stopTimes\":[{\"a\":1}]},\"previousPageCursor\":\"a[\",\"nextPageCursor\":\"b\"}";
  Trip r;
  r.from_id = "x";
  for (size_t piece = 1; piece < 700; piece += 13) {
    StopTimesReader x(r);
    for (size_t i = 0; i < s.size(); i += piece) x.feed(s.data() + i, std::min(piece, s.size() - i));
    CHECK(x.ok() && x.seen() == 4 && x.out.size() == 3);
    if (x.out.size() == 3) {
      CHECK(x.out[0].line == "M4" && x.out[0].live && x.out[0].at - x.out[0].planned == 180 && x.out[0].mode == M_BUS && x.out[0].stop == "Main \"St]reet\" {1}");
      CHECK(x.out[1].cancelled && x.out[2].to == "End }");
    }
  }
  { StopTimesReader x(r); x.feed(s.data(), s.size() / 2); CHECK(!x.ok()); }
  { StopTimesReader x(r); std::string e = "{\"error\":\"no\"}"; x.feed(e.data(), e.size()); CHECK(!x.ok()); }
  { StopTimesReader x(r); std::string e = "{\"stopTimes\":[],\"place\":{}}"; x.feed(e.data(), e.size()); CHECK(x.ok() && x.out.empty()); }
  { StopTimesReader x(r, 1); CHECK(!x.feed(s.data(), s.size()) && x.ok() && x.out.size() == 1); }
  { Trip f = r; f.lines = {"200"}; StopTimesReader x(f); x.feed(s.data(), s.size()); CHECK(x.out.size() == 2); }
  { Trip f = r; f.towards = {"Zoo"}; StopTimesReader x(f); x.feed(s.data(), s.size()); CHECK(x.out.size() == 1); }
  // The place goes along in case the stop id is no longer known
  r.from_at = {52486853, 13424690};
  CHECK(transitous_path(r, 10, now).find("&stopId=x&center=52.486853%2C13.424690&radius=20") != std::string::npos);
  CHECK(transitous_path(r, 10, now).find("exactRadius") == std::string::npos);
  CHECK(transitous_path(r, 10, now, true).find("stopId=") == std::string::npos && transitous_path(r, 10, now, true).find("Z&center=52.486853%2C13.424690&radius=20") != std::string::npos);
  CHECK(degrees(-73985428) == "-73.985428");
  CHECK(degrees(-5) == "-0.000005");
  CHECK(degrees(0) == "0.000000");
  {
    Config a, b;
    Trip q = r;
    q.platform = "p:2";
    q.platform_at = {40758896, -73985130};
    a.trips.push_back(q);
    CHECK(read_config(config_json(a), b) && b.trips.size() == 1);
    CHECK(b.trips[0].from_at.lat == 52486853 && b.trips[0].from_at.lon == 13424690);
    CHECK(b.trips[0].platform_at.lat == 40758896 && b.trips[0].platform_at.lon == -73985130);
    CHECK(transitous_path(b.trips[0], 10, now).find("&stopId=p%3A2&center=40.758896%2C-73.985130&radius=3&exactRadius=true") != std::string::npos);
    CHECK(read_config(R"({"source":1,"trips":[{"fromId":"x","fromAt":[91000000,1],"platformAt":"no"}]})", b));
    CHECK(!b.trips[0].from_at.known() && !b.trips[0].platform_at.known());
  }
  r.platform = "p:1";
  CHECK(transitous_path(r, 10, now) == "/api/v6/stoptimes?withAlerts=false" + std::string(STOPTIMES_FIELDS) + "&n=10&time=2026-12-26T12%3A00%3A00Z&stopId=p%3A1&radius=0&exactRadius=true");

  // Entur
  Trip e;
  e.from_id = "NSR:StopPlace:58366"; e.from_name = "Jernbanetorget"; e.walk = 4;
  CHECK(entur_query(e, 180).find("stopPlace(id:\\\"NSR:StopPlace:58366\\\"){name estimatedCalls(numberOfDepartures:8,timeRange:10800)") != std::string::npos);
  CHECK(entur_query(e, 180, now).find("estimatedCalls(startTime:\\\"2026-12-26T12:00:00Z\\\",numberOf") != std::string::npos);
  Board b;
  b.walk = 4;
  CHECK(entur_read(R"({"data":{"stopPlace":{"name":"Jernbanetorget","estimatedCalls":[
    {"expectedDepartureTime":"2026-12-26T13:03:00+01:00","aimedDepartureTime":"2026-12-26T13:03:00+01:00","realtime":true,"cancellation":false,"destinationDisplay":{"frontText":"Ring"},"serviceJourney":{"line":{"publicCode":"5","transportMode":"metro"}}},
    {"expectedDepartureTime":"2026-12-26T13:12:00+01:00","aimedDepartureTime":"2026-12-26T13:10:00+01:00","realtime":true,"cancellation":false,"destinationDisplay":{"frontText":"Majorstuen"},"serviceJourney":{"line":{"publicCode":"17","transportMode":"tram"}}},
    {"expectedDepartureTime":"2026-12-26T13:25:00+01:00","aimedDepartureTime":"2026-12-26T13:25:00+01:00","realtime":false,"cancellation":false,"destinationDisplay":{"frontText":"Majorstuen"},"serviceJourney":{"line":{"publicCode":"17","transportMode":"tram"}}}]}}})", e, b.departures));
  CHECK(!entur_read("{\"errors\":[]}", e, b.departures));
  Choice v = choose({b}, now);  // the first can't be reached in four minutes
  CHECK(v.found && v.a.line == "17" && v.in == 12 && v.leave == 8 && v.late == 2 && v.has_next);
  for (int lang = 0; lang < 4; lang++) {
    Config o;
    o.language = lang;
    Picture p = countdown_picture(v, false, o, clock_, 0);
    CHECK(p.type == Picture::COUNTDOWN && p.leave == 8 && p.t4 == "12:10  +2" && p.t5 == STRINGS[lang].then + std::string("12:25"));
  }
  Evening ev;
  Config m;
  m.mark = "Sentrum";
  CHECK(entur_read_evening(R"({"data":{"quay":{"estimatedCalls":[{"aimedDepartureTime":"2026-12-26T22:00:00Z","destinationDisplay":{"frontText":"Moss Sentrum"}},{"aimedDepartureTime":"2026-12-26T23:30:00Z","destinationDisplay":{"frontText":"X"}}]}}})", m, parse_time("2026-12-27T04:00:00Z"), ev));
  CHECK(ev.last == parse_time("2026-12-26T23:30:00Z") && ev.marked.size() == 1);
  // the town after the name is left out when it is the town of the stop
  CHECK(place_suffix("U Hermannplatz (Berlin)") == " (Berlin)" && place_suffix("Moa") == "" && place_suffix("") == "" && place_suffix("Frankfurt (Main) Hbf") == "");
  CHECK(without("U Rudow (Berlin)", " (Berlin)") == "U Rudow" && without("Potsdam (Mark)", " (Berlin)") == "Potsdam (Mark)" && without("X", "") == "X");
  CHECK(calm("NEW YORK PENN STATION") == "New York Penn Station" && calm("JFK AIRPORT TERMINAL 4") == "JFK Airport Terminal 4" && calm("Zürich HB") == "Zürich HB");
  CHECK(calm("BABYLON") == "BABYLON" && calm("Times Sq-42 St") == "Times Sq-42 St" && calm("") == "" && calm("W 42 ST/BROADWAY AVE") == "W 42 St/Broadway Ave");
  // an answer with only the fields we ask for
  {
    Trip r;
    r.from_name = "Main";
    StopTimesReader x(r);
    std::string a = R"({"stopTimes":[{"place":{"name":"Main","departure":"2026-12-26T12:10:00Z","scheduledDeparture":"2026-12-26T12:08:00Z","cancelled":false},"mode":"BUS","realTime":true,"headsign":"","tripTo":{"name":"End"},"routeShortName":"x","displayName":"5","pickupDropoffType":"NORMAL","cancelled":false,"tripCancelled":false}],"place":{"name":"Main"}})";
    x.feed(a.data(), a.size());
    CHECK(x.ok() && x.out.size() == 1 && x.out[0].to == "End" && x.out[0].line == "5" && x.out[0].at - x.out[0].planned == 120);
    StopTimesReader none(r);
    a = R"({"stopTimes":[],"place":{"name":"Main"}})";
    none.feed(a.data(), a.size());
    CHECK(none.ok() && none.out.empty());
  }
  // politeness towards the services
  Choice far = v;
  far.in = far.leave = 200;
  Choice mid = v;
  mid.in = 40, mid.leave = 25;
  CHECK(fetch_pause(mid, TRANSITOUS, false) == 300 && fetch_pause(mid, ENTUR, false) == 60);
  CHECK(fetch_pause(v, TRANSITOUS, false) == 120 && fetch_pause(v, TRANSITOUS, true) == 600 && fetch_pause(far, TRANSITOUS, false) == 900 && fetch_pause(v, ENTUR, false) == 30);
  std::cout << good << " good, " << bad << " bad\n";
  return bad != 0;
}
