// The main colour of each club, for the goal pictures. Taken from the home shirt.
// A dark or striped shirt has the lightest colour that people know the club by, because the screen lights up in it.
// Add a club: one line, with the words that are in its name. Names are compared as in tinybus_scores.h
#pragma once
#include "tinybus_scores.h"

namespace tinybus {
struct ClubColour {
  const char *name;
  uint32_t colour;
};
inline constexpr uint32_t C_RED = 0xE8202A, C_WHITE = 0xFFFFFF, C_BLUE = 0x1F5FE0, C_SKY = 0x6CB4EE, C_CLARET = 0xA0203F, C_GREEN = 0x0FA64B, C_YELLOW = 0xFFD500, C_ORANGE = 0xFF7A00, C_PURPLE = 0x7B3FC4;
inline constexpr ClubColour CLUB_COLOUR[] = {
    // England
    {"Arsenal", C_RED}, {"Aston Villa", C_CLARET}, {"Bournemouth", C_RED}, {"Brentford", C_RED}, {"Brighton Hove Albion", C_BLUE}, {"Burnley", C_CLARET}, {"Chelsea", C_BLUE}, {"Coventry City", C_SKY},
    {"Crystal Palace", C_BLUE}, {"Everton", C_BLUE}, {"Fulham", C_WHITE}, {"Hull City", C_ORANGE}, {"Ipswich Town", C_BLUE}, {"Leeds United", C_WHITE}, {"Leicester City", C_BLUE}, {"Liverpool", C_RED},
    {"Manchester City", C_SKY}, {"Manchester United", C_RED}, {"Newcastle United", C_WHITE}, {"Nottingham Nottm Forest", C_RED}, {"Sunderland", C_RED}, {"Tottenham Hotspur", C_WHITE}, {"West Ham United", C_CLARET}, {"Wolverhampton Wanderers Wolves", C_YELLOW},
    {"Birmingham City", C_BLUE}, {"Blackburn Rovers", C_BLUE}, {"Bolton Wanderers", C_WHITE}, {"Bristol City", C_RED}, {"Cardiff City", C_BLUE}, {"Charlton Athletic", C_RED}, {"Derby County", C_WHITE}, {"Lincoln City", C_RED}, {"Middlesbrough", C_RED},
    {"Millwall", C_BLUE}, {"Norwich City", C_YELLOW}, {"Oxford United", C_YELLOW}, {"Portsmouth", C_BLUE}, {"Preston North End", C_WHITE}, {"QPR Queens Park Rangers", C_BLUE}, {"Sheffield United Utd", C_RED}, {"Sheffield Wednesday", C_BLUE},
    {"Southampton", C_RED}, {"Stoke City", C_RED}, {"Swansea City", C_WHITE}, {"Watford", C_YELLOW}, {"West Bromwich Albion", C_BLUE}, {"Wrexham", C_RED},
    // Germany
    {"Augsburg", C_WHITE}, {"Bayern München", C_RED}, {"Bielefeld", C_BLUE}, {"Bochum", C_BLUE}, {"Braunschweig", C_YELLOW}, {"Bremen", C_GREEN}, {"Cottbus", C_RED}, {"Darmstadt", C_BLUE}, {"Dortmund BVB", C_YELLOW}, {"Dresden", C_YELLOW},
    {"Elversberg", C_WHITE}, {"Frankfurt", C_WHITE}, {"Freiburg", C_RED}, {"Fürth", C_GREEN}, {"Gladbach Mönchengladbach", C_WHITE}, {"Hamburger Hamburg HSV", C_WHITE}, {"Hannover", C_RED}, {"Heidenheim", C_RED}, {"Hertha", C_BLUE},
    {"Hoffenheim", C_BLUE}, {"Kaiserslautern", C_RED}, {"Karlsruher", C_BLUE}, {"Kiel", C_BLUE}, {"Köln", C_RED}, {"Leipzig", C_WHITE}, {"Leverkusen", C_RED}, {"Magdeburg", C_BLUE}, {"Mainz", C_RED}, {"Nürnberg", C_CLARET}, {"Osnabrück", C_PURPLE},
    {"Paderborn", C_BLUE}, {"Pauli", C_WHITE}, {"Schalke", C_BLUE}, {"Stuttgart", C_WHITE}, {"Union Berlin", C_RED}, {"Wolfsburg", C_GREEN},
    // Spain
    {"Alavés", C_BLUE}, {"Athletic Bilbao", C_RED}, {"Atlético Atleti Madrid", C_RED}, {"Barcelona Barça", 0xB01E4F}, {"Betis", C_GREEN}, {"Celta Vigo", C_SKY}, {"Elche", C_GREEN}, {"Espanyol", C_BLUE}, {"Getafe", C_BLUE}, {"Girona", C_RED},
    {"Levante", C_BLUE}, {"Mallorca", C_RED}, {"Osasuna", C_RED}, {"Rayo Vallecano", C_RED}, {"Real Madrid", C_WHITE}, {"Sevilla", C_RED}, {"Sociedad", C_BLUE}, {"Valencia", C_WHITE}, {"Villarreal", C_YELLOW},
    // Italy
    {"Atalanta", C_BLUE}, {"Bologna", C_RED}, {"Cagliari", C_RED}, {"Como", C_BLUE}, {"Cremonese", C_RED}, {"Fiorentina", C_PURPLE}, {"Genoa", C_RED}, {"Hellas Verona", C_YELLOW}, {"Inter Internazionale", C_BLUE}, {"Juventus", C_WHITE},
    {"Lazio", C_SKY}, {"Lecce", C_YELLOW}, {"Milan", C_RED}, {"Monza", C_RED}, {"Napoli", C_SKY}, {"Parma", C_YELLOW}, {"Pisa", C_BLUE}, {"Roma", C_CLARET}, {"Sassuolo", C_GREEN}, {"Torino", C_CLARET}, {"Udinese", C_WHITE}, {"Venezia", C_ORANGE},
    // France
    {"Angers", C_WHITE}, {"Auxerre", C_WHITE}, {"Brest", C_RED}, {"Havre", C_SKY}, {"Lens", C_YELLOW}, {"Lille", C_RED}, {"Lorient", C_ORANGE}, {"Lyon Lyonnais", C_WHITE}, {"Marseille", C_WHITE}, {"Metz", C_CLARET}, {"Monaco", C_RED},
    {"Nantes", C_YELLOW}, {"Nice", C_RED}, {"Paris Saint-Germain PSG", C_BLUE}, {"Rennes Rennais", C_RED}, {"Strasbourg", C_BLUE}, {"Toulouse", C_PURPLE},
    // The Netherlands and Portugal
    {"Haag", C_GREEN}, {"Ajax", C_RED}, {"Alkmaar AZ", C_RED}, {"Excelsior", C_RED}, {"Groningen", C_GREEN}, {"Twente", C_RED}, {"Utrecht", C_RED}, {"Feyenoord", C_RED}, {"Sittard", C_YELLOW}, {"Ahead Eagles", C_RED}, {"NEC Nijmegen", C_GREEN},
    {"Zwolle", C_BLUE}, {"PSV Eindhoven", C_RED}, {"Cambuur", C_YELLOW}, {"Heerenveen", C_BLUE}, {"Sparta Rotterdam", C_RED}, {"Telstar", C_WHITE}, {"Willem", C_RED}, {"Benfica", C_RED}, {"Braga", C_RED}, {"Porto", C_BLUE}, {"Sporting CP Clube Portugal", C_GREEN},
    {"Torreense", C_BLUE},
    // Brazil
    {"Flamengo", C_RED}, {"Palmeiras", C_GREEN}, {"Corinthians", C_WHITE}, {"Santos", C_WHITE}, {"Fluminense", C_CLARET}, {"Cruzeiro", C_BLUE}, {"Grêmio", C_SKY}, {"Botafogo", C_WHITE}, {"Bahia", C_BLUE},
    // Others in Europe
    {"AEK Athens", C_YELLOW}, {"Anderlecht", C_PURPLE}, {"Ararat", C_BLUE}, {"Besiktas", C_WHITE}, {"Bodø Glimt", C_YELLOW}, {"Brugge", C_BLUE}, {"Celje", C_BLUE}, {"Celtic", C_GREEN}, {"Dinamo Zagreb", C_BLUE}, {"Fenerbahçe", C_YELLOW},
    {"Ferencváros", C_GREEN}, {"Galatasaray", C_ORANGE}, {"Beer Sheva", C_RED}, {"Jagiellonia", C_YELLOW}, {"LASK", C_WHITE}, {"Lech Poznan", C_BLUE}, {"Levski", C_BLUE}, {"Lillestrøm", C_YELLOW}, {"OFI Crete", C_WHITE}, {"Olympiakos Olympiacos", C_RED},
    {"Omonia", C_GREEN}, {"Rangers Glasgow", C_BLUE}, {"Sabah", C_BLUE}, {"Salzburg", C_WHITE}, {"Shakhtar", C_ORANGE}, {"Slavia Praha", C_RED}, {"Slovan Bratislava", C_SKY}, {"Sparta Praha", C_CLARET}, {"Sturm Graz", C_WHITE}, {"Union SG Saint-Gilloise", C_YELLOW},
    {"Viking", C_BLUE}, {"Viktoria", C_BLUE}, {"Aalesund", C_ORANGE}, {"Brann", C_RED}, {"Molde", C_BLUE}, {"Rosenborg", C_WHITE}, {"Vålerenga", C_BLUE}, {"Copenhagen København", C_WHITE}, {"Malmö", C_SKY},
};
// The colour of this club, or other when we don't know it for certain
inline uint32_t club_colour(const std::string &name, uint32_t other) {
  int most = 0;
  uint32_t found = other;
  bool twice = false;
  auto mine = words_of(plain_letters(name));
  for (auto &c : CLUB_COLOUR) {
    int fit = 4 * same_club(name, c.name);
    if (fit == 0) continue;
    // A whole word counts more than the beginning of one: Lille is not Lillestrøm
    for (auto &w : words_of(plain_letters(c.name))) fit += std::find(mine.begin(), mine.end(), w) != mine.end();
    if (fit > most) most = fit, found = c.colour, twice = false;
    else if (fit == most && c.colour != found) twice = true;
  }
  return most < 9 || twice ? other : found;
}
// Black or white text on it?
inline uint32_t ink_on(uint32_t c) {
  int light = (int) (((c >> 16) & 255) * 299 + ((c >> 8) & 255) * 587 + (c & 255) * 114) / 1000;
  return light > 140 ? 0 : 0xFFFFFF;
}
}  // namespace tinybus
