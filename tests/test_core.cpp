// g++ -std=c++20 -I <ArduinoJson/src> -o /tmp/t tests/test_core.cpp && /tmp/t
#include "../tinybus/tinybus_screens.h"
#include "../tinybus/tinybus_update.h"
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
  {
    Config n;
    CHECK(read_config(R"({"news":[" https://example.com/rss ","x","https://example.com/rss","https://b.com/feed","https://c.com/feed","https://d.com/feed"]})", n) && n.news.size() == 3 && read_config(config_json(n), n) && n.news.size() == 3 && n.news[0] == "https://example.com/rss" && n.news[1] == "https://b.com/feed" && n.show[SHOW_NEWS] == 9);
    CHECK(read_config(R"({"news":["javascript:1"]})", n) && n.news.empty());
    std::string raw("\0\xff\x10pic", 6), back;
    for (size_t i = 0; i <= raw.size(); i++) CHECK(base64_read(base64_write(raw.substr(0, i)).c_str(), back) && back == raw.substr(0, i));
    CHECK(base64_write("ab") == "YWI=" && base64_write("abc") == "YWJj");
    // Updates: only a newer version, and nothing odd from the list
    const char *order[] = {"1.4.0", "1.5.0-beta.1", "1.5.0-beta.2", "1.5.0-beta.10", "1.5.0", "1.5.1-beta.1", "1.5.1", "1.10.0", "2.0.0"};
    for (int i = 0; i < 9; i++)
      for (int k = 0; k < 9; k++) CHECK(compare_versions(order[i], order[k]) == (i < k ? -1 : i > k ? 1 : 0));
    CHECK(release_base("https://github.com/karkandreas/tinybus") == "https://raw.githubusercontent.com/karkandreas/tinybus/main/" && release_base("https://github.com/a/b/") == "https://raw.githubusercontent.com/a/b/main/" && release_base("https://example.com/a/b").empty() && release_base("https://github.com/a").empty());
    auto list = [](const char *version, const char *file, const char *md5, const char *size) { return std::string(R"({"tested":{"version":")") + version + R"(","file":")" + file + R"(","md5":")" + md5 + R"(","size":)" + size + "}}"; };
    const char *sum = "0123456789abcdef0123456789abcdef";
    Release r;
    CHECK(read_release(list("1.4.0", "firmware/older/tinybus-1.4.0.ota.bin", sum, "1392800"), false, r) && r.version == "1.4.0" && r.size == 1392800 && !read_release(list("1.4.0", "firmware/a.bin", sum, "1392800"), true, r));
    for (auto &odd : {list("", "a.bin", sum, "1392800"), list("x", "a.bin", sum, "1392800"), list("1.4.0", "../a.bin", sum, "1392800"), list("1.4.0", "/a.bin", sum, "1392800"), list("1.4.0", "a b.bin", sum, "1392800"), list("1.4.0", "a.bin", "123", "1392800"), list("1.4.0", "a.bin", sum, "5"), list("1.4.0", "a.bin", sum, "99999999"), std::string("404: Not Found"), std::string("[]")}) CHECK(!read_release(odd, false, r));
    CHECK(release_page("https://github.com/a/b/", {"1.5.0-beta.7", "firmware/beta/tinybus-1.5.0-beta.7.ota.bin", "", 0}) == "https://github.com/a/b/releases/download/v1.5.0-beta.7/tinybus-1.5.0-beta.7.ota.bin");
    { Config a, b; CHECK(a.auto_update && read_config(R"({"trips":[]})", b) && !b.auto_update && read_config(R"({"autoUpdate":true,"beta":true,"trips":[]})", a) && a.auto_update && a.beta && read_config(config_json(a), b) && b.auto_update && b.beta); }
    // News: read in pieces of every size
    std::string rss = "\xEF\xBB\xBF<?xml version=\"1.0\"?><!-- <title>no</title> --><rss><channel><title>Arsenal | The Guardian</title><image><title>Logo</title></image><item><title><![CDATA[Saka: \xE2\x80\x98We [must]] win it\xE2\x80\x99]]></title><media:title>other</media:title><description>&lt;title&gt;x</description></item>"
                      "<item><title>Transfer &amp;amp; injury &#8211; &lt;i&gt;new&lt;/i&gt; \n  5 &lt; 6</title></item><item><title/></item><item><title>Saka: \xE2\x80\x98We [must]] win it\xE2\x80\x99</title></item><item><title>Transfer news</title></item><item><title>Gabriel scores twice at Goodison \xF0\x9F\x94\xB4!</title></item></channel></rss>";
    for (size_t piece = 1; piece < 60; piece++) {
      NewsReader x;
      for (size_t i = 0; i < rss.size(); i += piece) x.feed(rss.data() + i, std::min(piece, rss.size() - i));
      CHECK(x.ok() && x.source == "The Guardian" && x.out.size() == 3);
      if (x.out.size() == 3) CHECK(x.out[0] == "Saka: \xE2\x80\x98We [must]] win it\xE2\x80\x99" && x.out[1] == "Transfer & injury \xE2\x80\x93 new 5 < 6" && x.out[2] == "Gabriel scores twice at Goodison !" && x.seen == 6);
    }
    for (const char *yes : {"Rice hints at Arsenal exit in interview", "Saka is back in training", "Arsenal sign Olise for \xC2\xA3" "90m", "Viking slo Brann med 3-0", "Rice: \xE2\x80\x98I live for these nights\xE2\x80\x99 says Arteta", "Spillerb\xC3\xB8rs: Saka best med 9, Havertz svakest", "Arsenal ratings: Saka 9/10 in 2-1 win", "Arsenal must use 'special talent' Dowman - Arteta", "David Raya feels Premier League is harder after latest hit to Arsenal\xE2\x80\x99s title defence"}) CHECK(tells_something(yes));
    for (const char *no : {"Alvaro Arbeloa post-match interview - Fulham 1-2 Arsenal", "Every word from Arteta's press conference", "Tom Jenkins\xE2\x80\x99s best sport photographs of 2026", "Youth, exits and a left-side issue - Arsenal's transfer dilemmas", "Sutton's predictions v superstar DJ Paul Oakenfold", "Disasi defiant, Izolis struggles - Palace v Arsenal ratings", "How Arsenal won the title in the last minute", "Have Arsenal been underwhelming? Three big questions for the leaders", "Spillerb\xC3\xB8rs: Arsenal - Palace 2-1", "Arsenal player ratings: the 2026 season", "Slik kan Arsenal vinne ligaen i mai"}) CHECK(!tells_something(no));
    CHECK(names_club("Arteta: Arsenal\xE2\x80\x99s season starts now", "Arsenal") && names_club("Arsenals Saka er skadet", "Arsenal") && !names_club("Pochettino avoids the table", "Arsenal"));
    CHECK(names_club("Man Utd sign a new striker", "Manchester United") && !names_club("Leeds United sign a new striker", "Manchester United") && !names_club("Man City sign a new striker", "Manchester United") && names_club("Spurs draw again", "Tottenham Hotspur"));
    CHECK(names_club("Hauge blir i Bod\xC3\xB8/Glimt", "Bod\xC3\xB8/Glimt") && names_club("FC Bayern verliert", "FC Bayern M\xC3\xBCnchen"));
    CHECK(has_word("Bukayo Saka is back", "arteta, saka") && has_word("Declan Rice: we are ready", "declan rice") && !has_word("The price is right", "rice") && !has_word("Saka", " , "));
    { Config a, b; CHECK(read_config(R"({"newsWords":"Saka, Rice","trips":[]})", a) && a.news_words == "Saka, Rice" && read_config(config_json(a), b) && b.news_words == a.news_words); }
    { NewsReader x; x.clubs = {"Everton"}; x.feed(rss.data(), rss.size()); CHECK(x.ok() && x.out.empty() && x.seen == 6); }
    { NewsReader x; x.words = "gabriel"; x.feed(rss.data(), rss.size()); CHECK(x.out.size() == 1); }
    for (const char *no : {"", "Transfer news", "Arsenal injury news", "Who will win the Premier League this year?", "Fulham v Arsenal: Premier League \xE2\x80\x93 live!", "Arsenal beat Fulham at the Cottage live", "Football quiz: name every Arsenal captain", "Mikel Arteta gives a long injury update about Saka and Gabriel and Rice and all of the others before the match on Friday"}) CHECK(!tells_something(no));
    std::string many = "<feed xmlns=\"a\"><title type=\"text\">Club</title>";
    for (int i = 0; i < 9; i++) many += "<entry><title type=\"html\">Arsenal sign player number " + std::to_string(i) + "</title></entry>";
    { NewsReader x; CHECK(!x.feed(many.data(), many.size()) && x.ok() && x.out.size() == 5 && x.source == "Club"); }
    { NewsReader x; std::string h = "<!DOCTYPE html><html><title>Hi</title>"; CHECK(!x.feed(h.data(), h.size()) && !x.ok()); }
    { NewsReader x; std::string h = "BEGIN:VCALENDAR"; x.feed(h.data(), h.size()); CHECK(!x.ok()); }
  }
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
  // the way to an event
  {
    auto at = [](const char *x) { return parse_time(x); };
    using V = std::vector<std::string>;
    CHECK((place_searches("Parken kulturhus, Parkgata 3B, 6003 Ålesund, Norge") == V{"Parken kulturhus Ålesund", "Parkgata 3B Ålesund"}));
    CHECK((place_searches("Color Line Stadion") == V{"Color Line Stadion"}) && (place_searches("Parken kulturhus, Ålesund") == V{"Parken kulturhus", "Parken kulturhus Ålesund"}));
    CHECK(place_searches("https://teams.example/x").empty() && place_searches("").empty() && place_searches(" , ,").empty() && (place_searches("Storgata 1, 0155 Oslo") == V{"Storgata 1 Oslo"}));
    Position near{62472000, 6150000};
    auto answer = [](const std::string &label, const char *where) { return "{\"features\":[{\"geometry\":{\"coordinates\":[" + std::string(where) + "]},\"properties\":{\"label\":\"" + label + "\"}}]}"; };
    // The numbers are read with about seven digits, a metre or so
    CHECK(km_between(place_read(answer("Color Line stadion, Ålesund", "6.187325,62.4698"), "Color Line Stadion", near), {62469800, 6187325}) < 0.005);
    CHECK(place_read(answer("ÅLESUND rådhus", "6.15,62.47"), "Rådhus ålesund", near).known());
    CHECK(!place_read(answer("Hjemme hos Wenche, Arendal", "6.15,62.47"), "Hjemme hos Ola", near).known());
    CHECK(!place_read(answer("Parken kulturhus", "10.75,59.91"), "Parken kulturhus", near).known());  // far away
    CHECK(!place_read("{}", "x", near).known() && !place_read("<html>", "x", near).known() && !place_read(answer("Stadion", "6.1,62.4"), " ", near).known());
    CHECK(degrees(-6187325) == "-6.187325" && degrees(-187325) == "-0.187325" && degrees(62000001) == "62.000001");
    CHECK(km_between(stop_read("{\"data\":{\"stopPlace\":{\"latitude\":62.4,\"longitude\":6.1}}}"), {62400000, 6100000}) < 0.005 && !stop_read("{\"data\":{\"stopPlace\":null}}").known());
    auto leg = [](const char *mode, int s, const char *start, const char *line, bool off = false) { return std::string("{\"mode\":\"") + mode + "\",\"duration\":" + std::to_string(s) + ",\"expectedStartTime\":\"" + start + "\",\"line\":{\"publicCode\":\"" + line + "\"},\"fromEstimatedCall\":{\"cancellation\":" + (off ? "true" : "false") + "}}"; };
    auto trip = [](const std::string &all) { return "{\"data\":{\"trip\":{\"tripPatterns\":[" + all + "]}}}"; };
    auto pattern = [](const char *end, const std::string &legs) { return std::string("{\"expectedEndTime\":\"") + end + "\",\"legs\":[" + legs + "]}"; };
    time_t there = at("2027-01-22T18:45:00+01:00");
    std::string early = pattern("2027-01-22T18:16:00+01:00", leg("bus", 2000, "2027-01-22T17:36:00+01:00", "2") + "," + leg("foot", 360, "2027-01-22T18:10:00+01:00", "")),
                best = pattern("2027-01-22T18:36:00+01:00", leg("foot", 120, "2027-01-22T17:54:00+01:00", "") + "," + leg("bus", 2000, "2027-01-22T17:56:00+01:00", "2") + "," + leg("bus", 300, "2027-01-22T18:31:00+01:00", "1")),
                late = pattern("2027-01-22T18:46:00+01:00", leg("bus", 900, "2027-01-22T18:20:00+01:00", "9")), off = pattern("2027-01-22T18:40:00+01:00", leg("bus", 900, "2027-01-22T18:10:00+01:00", "8", true));
    Way w;
    CHECK(way_read(trip(early + "," + best + "," + late + "," + off), 5, there, w) && w.leave == at("2027-01-22T17:49:00+01:00") && w.line == "2" && w.home == at("2027-01-22T17:56:00+01:00"));
    CHECK(way_read(trip(early + "," + pattern("2027-01-22T18:44:00+01:00", leg("foot", 900, "2027-01-22T18:29:00+01:00", ""))), 5, there, w) && w.leave == 0);  // near enough to walk
    CHECK(way_read(trip(pattern("2027-01-22T18:44:00+01:00", leg("foot", 13000, "2027-01-22T15:00:00+01:00", "")) + "," + early), 0, there, w) && w.leave != 0);
    CHECK(way_read(trip(""), 5, there, w) && w.leave == 0 && !way_read("{\"errors\":[]}", 5, there, w) && !way_read("", 5, there, w));
    JsonDocument q;
    CHECK(!deserializeJson(q, way_query("NSR:StopPlace:1", {62469800, 6187325}, true, there, 600)) && std::string(q["query"] | "").find("from:{name:\"x\",coordinates:{latitude:62.469800,longitude:6.187325}},to:{place:\"NSR:StopPlace:1\"}") != std::string::npos);
    Config c, c2;
    CHECK(read_config(R"({"trips":[],"calendars":[{"url":"https://a.b/2","way":true,"early":500},{"url":"https://a.b/3"}]})", c) && c.calendars[0].way && c.calendars[0].early == 180 && !c.calendars[1].way && c.calendars[1].early == 15 && read_config(config_json(c), c2) && c.calendars == c2.calendars);
    CalendarReader r("", TimeZone{}, at("2027-01-20T12:00:00Z"));
    std::string body = "BEGIN:VCALENDAR\nBEGIN:VEVENT\nDTSTART:20270122T180000Z\nSUMMARY:Concert\nLOCATION:Parken kulturhus\\nParkgata 3B\\, 6003 Ålesund\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270123T180000Z\nSUMMARY:B\nEND:VEVENT\nEND:VCALENDAR\n";
    CHECK(r.feed(body.data(), body.size()) && r.finish() && r.out.size() == 2 && r.out[0].place == "Parken kulturhus, Parkgata 3B, 6003 Ålesund" && r.out[1].place.empty());
    w.leave = at("2027-01-22T16:49:00Z"), w.line = "2", w.home = at("2027-01-22T22:10:00Z");
    auto clk = [](time_t t) { return iso_utc(t).substr(11, 5); };
    Picture p = event_picture(r.out[0], c, at("2027-01-22T12:00:00Z"), clk, &w);
    CHECK(p.t3 == "Leave 16:49, line 2" && p.t4 == "last one home 22:10" && event_picture(r.out[0], c, at("2027-01-22T17:00:00Z"), clk, &w).t3.empty());
  }
  // the football bus
  {
    auto at = [](const char *x) { return parse_time(x); };
    auto clk = [](time_t t) { return iso_utc(t + 3600).substr(11, 5); };
    Config o;
    o.language = 1;
    std::vector<Event> a{{at("2026-12-30T19:30:00Z"), false, "Fulham vs Arsenal (A)", ""}, {at("2027-01-02T15:00:00Z"), false, "Arsenal vs Leeds (H)", ""}, {at("2027-01-06T20:00:00Z"), false, "Arsenal vs Wolves (H)", ""}};
    std::vector<Event> b{{at("2026-12-30T19:30:00Z"), false, "Fulham vs Arsenal (A)", ""}, {at("2027-01-19T17:45:00Z"), false, "Bodø/Glimt - Atlético", ""}};
    auto all = matches({&a, &b}, o.tz, at("2026-12-28T12:00:00Z"));
    CHECK(all.size() == 4 && all[0].event == &a[0] && all[3].event == &b[1]);  // the one they share is shown once
    CHECK(matches({&a}, o.tz, at("2026-12-30T21:29:00Z")).size() == 3 && matches({&a}, o.tz, at("2026-12-30T21:30:00Z")).size() == 2 && matches({}, o.tz, 0).empty());
    auto p = match_picture(a[0], o, at("2026-12-28T12:00:00Z"), clk);
    CHECK(p.t1 == "Fulham –\nArsenal" && p.t2 == "2" && p.t3 == "dager igjen" && p.t4 == "Onsdag 20:30" && p.leave == 0);
    p = match_picture(a[0], o, at("2026-12-29T12:00:00Z"), clk);
    CHECK(p.t2 == "1" && p.t3 == "dag igjen" && p.t4 == "I morgen 20:30");
    p = match_picture(a[0], o, at("2026-12-30T13:48:00Z"), clk);
    CHECK(p.t2 == "5:42" && p.t3 == "til kampstart" && p.t4 == "I dag 20:30");
    p = match_picture(a[0], o, at("2026-12-29T23:30:00Z"), clk);
    CHECK(p.t2 == "20:00" && p.t4 == "I dag 20:30");
    p = match_picture(a[0], o, at("2026-12-30T19:29:30Z"), clk);
    CHECK(p.t2 == "1" && p.leave == 1 && p.c4 == RED);
    p = match_picture(a[0], o, at("2026-12-30T18:30:00Z"), clk);
    CHECK(p.t2 == "60" && p.leave == 60 && p.c4 == GREEN);
    p = match_picture(a[0], o, at("2026-12-30T19:30:00Z"), clk);
    CHECK(p.t2 == "LIVE" && p.t4 == "startet 20:30" && p.leave == 0);
    p = match_picture(a[2], o, at("2026-12-28T12:00:00Z"), clk);
    CHECK(p.t2 == "9" && p.t4 == "6.1. 21:00");
    Event day{from_local(o.tz, days_from_1970(2026, 12, 28) * 86400), true, "Cup", ""};
    p = match_picture(day, o, at("2026-12-28T12:00:00Z"), clk);
    CHECK(p.t2.empty() && p.t4 == "I dag" && !on_now(day, at("2026-12-28T12:00:00Z")));
    p = fixtures_picture(matches({&a}, o.tz, at("2026-12-28T12:00:00Z")), o, clk);
    CHECK(p.rows.size() == 3 && p.rows[0].time == "30.12." && p.rows[0].route == "Fulham (B)" && p.rows[0].in == "20:30" && p.rows[1].route == "Leeds (H)");
    p = fixtures_picture(all, o, clk);
    CHECK(p.rows.size() == 4 && p.rows[0].route == "Fulham–Arsenal" && p.rows[0].in.empty() && p.rows[3].route == "Glimt–Atlético");
    {  // the channel, for those who have ticked it
      std::string ics = "BEGIN:VCALENDAR\nBEGIN:VEVENT\nDTSTART:20270102T150000Z\nSUMMARY:Arsenal - Ipswich Town\nDESCRIPTION:Premier League\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270120T200000Z\nSUMMARY:Real Betis vs Arsenal (A)\nDESCRIPTION:UEFA Champions League | Matchweek 7\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270121T200000Z\nSUMMARY:A - B\nDESCRIPTION:FA Cup\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270122T200000Z\nSUMMARY:A - B\nDESCRIPTION:Premier League 2\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270123T200000Z\nSUMMARY:A - B\nEND:VEVENT\nEND:VCALENDAR\n";
      time_t now = at("2027-01-02T12:00:00Z");
      CalendarReader k("", o.tz, now);
      CHECK(k.feed(ics.data(), ics.size()) && k.finish() && k.out.size() == 5);
      Config x = o;
      auto tv = [&](int i) { return match_picture(k.out[i], x, now, clk).tv; };
      for (int i = 0; i < 5; i++) CHECK(tv(i).empty());
      x.tv = 3;
      CHECK(tv(0) == "Viaplay" && tv(1) == "TV 2" && tv(2) == "Viaplay / TV 2" && tv(3).empty() && tv(4).empty());
      x.tv = 1;
      CHECK(tv(0) == "Viaplay" && tv(1).empty() && tv(2) == "Viaplay");
      x.tv = 2;
      CHECK(tv(0).empty() && tv(1) == "TV 2" && tv(2) == "TV 2");
      x.tv = 3;
      Score over;
      over.state = Score::DONE, over.h = 2, over.a = 0;
      CHECK(match_picture(k.out[0], x, k.out[0].at + 600, clk).tv == "Viaplay" && match_picture(k.out[0], x, k.out[0].at + 6600, clk, &over).tv.empty());
      k.out[0].at = TV_CHECKED_UNTIL;  // nobody has checked the next season yet
      CHECK(tv(0).empty());
      Config y, z;
      CHECK(read_config(config_json(x), y) && y.tv == 3 && read_config("{}", z) && z.tv == 0 && read_config(R"({"tv":9})", z) && z.tv == 3);
    }
    o.clock12 = true;
    CHECK(short_date(days_from_1970(2026, 12, 30), o) == "12/30");
    // a match stays while it's on, and a repeat gets its next date as well
    std::string body = "BEGIN:VCALENDAR\nBEGIN:VEVENT\nDTSTART:20261228T110000Z\nRRULE:FREQ=WEEKLY\nSUMMARY:X\nEND:VEVENT\nEND:VCALENDAR\n";
    CalendarReader r("", o.tz, at("2026-12-28T12:00:00Z"), EVENT_ON), r0("", o.tz, at("2026-12-28T12:00:00Z"));
    CHECK(r.feed(body.data(), body.size()) && r.finish() && r.out.size() == 2 && r.out[0].at == at("2026-12-28T11:00:00Z") && r0.feed(body.data(), body.size()) && r0.finish() && r0.out.size() == 1);
    CHECK(next_event(r.out, o.tz, at("2026-12-29T12:00:00Z")) == &r.out[1]);  // the city bus looks ahead only
    Config c, c2;
    CHECK(read_config(R"({"mode":1,"trips":[]})", c) && c.mode == FOOTBALL && read_config(config_json(c), c2) && c2.mode == FOOTBALL && read_config("{}", c) && c.mode == CITY);
    std::string raw;
    CHECK(base64_read("AAECAwQF", raw) && raw == std::string("\0\1\2\3\4\5", 6) && base64_read("/+8=", raw) && raw == "\xff\xef" && !base64_read("a b", raw) && base64_read("", raw) && raw.empty());
  }
  // scores and tables
  {
    auto at = [](const char *x) { return parse_time(x); };
    CHECK(plain_letters("Bodø/Glimt ÅTLÉTICO ß") == "bodo/glimt atletico s");
    CHECK(same_club("Bodø/Glimt", "FK Bodø/Glimt Bodø/Glimt") > 3 && same_club("Wolves", "Wolverhampton Wanderers FC Wolverhampton") == 0 && same_club("Atlético Madrid", "Club Atlético de Madrid Atleti") > 3 && same_club("Arsenal", "Chelsea FC") == 0);
    std::string json = R"({"filters":{},"matches":[
      {"area":{"name":"England"},"utcDate":"2026-12-30T19:30:00Z","status":"IN_PLAY","minute":63,"score":{"winner":null,"fullTime":{"home":1,"away":2},"halfTime":{"home":1,"away":0}},"homeTeam":{"id":1,"name":"Fulham FC","shortName":"Fulham"},"awayTeam":{"id":2,"name":"Arsenal FC","shortName":"Arsenal"}},
      {"utcDate":"2026-12-30T19:30:00Z","status":"PAUSED","minute":"45","score":{"fullTime":{"home":0,"away":0}},"homeTeam":{"name":"Manchester City FC","shortName":"Man City"},"awayTeam":{"name":"Leeds United FC","shortName":"Leeds United"}},
      {"utcDate":"2026-12-30T19:30:00Z","status":"TIMED","minute":null,"score":{"fullTime":{"home":null,"away":null}},"homeTeam":{"name":"Manchester United FC","shortName":"Man United"},"awayTeam":{"name":"Newcastle United FC","shortName":"Newcastle"}}],"resultSet":{"count":3}})";
    std::vector<Score> s;
    CHECK(scores_read(json, s) && s.size() == 3 && s[0].text() == "1-2" && s[0].minute == 63 && s[1].state == Score::BREAK && s[1].minute == 45 && !s[2].known());
    auto ev = [&](const char *t, const char *when = "2026-12-30T19:30:00Z") { return Event{at(when), false, t, ""}; };
    CHECK(score_of(ev("Fulham vs Arsenal (A)"), s) == &s[0] && score_of(ev("Manchester City - Leeds"), s) == &s[1] && score_of(ev("Man United vs Newcastle"), s) == &s[2] && score_of(ev("Man City v Leeds United"), s) == &s[1]);
    CHECK(!score_of(ev("Fulham vs Arsenal", "2026-12-31T19:30:00Z"), s) && !score_of(ev("Brann - Viking"), s) && !score_of(ev("Concert"), s) && !score_of(ev("United vs City"), s));
    CHECK(!scores_read(std::string("{\"message\":\"no\"}"), s) && !scores_read(std::string("<html>"), s) && !scores_read(std::string(""), s));
    CHECK(scores_read(std::string("{\"matches\":[]}"), s) && s.empty());
    std::string tj = "{\"standings\":[{\"type\":\"HOME\",\"table\":[{\"position\":1,\"points\":9,\"team\":{\"name\":\"X\"}}]},{\"type\":\"TOTAL\",\"table\":[";
    const char *clubs[] = {"Manchester City", "Liverpool", "Chelsea", "Everton", "Brighton", "Leeds United", "Arsenal"};
    for (int i = 0; i < 7; i++) tj += std::string(i ? "," : "") + "{\"position\":" + std::to_string(i + 1) + ",\"playedGames\":17,\"points\":" + std::to_string(40 - i) + ",\"form\":null,\"team\":{\"id\":1,\"name\":\"" + clubs[i] + " FC\",\"shortName\":\"" + clubs[i] + "\"}}";
    tj += "]}]}";
    std::vector<TableRow> t;
    CHECK(table_read(tj, t) && t.size() == 7 && t[0].name == "Manchester City" && t[6].points == 34 && t[6].played == 17);
    Config o;
    auto table_of = [](const std::vector<TableRow> &t, const char *club, bool around, const Config &o) { return table_picture(t, {{club, true}}, around ? club : "", o); };
    auto p = table_of(t, "Arsenal", true, o);
    CHECK(p.rows.size() == 5 && p.rows[0].time == "3" && p.rows[4].route == "Arsenal" && p.rows[4].c_time == YELLOW && p.rows[3].c_time != YELLOW);
    p = table_of(t, "Arsenal", false, o);
    o.club = 1;
    CHECK(table_of(t, "Arsenal", true, o).rows[4].c_route == RED);
    o.club = 0;
    {
      Config k, k2;
      CHECK(read_config(R"({"club":1})", k) && k.club == 1 && read_config(config_json(k), k2) && k2.club == 1 && read_config(R"({"club":99})", k) && k.club == 5 && read_config("{}", k) && k.club == 0);
    }
    {  // several clubs
      Event x1{1000, false, "Viking - Brann", ""}, x2{2000, false, "Molde - Viking", ""}, y1{1500, false, "Fulham - Arsenal", ""}, y2{2500, false, "Arsenal - Leeds", ""}, z{1700, false, "Club Brugge - Bodø/Glimt", ""};
      std::vector<Match> two{{&x1, 1}, {&y1, 0}, {&z, 2}, {&x2, 1}, {&y2, 0}};
      CHECK(calendar_club(two, 0) == "Arsenal" && calendar_club(two, 1) == "Viking" && calendar_club(two, 2).empty() && calendar_club(two, 2, "https://x/fixtures/bodo-glimt.ics") == "Bodø/Glimt" && calendar_club(two, 3, "https://x/fixtures/a.ics").empty());
      std::vector<Club> clubs{{"Arsenal", true}, {"Viking", false}, {"Leeds", false}};
      auto in = table_clubs(clubs, t);
      CHECK(in.size() == 2 && in[0].main && in[1].name == "Leeds" && table_clubs(clubs, {}).empty());
      auto pages = table_pages(4, t, in);
      CHECK(pages.size() == 2 && pages[0].table == 4 && pages[0].around.empty() && pages[1].around == "Arsenal" && table_pages(0, {}, in).empty());
      o.club = 1;
      auto q = table_picture(t, in, "Arsenal", o, league_name("CL"));
      o.club = 0;
      CHECK(q.t1 == "Champions League" && q.rows[4].c_route == RED && q.rows[3].c_route == YELLOW && q.rows[2].c_route == 0xC8C8C8);
      CHECK(both_clubs("Club Brugge", "Bodø/Glimt") == "Brugge–Bodø/Glimt" && both_clubs("Viking", "Shakhtar Donetsk") == "Viking–Shakhtar" && both_clubs("Fulham", "Arsenal") == "Fulham–Arsenal" && both_clubs("Arsenal", "Crystal Palace") == "Arsenal–Palace" && both_clubs("1. FC Köln", "SV Werder Bremen") == "1. FC Köln–Bremen");
      // the big match: the main club, unless another one plays first within a day
      CHECK(headline(two, 900) == &two[1] && headline({}, 0) == nullptr);
      Event far{1000000, false, "Arsenal - Leeds", ""}, soon{900000, false, "Viking - Brann", ""};
      std::vector<Match> d{{&soon, 1}, {&far, 0}};
      CHECK(headline(d, 700000) == &d[1] && headline(d, 850000) == &d[0] && headline(d, 903000) == &d[0] && headline(d, 999000) == &d[1] && headline({{&soon, 1}}, 0)->calendar == 1);
      auto l = leagues_of("PL,CL,PL,,x,BL1,SA");
      CHECK(l.size() == 3 && l[1] == "CL" && l[2] == "BL1" && leagues_of("").empty());
      auto u = t;
      CHECK(!table_over("CL", {}) && table_over("CL", u) && !table_over("PL", u));
      u[3].played = 7;
      CHECK(!table_over("CL", u));
      auto clk = [](time_t x) { return iso_utc(x).substr(11, 5); };
      Followed f1{x1, 1, {}}, f2{y1, 0, {}};
      f2.score.h = 1, f2.score.a = 2, f2.score.state = Score::PLAY;
      auto w = today_picture({f1, f2}, o, clk);
      CHECK(w.rows.size() == 2 && w.rows[0].time == "00:16" && w.rows[1].time == "1-2" && w.rows[1].c_time == RED && w.rows[1].route == "Fulham–Arsenal" && f2.open(9000) && !f2.open(20000));
      o.hide = true;
      CHECK(today_picture({f2}, o, clk).rows[0].time == "00:25");
      o.hide = false;
      CHECK(match_picture(y1, o, 1500 + 8000, clk, &f2.score).t2 == "1-2" && fixtures_picture({{&y1, 0}, {&y2, 0}}, o, clk, "Arsenal").rows[0].route == "Fulham (A)");
    }
    CHECK(p.rows[0].time == "1" && p.rows[4].time == "5" && table_of({}, "", true, o).rows.empty() && table_of(t, "Manchester City", true, o).rows[0].c_time == YELLOW);
    auto clk = [](time_t x) { return iso_utc(x).substr(11, 5); };
    Event e = ev("Fulham vs Arsenal (A)");
    scores_read(json, s);
    p = match_picture(e, o, e.at + 3900, clk, &s[0]);
    CHECK(p.t2 == "1-2" && p.t3 == "63'" && p.c4 == RED && match_picture(e, o, e.at + 3900, clk).t2 == "LIVE" && match_picture(e, o, e.at + 3900, clk, &s[2]).t2 == "LIVE" && match_picture(e, o, e.at + 3000, clk, &s[1]).t3 == "Half-time");
    s[0].state = Score::DONE;
    CHECK(match_picture(e, o, e.at + 7000, clk, &s[0]).t3 == "Full time" && result_picture(e, s[0], o).t2 == "1-2");
    {
      Score none, play, half, done;
      play.state = Score::PLAY, play.h = 1, play.a = 1;
      half = play, half.state = Score::BREAK, done = play, done.state = Score::DONE;
      auto pl = [&](const Score *x, int minutes) { return played(e, x, e.at + minutes * 60); };
      Score p_none = s[0]; p_none.state = Score::PLAY, p_none.minute = 0;
      Score p_rest = p_none; p_rest.state = Score::BREAK;
      Score p_end = p_none; p_end.state = Score::DONE;
      CHECK(pl(nullptr, 0) == 0 && pl(nullptr, 20) == 20 && pl(nullptr, 50) == 45 && pl(nullptr, 62) == 45 && pl(nullptr, 80) == 63 && pl(nullptr, 115) == 90);
      CHECK(pl(&p_none, 50) == 45 && pl(&p_none, 90) == 73 && pl(&p_rest, 66) == 45 && pl(&p_end, 100) == 90);
      p_none.minute = 63;
      CHECK(pl(&p_none, 90) == 63);
      auto ph = [&](const Score *x, int minutes) { return phase_of(e, x, e.at + minutes * 60); };
      CHECK(ph(nullptr, -1) == Phase::NONE && ph(nullptr, 0) == Phase::PLAY && ph(nullptr, 46) == Phase::PLAY && ph(nullptr, 47) == Phase::BREAK && ph(nullptr, 61) == Phase::BREAK && ph(nullptr, 62) == Phase::PLAY && ph(nullptr, 112) == Phase::NONE && ph(&none, 50) == Phase::BREAK);
      CHECK(ph(&play, 50) == Phase::PLAY && ph(&play, 150) == Phase::PLAY && ph(&half, 44) == Phase::BREAK && ph(&done, 100) == Phase::NONE);
      Score more = play;
      more.a = 2;
      CHECK(goal_in(play, more) == -1 && goal_in(more, play) == 0 && goal_in(none, play) == 0 && goal_in(play, play) == 0);
      more = play, more.h = 2;
      CHECK(goal_in(play, more) == 1);
      // An early goal, before the service has told anything else than that the match is to be played
      Score soon = play, early = play;
      soon.state = Score::BEFORE, soon.at = early.at = 1000, soon.h = soon.a = -1, early.h = 1, early.a = 0;
      Score late = early, other = soon;
      late.state = Score::DONE, other.at += 3600;
      CHECK(goal_in(soon, early) == 1 && goal_in(Score{}, early) == 0 && goal_in(soon, late) == 0 && goal_in(other, early) == 0);
      early.h = 0, early.a = 1;
      CHECK(goal_in(soon, early) == -1);
      Config c1;
      c1.language = 1, c1.club = 1;
Picture g = goal_picture(e, c1, more, 1, true, true);
      CHECK(g.goal && g.lit && g.t2 == "2-1" && g.t3 == "MÅL!" && g.c5 == RED && goal_picture(e, c1, more, 1, false, true).c5 == WHITE);
      // The other matches in the league
      auto day = [](const char *a, const char *b, const char *c) {
        std::string m;
        auto add = [&](const char *code, const char *h, const char *w, const char *at, const std::string &x) { m += std::string(m.empty() ? "" : ",") + R"({"competition":{"code":")" + code + R"("},"utcDate":")" + at + R"(","homeTeam":{"name":")" + h + R"( FC","shortName":")" + h + R"("},"awayTeam":{"name":")" + w + R"( FC","shortName":")" + w + R"("},)" + x + "}"; };
        add("PL", "Fulham", "Arsenal", "2026-12-30T19:30:00Z", a);
        add("PL", "Leeds", "Everton", "2026-12-30T19:30:00Z", b);
        add("SA", "Roma", "Lazio", "2026-12-30T19:30:00Z", b);
        add("PL", "Chelsea", "Sunderland", "2026-12-30T21:00:00Z", c);
        std::vector<Score> all;
        scores_read(R"({"matches":[)" + m + "]}", all);
        return all;
      };
      auto goals = [](const char *state, int h, int w) { return std::string(R"("status":")") + state + R"(","score":{"fullTime":{"home":)" + std::to_string(h) + R"(,"away":)" + std::to_string(w) + "}}"; };
      const char *wait = R"("status":"TIMED")";
      std::vector<Score> kept;
      time_t kick = parse_time("2026-12-30T19:30:00Z"), later = kick + 1800;
      Event own;
      own.title = "Fulham - Arsenal", own.at = kick;
      std::string zero = goals("IN_PLAY", 0, 0), one = goals("IN_PLAY", 0, 1), end = goals("FINISHED", 0, 1);
      CHECK(!league_live(kept, later) && league_news(kept, day(wait, wait, wait), {"PL"}, {own}, kick - 60).empty() && kept.size() == 2 && !league_live(kept, kick - 60) && league_live(kept, later) && league_pages(kept, o, later).empty());
      CHECK(league_news(kept, day(zero.c_str(), zero.c_str(), wait), {"PL"}, {own}, later).empty());
      {
        std::vector<Score> fresh;
        league_news(fresh, day(wait, wait, wait), {"PL"}, {own}, kick - 60);
        CHECK(league_news(fresh, day(wait, one.c_str(), wait), {"PL"}, {own}, later).size() == 1);
      }
      auto hit = league_news(kept, day(one.c_str(), one.c_str(), wait), {"PL"}, {own}, later);
      CHECK(hit.size() == 1 && hit[0].side == -1 && hit[0].event.title == "Leeds - Everton" && hit[0].score.text() == "0-1" && !hit[0].followed);
Picture lg = goal_picture(hit[0].event, c1, hit[0].score, hit[0].side, false, false);
      CHECK(lg.goal && !lg.lit && lg.t2 == "0-1" && lg.t4 == "Everton" && lg.c5 == C_BLUE);
      c1.club = 0;
      CHECK(goal_picture(hit[0].event, c1, hit[0].score, hit[0].side, true, true).c5 == C_BLUE);
      CHECK(club_colour("Nottingham", 1) == C_RED && club_colour("Man City", 1) == C_SKY && club_colour("Man United", 1) == C_RED && club_colour("Newcastle", 1) == C_WHITE && club_colour("Wolves", 1) == C_YELLOW && club_colour("Atleti", 1) == C_RED && club_colour("Barça", 1) == 0xB01E4F && club_colour("Real Madrid", 1) == C_WHITE && club_colour("Sheffield Wed", 1) == C_BLUE && club_colour("Test FC", 1) == 1 && ink_on(C_YELLOW) == 0 && ink_on(C_RED) && ink_on(C_BLUE));
      c1.club = 1;
      auto pages = league_pages(kept, c1, later);
      CHECK(pages.size() == 1 && pages[0].t1 == league_name("PL") && pages[0].rows.size() == 1 && pages[0].rows[0].time == "0-1" && pages[0].rows[0].route == "Leeds–Everton" && pages[0].rows[0].c_time == RED);
      {
        std::vector<TableRow> t{{1, 40, 18, "Arsenal", "Arsenal FC Arsenal"}, {2, 38, 18, "Everton", "Everton FC Everton"}, {3, 37, 18, "Leeds", "Leeds United FC Leeds"}, {4, 30, 18, "Chelsea", "Chelsea FC Chelsea"}};
        Places places;
        auto near = [&](const char *club, int many, bool quiet, time_t at) { return rival_matches(kept, "PL", t, club, many, quiet, at, places); };
        auto r = near("Arsenal", 1, false, later);
        CHECK(r.size() == 1 && r[0].row == 1 && rival_picture(r[0], t, "Arsenal", c1, later, clk).t4 == "2. Everton (-2)" && rival_picture(r[0], t, "Arsenal", c1, later, clk).t2 == "0-1");
        CHECK(near("Arsenal", 2, false, later).size() == 1 && near("Arsenal", 0, true, later).empty() && near("Sunderland", 2, false, later).empty() && rival_matches(kept, "CL", t, "Arsenal", 2, false, later, places).empty() && near("Arsenal", 2, false, kick - 1801).empty());
        CHECK(near("Leeds", 1, false, later).size() == 1 && near("Leeds", 1, false, later)[0].row == 1);
        // Chelsea is far away, and only comes with "all" or on a quiet day. Half an hour before the start is early enough
        time_t before = parse_time("2026-12-30T20:40:00Z");
        r = near("Arsenal", 20, false, before);
        CHECK(near("Arsenal", 2, false, before).size() == 1 && r.size() == 2 && r[1].row == 3 && rival_picture(r[1], t, "Arsenal", c1, before, clk).t2 == "20" && rival_picture(r[1], t, "Arsenal", c1, before, clk).leave == 20 && near("Arsenal", 2, true, before).size() == 2 && near("Arsenal", 20, false, parse_time("2026-12-30T20:29:00Z")).size() == 1);
        {
          // The service says nothing about Leeds - Everton all evening
          std::vector<Score> silent;
          league_news(silent, day(wait, wait, wait), {"PL"}, {own}, kick - 60);
          std::erase_if(silent, [&](const Score &x) { return x.at != kick; });
          auto q = [&](time_t at) { return rival_matches(silent, "PL", t, "Arsenal", 2, true, at, places); };
          auto r2 = q(later);
          CHECK(r2.size() == 1 && rival_picture(r2[0], t, "Arsenal", c1, later, clk).t2 == "LIVE" && q(kick + 3 * 3600).empty());
        }
        Config five;
        CHECK(five.rivals == 2 && read_config(R"({"rivals":99})", five) && five.rivals == 20 && read_config(config_json(five), five) && five.rivals == 20 && read_config("{}", five) && five.rivals == 2);
      }
      CHECK(league_news(kept, day(end.c_str(), end.c_str(), wait), {"PL"}, {own}, later + 5400).empty() && !league_live(kept, later + 5300 - 1800) && league_pages(kept, c1, later + 5400).size() == 1 && league_pages(kept, c1, kick + 4 * 3600).empty());
      {
        // The service is silent, and the project's own list has the result
        std::vector<Score> quiet;
        league_news(quiet, day(wait, wait, wait), {"PL"}, {own}, kick - 60);
        std::vector<Result> list;
        CHECK(read_results(R"({"results":[["2026-12-30T19:30:00Z","Leeds","Everton","3-0"],["2026-12-30T21:00:00Z","Man City","Hull City","1-1"],["x","A","B","1-0"],["2026-12-30T19:30:00Z","Fulham","Arsenal","?"]]})", list) && list.size() == 2 && !read_results("no", list) && list.size() == 2);
        CHECK(use_results(quiet, list, kick + 7100) == 0 && use_results(quiet, list, kick + 7300) == 1 && use_results(quiet, list, kick + 7300) == 0);
        auto shown = league_pages(quiet, c1, kick + 7300);
        CHECK(shown.size() == 1 && shown[0].rows.size() == 1 && shown[0].rows[0].time == "3-0");
        // The service still says that it hasn't started, and that changes nothing
        CHECK(league_news(quiet, day(wait, wait, wait), {"PL"}, {own}, kick + 7400).empty() && league_pages(quiet, c1, kick + 7400).size() == 1);
      }
      CHECK(league_news(kept, day(end.c_str(), end.c_str(), wait), {"CL"}, {own}, later).empty() && kept.empty());
      bool only[SHOWS]{};
      only[SHOW_LEAGUE] = true;
      int seen = 0;
      for (int i = 0; i < 18; i++) seen += turn_of(o, only, i).what == SHOW_LEAGUE;
      CHECK(seen == 9);
      CHECK(read_config("{}", c1) && c1.match_only && read_config(R"({"matchOnly":false})", c1) && !c1.match_only && read_config(config_json(c1), c1) && !c1.match_only);
    }
    CHECK(safe_key("0123456789abcdef0123456789abcdef") && !safe_key("") && !safe_key("0123456789abcdef\r\nX: y") && safe_league("PL") && safe_league("BL1") && !safe_league("../x") && !safe_league(""));
    Config c, c2;
    CHECK(read_config(R"({"league":"PL","hide":true})", c) && c.league == "PL" && c.hide && read_config(config_json(c), c2) && c2.league == "PL" && c2.hide && read_config(R"({"league":"PL,CL"})", c2) && c2.league == "PL,CL" && read_config(R"({"league":"a/b"})", c) && c.league.empty() && !c.hide);
  }
  // calendars
  {
    TimeZone oslo;
    auto at = [](const char *x) { return parse_time(x); };
    CHECK(from_local(oslo, at("2026-12-30T20:30:00Z")) == at("2026-12-30T19:30:00Z") && from_local(oslo, at("2026-07-01T20:30:00Z")) == at("2026-07-01T18:30:00Z"));
    CHECK(to_local(oslo, at("2027-03-28T00:59:00Z")) == at("2027-03-28T01:59:00Z") && to_local(oslo, at("2027-03-28T01:00:00Z")) == at("2027-03-28T03:00:00Z"));
    CHECK(to_local(oslo, at("2027-10-31T00:59:00Z")) == at("2027-10-31T02:59:00Z") && to_local(oslo, at("2027-10-31T03:00:00Z")) == at("2027-10-31T04:00:00Z"));
    CHECK(weekday_of(days_from_1970(2026, 12, 30)) == 3 && weekday_of(0) == 4);
    TimeZone sydney;
    sydney.std = 600, sydney.dst = 660;
    int a[] = {10, 1, 0, 7200}, b[] = {4, 1, 0, 10800};
    std::copy(a, a + 4, sydney.start), std::copy(b, b + 4, sydney.end);
    CHECK(offset_for_local(sydney, at("2026-12-30T12:00:00Z")) == 660 && offset_for_local(sydney, at("2026-07-30T12:00:00Z")) == 600);
    // links
    CHECK(calendar_url(" webcal://a.b/c.ics\n") == "https://a.b/c.ics" && calendar_url("https://a.b/c?x=1&y=%20") == "https://a.b/c?x=1&y=%20" && calendar_url("HTTP://a.b/cde") == "HTTP://a.b/cde");
    CHECK(calendar_url("ftp://a.b/c.ics") == "" && calendar_url("javascript:alert(1)//") == "" && calendar_url("https://a.b/c d") == "" && calendar_url("https://a.b/\"x") == "" && calendar_url("https://" + std::string(400, 'a')) == "");
    CHECK(calendar_text("\xE2\x9A\xBD\xEF\xB8\x8F Bod\xC3\xB8/Glimt - Atl\xC3\xA9tico\\, Madrid\\nx", 90) == "Bod\xC3\xB8/Glimt - Atl\xC3\xA9tico, Madrid x" && calendar_text("\xF0\x9F\x8E\x82 Ola", 90) == "Ola");
    auto read = [&](std::string body, const char *now, const char *filter = "", size_t piece = 1000, bool *fine = nullptr) {
      body = "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nBEGIN:VTIMEZONE\r\nBEGIN:STANDARD\r\nDTSTART:19701025T030000\r\nEND:STANDARD\r\nEND:VTIMEZONE\r\n" + body + "END:VCALENDAR\r\n";
      CalendarReader r(filter, oslo, at(now));
      for (size_t i = 0; i < body.size(); i += piece) r.feed(body.data() + i, std::min(piece, body.size() - i));
      bool ok = r.finish();
      if (fine) *fine = ok;
      return r.out;
    };
    auto ev = [](const std::string &start, const char *title, const std::string &more = "") { return "BEGIN:VEVENT\r\nDTSTART" + start + "\r\nSUMMARY:" + title + "\r\n" + more + "END:VEVENT\r\n"; };
    std::string games = ev(":20270128T200000Z", "Napoli - Viking", "DESCRIPTION:https://x/1\\nChampions League\r\n") + ev(":20270120T200000Z", "Viking - PSV", "DESCRIPTION:https://x/1\\nChamp\r\n ions League\r\nBEGIN:VALARM\r\nDTSTART:20200101T000000Z\r\nDESCRIPTION:Cup\r\nEND:VALARM\r\n") +
                        ev(":20270113T200000Z", "Viking - KFUM", "DESCRIPTION:Cup\r\n") + ev(":20261213T200000Z", "Old") + ev(":20270114T200000Z", "Off", "STATUS:CANCELLED\r\n");
    for (size_t piece : {1u, 7u, 64u, 9999u}) {
      bool fine = false;
      auto o = read(games, "2027-01-10T12:00:00Z", "champions league", piece, &fine);
      CHECK(fine && o.size() == 2 && o[0].title == "Viking - PSV" && o[0].at == at("2027-01-20T20:00:00Z") && o[1].title == "Napoli - Viking");
      CHECK(read(games, "2027-01-10T12:00:00Z", "", piece).size() == 3);
    }
    auto o = read(games, "2027-01-14T12:00:00Z", "Champions");
    CHECK(next_event(o, oslo, at("2027-01-13T12:00:00Z")) == nullptr && next_event(o, oslo, at("2027-01-14T12:00:00Z")) == &o[0] && next_event(o, oslo, at("2027-01-20T20:00:01Z")) == nullptr && next_event(o, oslo, at("2027-01-22T12:00:00Z")) == &o[1]);
    // zones
    o = read(ev(";TZID=Europe/London:20261230T193000", "Fulham vs Arsenal (A)"), "2026-12-28T12:00:00Z");
    CHECK(o.size() == 1 && o[0].at == at("2026-12-30T19:30:00Z"));
    o = read(ev(";TZID=\"Europe/Oslo\":20270701T180000", "X"), "2026-12-28T12:00:00Z");
    CHECK(o.size() == 1 && o[0].at == at("2027-07-01T16:00:00Z"));
    o = read(ev(";TZID=America/New_York:20270701T180000", "X"), "2026-12-28T12:00:00Z");
    CHECK(o.size() == 1 && o[0].at == at("2027-07-01T22:00:00Z"));
    o = read(ev(":20270701T180000", "X"), "2026-12-28T12:00:00Z");
    CHECK(o.size() == 1 && o[0].at == at("2027-07-01T16:00:00Z"));
    // all day, also today
    o = read(ev(";VALUE=DATE:20261228", "Paper") + ev(";VALUE=DATE:20261227", "Glass"), "2026-12-28T21:00:00Z");
    CHECK(o.size() == 1 && o[0].all_day && o[0].title == "Paper" && next_event(o, oslo, at("2026-12-28T21:00:00Z")) == &o[0] && next_event(o, oslo, at("2026-12-28T23:30:00Z")) == nullptr);
    // repeats
    auto first = [&](const std::string &start, const char *rule, const char *now, const std::string &more = "") {
      auto x = read(ev(start, "R", std::string("RRULE:") + rule + "\r\n" + more), now);
      return x.empty() ? std::string("-") : iso_utc(x[0].at);
    };
    CHECK(first(";VALUE=DATE:19800229", "FREQ=YEARLY", "2026-12-28T12:00:00Z") == "-");  // the next one is more than 400 days ahead
    CHECK(first(";VALUE=DATE:19800105", "FREQ=YEARLY", "2026-12-28T12:00:00Z") == "2027-01-04T23:00:00Z");
    CHECK(first(";VALUE=DATE:20200101", "FREQ=WEEKLY;INTERVAL=2", "2026-12-28T12:00:00Z") == "2027-01-05T23:00:00Z");
    CHECK(first(";TZID=Europe/Oslo:20260105T180000", "FREQ=WEEKLY;BYDAY=MO,TH", "2026-12-28T18:00:00Z") == "2026-12-31T17:00:00Z");
    CHECK(first(";TZID=Europe/Oslo:20260105T180000", "FREQ=WEEKLY;BYDAY=MO,TH", "2026-12-28T18:00:00Z", "EXDATE;TZID=Europe/Oslo:20261231T180000\r\n") == "2027-01-04T17:00:00Z");
    CHECK(first(";TZID=Europe/Oslo:20260105T180000", "FREQ=WEEKLY;UNTIL=20261201T000000Z", "2026-12-28T18:00:00Z") == "-");
    CHECK(first(";TZID=Europe/Oslo:20261207T180000", "FREQ=WEEKLY;COUNT=5", "2026-12-28T18:00:00Z") == "2027-01-04T17:00:00Z" && first(";TZID=Europe/Oslo:20261207T180000", "FREQ=WEEKLY;COUNT=4", "2026-12-28T18:00:00Z") == "-");
    CHECK(first(";TZID=Europe/Oslo:20260131T180000", "FREQ=MONTHLY", "2027-02-01T18:00:00Z") == "2027-03-31T16:00:00Z");
    CHECK(first(";TZID=Europe/Oslo:20260101T180000", "FREQ=DAILY;INTERVAL=3", "2026-12-28T18:00:00Z") != "-");
    CHECK(first(";TZID=Europe/Oslo:20260113T180000", "FREQ=MONTHLY;BYDAY=2TU", "2026-12-28T18:00:00Z") == "-");
    // not calendars
    CalendarReader r("", oslo, at("2026-12-28T12:00:00Z"));
    CHECK(!r.feed("<!doctype html>\n<html>\n", 23) && !r.finish());
    CalendarReader r2("", oslo, 0);
    CHECK(!r2.finish());
    srand(1);
    for (int k = 0; k < 3000; k++) {  // broken files must never crash or hang
      std::string x = "BEGIN:VCALENDAR\n" + games + ev(":20260105T180000", "R", "RRULE:FREQ=WEEKLY;BYDAY=MO;INTERVAL=0\nEXDATE:,,20\n");
      for (int i = 0; i < 12; i++) x[17 + rand() % (x.size() - 17)] = (char) (rand() % 256);
      CalendarReader q("", oslo, at("2026-12-28T12:00:00Z"));
      q.feed(x.data(), x.size());
      q.finish();
      CHECK(q.out.size() <= 6);
    }
    // settings
    Config k, k2;
    CHECK(read_config(R"({"trips":[],"calendars":[{"url":"webcal://a.b/c.ics","filter":"Champions League"},{"url":"nonsense"},{"url":"https://a.b/2"},{"url":"https://a.b/3"},{"url":"https://a.b/4"}]})", k) && k.calendars.size() == 4 && k.calendars[0].url == "https://a.b/c.ics" && k.calendars[0].filter == "Champions League");
    CHECK(read_config(config_json(k), k2) && k.calendars == k2.calendars);
    Event e{at("2026-12-30T19:30:00Z"), false, "Fulham vs Arsenal (A)"};
    k.language = 1;
    Picture p = event_picture(e, k, at("2026-12-28T12:00:00Z"), clock_);
    CHECK(p.t1 == "Fulham –\nArsenal" && event_title("Paper") == "Paper" && event_title("A - B - C") == "A - B - C" && event_title("Viking - PSV") == "Viking –\nPSV");
    CHECK(p.t2 == "Onsdag 19:30" && event_picture(e, k, at("2026-12-29T12:00:00Z"), clock_).t2 == "I morgen 19:30" && event_picture(e, k, at("2026-12-30T12:00:00Z"), clock_).t2 == "I dag 19:30");
  }
  // screens that take turns, results from the calendar, timer
  {
    Config o, o2;
    CHECK(read_config("{}", o) && o.show[SHOW_MAIN] == 9 && o.show[SHOW_BUS] == 12 && read_config(R"({"show":[0,0,20,1,99,12,8,-4]})", o) && o.show[0] == 3 && o.show[1] == 0 && o.show[2] == 20 && o.show[3] == 3 && o.show[4] == 24 && o.show[7] == 0);
    CHECK(read_config(config_json(o), o2) && std::equal(o.show, o.show + SHOWS, o2.show));
    o = Config();
    bool have[SHOWS]{}, all[SHOWS];
    std::fill(all, all + SHOWS, true);
    all[SHOW_LEAGUE] = false;
    CHECK(turn_of(o, have, 12345).what == SHOW_MAIN);
    int n[SHOWS]{};
    for (int i = 0; i < 1110; i++) n[turn_of(o, all, 1800000000 / 111 * 111 + i).what]++;
    CHECK(n[SHOW_MAIN] == 540 && n[SHOW_NEWS] == 90 && n[SHOW_TABLE] == 90 && n[SHOW_BUS] == 120 && n[SHOW_PICTURE] == 80 && n[SHOW_RESULT] == 100 && n[SHOW_FIXTURES] == 90 && n[SHOW_EVENT] == 0);
    o.show[SHOW_TABLE] = 0;
    for (int i = 0; i < 300; i++) CHECK(turn_of(o, all, i).what != SHOW_TABLE);
    CHECK(turn_of(o, all, 930).round == 10);
    int longer[SHOWS]{};
    for (int i = 0; i < 960; i++) longer[turn_of(o, all, i, 12).what]++;
    CHECK(longer[SHOW_NEWS] == 120 && longer[SHOW_BUS] == 120);
    o.show[SHOW_NEWS] = 0;
    for (int i = 0; i < 300; i++) CHECK(turn_of(o, all, i, 12).what != SHOW_NEWS);
    CHECK(news_seconds({}) == 0 && news_seconds({{"Saka is back", ""}}) == 5 && news_seconds({{"a", ""}, {std::string(66, 'x'), ""}}) == 9 && news_seconds({{std::string(400, 'x'), ""}}) == 13);
    auto all_news = news_round({{"u", "A", {"a1", "a2", "same"}, 3, true}, {"v", "B", {}, 0, false}, {"w", "C", {"same", "c2"}, 2, true}});
    CHECK(all_news.size() == 4 && all_news[0].title == "a1" && all_news[1].source == "C" && all_news[2].title == "a2" && all_news[3].title == "c2" && news_round({}).empty());
    std::string games = "BEGIN:VCALENDAR\nBEGIN:VEVENT\nDTSTART:20270327T170000Z\nSUMMARY:Norge - England\nX-TINYBUS-SCORE:2-1\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270330T184500Z\nSUMMARY:England - Norge\nX-TINYBUS-SCORE:2-x\nEND:VEVENT\nEND:VCALENDAR\n";
    auto read = [&](const char *now) {
      CalendarReader r("", TimeZone(), parse_time(now), EVENT_ON);
      r.feed(games.data(), games.size());
      r.finish();
      return r.out;
    };
    auto e = read("2027-03-28T10:00:00Z");
    Followed f;
    CHECK(e.size() == 2 && e[0].score == "2-1" && e[1].score.empty() && read("2027-03-29T10:00:00Z").size() == 1);
    CHECK(calendar_result({&e}, TimeZone(), parse_time("2027-03-28T09:00:00Z"), f) && f.score.text() == "2-1" && f.event.title == "Norge - England" && !calendar_result({&e}, TimeZone(), parse_time("2027-03-27T18:00:00Z"), f) && matches({&e}, TimeZone(), parse_time("2027-03-28T10:00:00Z")).size() == 1);
    {
      Followed w;
      w.event.title = "Fulham - Arsenal", w.event.at = parse_time("2026-12-30T19:30:00Z");
      w.score.state = Score::DONE, w.score.h = 1, w.score.a = 2;
      auto t = [&](int minutes) { return w.event.at + minutes * 60; };
      auto until = [&](const char *when) { return result_fresh(w.event, TimeZone(), parse_time(when)); };
      CHECK(until("2026-12-30T23:30:00Z") && until("2026-12-31T10:59:00Z") && !until("2026-12-31T11:00:00Z") && !until("2026-12-30T19:00:00Z"));
      CHECK(win_now(w, "Arsenal", t(121)) && win_now(w, "Arsenal", t(239)) && !win_now(w, "Arsenal", t(240)) && !win_now(w, "Fulham", t(121)) && !win_now(w, "", t(121)) && !win_now(w, "Chelsea", t(121)));
      {
        std::string file = "BEGIN:VCALENDAR\nBEGIN:VEVENT\nDTSTART:20261230T193000Z\nSUMMARY:Fulham - Arsenal\nX-TINYBUS-SCORE:1-2\nX-TINYBUS-GOALS:Bassey 12;Hincapie 20, Tzolis 41\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20270102T150000Z\nSUMMARY:Arsenal - Ipswich Town\nEND:VEVENT\nEND:VCALENDAR\n";
        time_t next_day = parse_time("2026-12-31T08:00:00Z");
        CalendarReader r("", TimeZone(), next_day, EVENT_ON);
        r.feed(file.data(), file.size());
        r.finish();
        CHECK(r.out.size() == 2 && r.out[0].goals == "Bassey 12;Hincapie 20, Tzolis 41" && r.out[1].goals.empty());
        std::string who = scorers(w.event, {&r.out});
        auto p = result_picture(w.event, w.score, o, true, who);
        CHECK(p.t3 == "Bassey 12" && p.t4 == "Hincapie 20, Tzolis 41" && p.t5.find("30") != std::string::npos);
        CHECK(p.own == 0 && result_picture(w.event, w.score, o, true, who, "Arsenal").own == 2 && result_picture(w.event, w.score, o, false, who, "Fulham").own == 1 && result_picture(w.event, w.score, o, false, who, "Chelsea").own == 0);
        CHECK(result_picture(w.event, w.score, o, false, ";Saka 3", "Arsenal").own == 1 && result_picture(w.event, w.score, o, false, ";Saka 3", "Fulham").own == 2 && result_picture(w.event, w.score, o, false, "Bassey 3;", "Arsenal").own == 2);
        p = result_picture(w.event, w.score, o, false, ";Saka 3");
        CHECK(p.t3 == "Saka 3" && p.t4.empty() && !p.t5.empty() && result_picture(w.event, w.score, o, false, ";").t5.empty() && result_picture(w.event, w.score, o).t5.empty());
        auto each = [&](const char *t, bool m) { std::string x; for (auto &o : each_scorer(t, m)) x += "|" + o; return x; };
        CHECK(each("Saka 12, 45 (p), Bruno Fernandes 80", true) == "|Saka 12, 45 (p)|Bruno Fernandes 80" && each("Saka 12, 45 (p), Bruno Fernandes 80", false) == "|Saka|Bruno Fernandes" && each("Rice", false) == "|Rice" && each("", true).empty());
        CHECK(!scorers_missing(r.out, TimeZone(), next_day));
        r.out[0].goals.clear();
        CHECK(scorers_missing(r.out, TimeZone(), next_day) && !scorers_missing(r.out, TimeZone(), next_day + 6 * 3600) && scorers(w.event, {&r.out}).empty());
        r.out[0].score = "0-0";
        CHECK(!scorers_missing(r.out, TimeZone(), next_day));
      }
      CHECK(result_picture(w.event, w.score, o, true).c4 == GREEN && result_picture(w.event, w.score, o).c4 == WHITE);
      w.score.a = 1;
      CHECK(!win_now(w, "Arsenal", t(121)) && !win_now(w, "Fulham", t(121)));
      w.score.h = 3;
      CHECK(win_now(w, "Fulham", t(121)));
      w.score.state = Score::PLAY;
      CHECK(!win_now(w, "Fulham", t(121)));
    }
    auto m = matches({&e}, TimeZone(), parse_time("2027-03-01T10:00:00Z"));
    CHECK(calendar_club(m, 0, "https://x/fixtures/norge.no.ics") == "Norge" && calendar_club(m, 0, "https://x/fixtures/england.no.ics") == "England");
    Timer t;
    auto clk = [](time_t x) { return iso_utc(x).substr(11, 5); };
    t.start(1000, 90, "Pasta");
    CHECK(t.seconds_left(1000) == 90 && t.seconds_left(1001) == 90 && t.seconds_left(2000) == 89 && !t.tick(90999) && timer_picture(t, o, 1000, 1800000000, clk).t2 == "1:30" && timer_picture(t, o, 1000, 1800000000, clk).leave == 360 && timer_picture(t, o, 1000, 1800000000, clk).t1 == "Pasta");
    t.pause(31000);
    CHECK(t.seconds_left(999000) == 60 && !t.tick(999000));
    t.pause(131000);
    CHECK(t.seconds_left(131000) == 60);
    t.add(131000, 60);
    CHECK(t.seconds_left(131000) == 120 && !t.tick(250000) && t.tick(251000) && t.state == Timer::DONE && !t.tick(252000) && timer_picture(t, o, 253000, 0, clk).t2 == "0:02");
    t.add(260000, 60);
    CHECK(t.state == Timer::DOWN && t.name == "Pasta" && t.seconds_left(260000) == 60 && t.tick(320000) && !t.tick(921000) && t.state == Timer::OFF);
    t.start(0, 0, "");
    CHECK(t.state == Timer::UP && timer_picture(t, o, 3723000, 0, clk).t2 == "1:02:03" && timer_picture(t, o, 3723000, 0, clk).t1 == "Stopwatch");
    t.start(0, 600, "");
    t.add(300000, -3600);
    CHECK(t.seconds_left(300000) == 0 && t.tick(300000));
  }
  std::cout << good << " good, " << bad << " bad\n";
  return bad != 0;
}
