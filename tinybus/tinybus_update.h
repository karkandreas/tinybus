// New versions: which one is newer, and the small list that says what there is (firmware/latest.json on GitHub).
// No hardware in here, so the file can be tested on an ordinary computer (see tests/).
#pragma once
#include "tinybus_core.h"

namespace tinybus {
// 1.5.0 comes after 1.5.0-beta.2, which comes after 1.5.0-beta.1. Below zero = a is older
inline int compare_versions(const std::string &a, const std::string &b) {
  auto read = [](const std::string &s, int (&n)[4], std::string &label) {
    size_t dash = s.find('-');
    n[3] = -1;  // the number after the label
    sscanf(s.substr(0, dash).c_str(), "%d.%d.%d", &n[0], &n[1], &n[2]);
    if (dash == std::string::npos) return;
    label = s.substr(dash + 1);
    size_t dot = label.find('.');
    if (dot != std::string::npos) n[3] = atoi(label.c_str() + dot + 1), label.resize(dot);
  };
  int x[4] = {}, y[4] = {};
  std::string p, q;
  read(a, x, p);
  read(b, y, q);
  for (int i = 0; i < 3; i++)
    if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  if (p != q) return p.empty() ? 1 : q.empty() ? -1 : p < q ? -1 : 1;
  return x[3] == y[3] ? 0 : x[3] < y[3] ? -1 : 1;
}
struct Release {
  std::string version, file, md5;
  size_t size{0};
};
// False = nothing we dare to install
inline bool read_release(const std::string &json, bool beta, Release &r) {
  JsonDocument d;
  if (deserializeJson(d, json)) return false;
  JsonVariant x = d[beta ? "beta" : "tested"];
  r.version = x["version"] | "";
  r.file = x["file"] | "";
  r.md5 = x["md5"] | "";
  r.size = x["size"] | 0u;
  auto only = [](const std::string &s, const char *more) {
    for (unsigned char c : s)
      if (!isalnum(c) && !strchr(more, c)) return false;
    return !s.empty();
  };
  return only(r.version, ".-") && isdigit((unsigned char) r.version[0]) && r.version.size() < 24 && only(r.file, "./_-") && r.file[0] != '/' && r.file.find("..") == std::string::npos && r.file.size() < 100 &&
         r.md5.size() == 32 && r.md5.find_first_not_of("0123456789abcdef") == std::string::npos && r.size > 200000 && r.size < 4000000;
}
// Where the project keeps its files, from the address of its page. Empty = it isn't on GitHub, so there is nowhere to look
inline std::string release_base(const std::string &contact) {
  static const char *const HUB = "https://github.com/";
  if (contact.rfind(HUB, 0) != 0) return "";
  std::string s = contact.substr(strlen(HUB));
  while (!s.empty() && s.back() == '/') s.pop_back();
  if (std::count(s.begin(), s.end(), '/') != 1) return "";
  return "https://raw.githubusercontent.com/" + s + "/main/";
}
// The same file under Releases, where GitHub counts the downloads. It is there only when somebody has made the release
inline std::string release_page(const std::string &contact, const Release &r) {
  std::string s = contact;
  while (!s.empty() && s.back() == '/') s.pop_back();
  return s + "/releases/download/v" + r.version + r.file.substr(std::min(r.file.rfind('/'), r.file.size()));
}
}  // namespace tinybus
