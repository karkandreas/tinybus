// Headlines from a news feed that the owner has chosen. Reads RSS and Atom as a stream and keeps only the first titles.
#pragma once
#include "tinybus_scores.h"

namespace tinybus {
inline void add_utf8(std::string &out, uint32_t c) {
  if (c < 0x80) out += (char) c;
  else if (c < 0x800) out += (char) (0xC0 | c >> 6), out += (char) (0x80 | (c & 63));
  else if (c < 0x10000) out += (char) (0xE0 | c >> 12), out += (char) (0x80 | (c >> 6 & 63)), out += (char) (0x80 | (c & 63));
}  // anything above is emoji and the like, which the screen has no letters for
// &amp; &#8217; &#x2019; and the few names that feeds use
inline std::string entities(const std::string &s) {
  static const struct { const char *name; uint32_t c; } NAMES[] = {{"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}, {"nbsp", ' '}, {"rsquo", 0x2019}, {"lsquo", 0x2018}, {"rdquo", 0x201D}, {"ldquo", 0x201C}, {"ndash", 0x2013}, {"mdash", 0x2014}, {"hellip", 0x2026}, {"pound", 0xA3}, {"euro", 0x20AC}};
  std::string out;
  for (size_t i = 0; i < s.size(); i++) {
    size_t e = s[i] == '&' ? s.find(';', i) : std::string::npos;
    if (e == std::string::npos || e - i > 9) {
      out += s[i];
      continue;
    }
    std::string n = s.substr(i + 1, e - i - 1);
    uint32_t c = 0;
    if (n.size() > 1 && n[0] == '#') c = (uint32_t) strtoul(n.c_str() + (n[1] == 'x' || n[1] == 'X' ? 2 : 1), nullptr, n[1] == 'x' || n[1] == 'X' ? 16 : 10);
    else
      for (auto &x : NAMES)
        if (n == x.name) c = x.c;
    if (c == 0) {
      out += s[i];
      continue;
    }
    add_utf8(out, c);
    i = e;
  }
  return out;
}
inline std::string news_text(const std::string &raw, size_t max) {
  std::string s = entities(entities(raw)), out;  // titles are often packed twice
  bool tag = false;
  for (size_t i = 0; i < s.size(); i++) {
    unsigned char c = s[i];
    if (c == '<' && i + 1 < s.size() && (isalpha((unsigned char) s[i + 1]) || s[i + 1] == '/') && s.find('>', i) != std::string::npos) tag = true;
    if (tag) {
      if (c == '>') tag = false;
      continue;
    }
    if (c >= 0xF0) {  // emoji: four bytes
      i += 3;
      continue;
    }
    if (c == 0xC2 && i + 1 < s.size() && (unsigned char) s[i + 1] == 0xA0) c = ' ', i++;
    if (isspace(c)) c = ' ';
    if (c != ' ' || (!out.empty() && out.back() != ' ')) out += (char) c;
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return clean(out.c_str(), max);
}

// A mark from 1 to 10: "Saka 9/10", "Saka gets an 8". Not the 2-1 of a match, a year or a shirt number like 41
inline bool has_mark(const std::string &s) {
  for (size_t i = 0; i < s.size(); i++) {
    if (!isdigit((unsigned char) s[i])) continue;
    size_t e = i;
    while (e < s.size() && isdigit((unsigned char) s[e])) e++;
    int n = e - i > 2 ? 0 : atoi(s.substr(i, e - i).c_str());
    bool score = (i > 0 && (s[i - 1] == '-' || (unsigned char) s[i - 1] >= 0x80)) || (e < s.size() && (s[e] == '-' || (unsigned char) s[e] >= 0x80));
    if (n >= 1 && n <= 10 && !score) return true;
    i = e;
  }
  return false;
}
// Does the headline tell something by itself? "Transfer news" and "Arsenal v Fulham: live" don't, a question seldom does,
// and one that is too long for the screen would lose its end
inline bool tells_something(const std::string &title) {
  if (title.empty()) return false;
  int letters = 0, words = 1;
  for (unsigned char c : title) letters += (c & 0xC0) != 0x80, words += c == ' ';
  if (words < 4 || letters < 20 || letters > 95 || title.find('?') != std::string::npos) return false;
  std::string s = " " + lower(title) + " ";
  // These point to an article instead of telling the news
  for (const char *w : {" how ", " why ", " what ", " who ", " where ", " when ", " which ", " meet ", " inside ", " hvordan ", " hvorfor ", " hva ", " hvem ", " slik ", " her ", " wie ", " warum ", " was ", " wer ", " so ", " c\xC3\xB3mo ", " por qu\xC3\xA9 ", " qu\xC3\xA9 "})
    if (s.rfind(w, 0) == 0) return false;
  for (const char *w : {"photo", "bilder", "gallery", "predict", "ranked", "ranking", "dilemma", "talking point", "big questions", "things we ", "things to ", "lessons from", "preview", "fantasy", "opinion", "column", "in numbers", "in focus", "tickets", "best of ", "'s best ", "\xE2\x80\x99s best ", "of the week", "of the month", "round-up", "roundup", "how to ", "everything you", "all you need", "you need to know", "explained", "post-match", "pre-match", "press conference", "pressekonferanse", "pressekonferenz", "full interview", "interview - ", "interview: ", "intervju: "})
    if (s.find(w) != std::string::npos) return false;
  // "Arsenal v Fulham: live!", but not "I live for these nights"
  for (const char *w : {": live", "\xE2\x80\x93 live", "- live", "| live", " live ", " live! "}) {
    size_t at = s.rfind(w);
    if (at != std::string::npos && (w[0] != ' ' || at + strlen(w) == s.size())) return false;
  }
  // Player ratings are fun when the mark is in the headline, not when one must open the article
  for (const char *w : {"rating", "karakter", "spillerb\xC3\xB8rs", "b\xC3\xB8rsen", "einzelkritik"})
    if (s.find(w) != std::string::npos && !has_mark(title)) return false;
  for (auto &c : s)
    if (strchr(".,:;!()[]\"|/", c)) c = ' ';
  for (const char *w : {" quiz ", " podcast ", " newsletter ", " as it happened ", " in pictures ", " video ", " watch ", " direkte ", " minutt for minutt ", " horoscope ", " liveticker ", " en directo ", " en vivo "})
    if (s.find(w) != std::string::npos) return false;
  return true;
}
// Does the headline name one of the clubs? "Man Utd" is Manchester United, but "City" alone can be anybody
inline bool names_club(const std::string &title, const std::string &club) {
  int sum = 0;
  auto have = words_of(plain_letters(title));
  auto family = [](const std::string &w) { return w == "man" ? std::string("manchester") : w == "utd" ? std::string("united") : w == "spurs" ? std::string("tottenham") : w; };
  for (auto &w : words_of(plain_letters(club))) {
    if (w.size() < 3) continue;
    bool found = false;
    for (auto &x : have) found = found || family(x) == family(w) || (w.size() > 4 && x.rfind(w, 0) == 0);  // "Arsenals"
    if (found) sum += same_club(w, w);
  }
  return sum >= 4;
}
// The owner's own words, with commas between. "Saka, Arteta"
inline bool has_word(const std::string &title, const std::string &words) {
  std::string s = " " + plain_letters(title), w, l = plain_letters(words) + ",";
  for (auto &c : s)
    if ((unsigned char) c < 0x80 && !isalnum((unsigned char) c)) c = ' ';
  for (char c : l) {
    if (c != ',') {
      if (c != ' ' || !w.empty()) w += c;
      continue;
    }
    while (!w.empty() && w.back() == ' ') w.pop_back();
    if (!w.empty() && s.find(" " + w) != std::string::npos) return true;
    w.clear();
  }
  return false;
}
struct Headline {
  std::string title, source;
};
struct NewsFeed {
  std::string url, source;
  std::vector<std::string> titles;
  int seen{0};
  bool ok{false};
};
// One from each source, then the second from each, and so on. The same news only once
inline std::vector<Headline> news_round(const std::vector<NewsFeed> &feeds) {
  std::vector<Headline> all;
  for (size_t i = 0, more = 1; more; i++) {
    more = 0;
    for (auto &f : feeds) {
      if (i >= f.titles.size()) continue;
      more = 1;
      bool known = false;
      for (auto &h : all) known = known || h.title == f.titles[i];
      if (!known) all.push_back({f.titles[i], f.source});
    }
  }
  return all;
}
// Long headlines need more time: three seconds to notice it, and then about eleven letters a second.
// The longest one decides for all of them, so that the round keeps its rhythm
inline int news_seconds(const std::vector<Headline> &all) {
  int most = 0;
  for (auto &h : all) {
    auto &s = h.title;
    int letters = 0;
    for (unsigned char c : s) letters += (c & 0xC0) != 0x80;
    most = std::max(most, 3 + (std::min(letters, 100) + 10) / 11);
  }
  return most;
}

class NewsReader {
 public:
  static constexpr size_t MOST = 5;
  std::vector<std::string> out;
  std::string source;  // the name of the feed
  std::vector<std::string> clubs;  // only news that names one of them...
  std::string words;               // ...or one of these words. Both empty = everything
  int seen{0};         // all headlines, also those that say too little

  // False = enough, or this isn't a feed
  bool feed(const char *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
      char c = p[i];
      if (mode_ == TEXT) {
        if (c == '<') mode_ = TAG, tag_.clear();
        else keep(c);
      } else if (mode_ == TAG) {
        if (c == '>') {
          mode_ = TEXT;
          if (!take_tag()) return false;
          continue;
        }
        if (tag_.size() < 40) tag_ += c;
        if (tag_ == "![CDATA[") mode_ = CDATA, tail_ = 0;
        if (tag_ == "!--") mode_ = COMMENT, tail_ = 0;
      } else {
        // Ends with ]]> or -->
        char end = mode_ == CDATA ? ']' : '-';
        if (c == '>' && tail_ >= 2) {
          mode_ = TEXT;
          continue;
        }
        if (c == end) {
          if (++tail_ > 2 && mode_ == CDATA) keep(end), tail_ = 2;
          continue;
        }
        if (mode_ == CDATA) {
          while (tail_ > 0) keep(end), tail_--;
          keep(c);
        }
        tail_ = 0;
      }
    }
    return true;
  }
  bool ok() const { return feed_ && !bad_; }

  bool wanted(const std::string &title) const {
    if (!words.empty()) return has_word(title, words);
    for (auto &c : clubs)
      if (names_club(title, c)) return true;
    return clubs.empty();
  }

 private:
  enum { TEXT, TAG, CDATA, COMMENT } mode_{TEXT};
  void keep(char c) {
    if (capture_ && text_.size() < 500) text_ += c;
  }
  bool take_tag() {
    std::string name = lower(tag_.substr(0, tag_.find_first_of(" \t\r\n")));
    bool empty = !tag_.empty() && tag_.back() == '/';
    if (!name.empty() && name.back() == '/') name.pop_back();
    if (name == "rss" || name == "feed" || name == "rdf:rdf") feed_ = true;
    if (name == "html" || name == "!doctype") bad_ = true;
    if (bad_) return false;
    if (name == "item" || name == "entry") item_ = true, title_.clear();
    if (name == "title" && !empty && !capture_ && (item_ ? title_.empty() : source.empty())) capture_ = true, text_.clear();
    if (name == "/title" && capture_) {
      capture_ = false;
      if (item_) title_ = news_text(text_, 200);
      else {
        source = news_text(text_, 80);
        size_t bar = source.rfind(" | ");  // "Arsenal | The Guardian"
        if (bar != std::string::npos) source.erase(0, bar + 3);
      }
    }
    if ((name == "/item" || name == "/entry") && item_) {
      item_ = false;
      seen++;
      if (feed_ && tells_something(title_) && wanted(title_) && std::find(out.begin(), out.end(), title_) == out.end()) out.push_back(title_);
    }
    return out.size() < MOST && seen < 40;
  }
  std::string tag_, text_, title_;
  int tail_{0};
  bool feed_{false}, bad_{false}, item_{false}, capture_{false};
};
}  // namespace tinybus
