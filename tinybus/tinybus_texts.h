// All texts on the round screen. To add a language: add a row here, an entry in LANGUAGES
// in web/page.html, and raise the limit for "language" in tinybus_core.h.
#pragma once
namespace tinybus {
struct Strings {
  const char *next[6];  // other, bus, tram, metro, rail, boat
  const char *min_to_leave, *go_now, *then, *last_tonight, *last, *cancelled, *arrives, *at;
  const char *none, *next_24h, *simulated, *test;
  const char *join_wifi, *no_wifi, *network, *joining, *pick_stop, *settings, *on_phone;
  const char *clock, *no_trips, *shown_now, *no_contact, *timetable, *retrying, *fetching;
  const char *today, *tomorrow;
  const char *weekday[7];  // from Sunday
  const char *leave_at, *line, *last_home;
  const char *day_left, *days_left, *to_start, *min_to_start, *match_on, *started, *fixtures, *home, *away;
  const char *half_time, *full_time, *table, *goal;
  const char *no_matches, *in_calendar, *add_calendar, *getting_matches, *from_calendar;
  const char *timer, *stopwatch, *paused, *done, *done_at;
  const char *updating, *keep_power;
};
inline constexpr Strings STRINGS[] = {
    {{"Next departure", "Next bus", "Next tram", "Next metro", "Next train", "Next boat"},
     "min to leave", "GO NOW", "then ", "last tonight", "last ", "cancelled", "arrives ", "at ",
     "No departures", "in the next 24 hours", "SIMULATED", "TEST",
     "Connect to wifi", "Can't find wifi", "Network: ", "Joining wifi", "Choose a stop", "Settings", "scan me",
     "Getting the time", "No trips", "to show now", "No answer", "from the timetable", "Trying again", "Getting departures",
     "Today", "Tomorrow", {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
     "Leave ", "line ", "last one home ",
     "day to go", "days to go", "to kick-off", "min to kick-off", "The match is on", "started ", "Coming matches", "H", "A",
     "Half-time", "Full time", "Table", "GOAL!",
     "No matches", "in the calendar", "Add a calendar", "Getting matches", "from the calendar",
     "Timer", "Stopwatch", "paused", "Time's up!", "done at ",
     "Updating", "keep the power on"},
    {{"Neste avgang", "Neste buss", "Neste trikk", "Neste T-bane", "Neste tog", "Neste båt"},
     "min til du må gå", "GÅ NÅ", "så ", "siste i kveld", "siste ", "innstilt", "fremme ", "kl. ",
     "Ingen avganger", "det neste døgnet", "SIMULERT", "TEST",
     "Koble til wifi", "Finner ikke wifi", "Nett: ", "Kobler til wifi", "Velg stopp", "Innstillinger", "på mobilen",
     "Henter klokka", "Ingen reiser", "vises nå", "Får ikke svar", "fra rutetjenesten", "Prøver igjen", "Henter avganger",
     "I dag", "I morgen", {"Søndag", "Mandag", "Tirsdag", "Onsdag", "Torsdag", "Fredag", "Lørdag"},
     "Gå ", "linje ", "siste hjem ",
     "dag igjen", "dager igjen", "til kampstart", "min til kampstart", "Kampen er i gang", "startet ", "Kommende kamper", "H", "B",
     "Pause", "Slutt", "Tabell", "MÅL!",
     "Ingen kamper", "i kalenderen", "Legg til kalender", "Henter kamper", "fra kalenderen",
     "Nedtelling", "Stoppeklokke", "pause", "Tiden er ute!", "ferdig ",
     "Oppdaterer", "la strømmen stå på"},
    {{"Nächste Abfahrt", "Nächster Bus", "Nächste Tram", "Nächste U-Bahn", "Nächster Zug", "Nächstes Schiff"},
     "Min. bis du losmusst", "LOS!", "dann ", "letzte heute", "letzte ", "fällt aus", "Ankunft ", "um ",
     "Keine Abfahrten", "in den nächsten 24 Std.", "SIMULIERT", "TEST",
     "WLAN wählen", "Kein WLAN", "Netz: ", "Verbinde mit WLAN", "Halt wählen", "Einstellungen", "scannen",
     "Hole die Uhrzeit", "Keine Fahrten", "gerade aktiv", "Keine Antwort", "vom Fahrplandienst", "Neuer Versuch", "Hole Abfahrten",
     "Heute", "Morgen", {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"},
     "Los um ", "Linie ", "letzte zurück ",
     "Tag noch", "Tage noch", "bis zum Anpfiff", "Min. bis zum Anpfiff", "Das Spiel läuft", "seit ", "Nächste Spiele", "H", "A",
     "Halbzeit", "Abpfiff", "Tabelle", "TOR!",
     "Keine Spiele", "im Kalender", "Kalender hinzufügen", "Hole die Spiele", "vom Kalender",
     "Timer", "Stoppuhr", "Pause", "Zeit ist um!", "fertig um ",
     "Update läuft", "nicht ausstecken"},
    {{"Próxima salida", "Próximo bus", "Próximo tranvía", "Próximo metro", "Próximo tren", "Próximo barco"},
     "min para irte", "¡SAL YA!", "luego ", "último de hoy", "último ", "cancelado", "llegada ", "salida ",
     "Sin salidas", "en las próximas 24 h", "SIMULADO", "PRUEBA",
     "Conectar al wifi", "No hay wifi", "Red: ", "Conectando al wifi", "Elige parada", "Ajustes", "escanéame",
     "Obteniendo la hora", "Ningún viaje", "a esta hora", "Sin respuesta", "del servicio de horarios", "Reintentando", "Buscando salidas",
     "Hoy", "Mañana", {"Domingo", "Lunes", "Martes", "Miércoles", "Jueves", "Viernes", "Sábado"},
     "Sal ", "línea ", "último de vuelta ",
     "día", "días", "para el inicio", "min para el inicio", "El partido está en juego", "desde las ", "Próximos partidos", "C", "F",
     "Descanso", "Final", "Clasificación", "¡GOL!",
     "Sin partidos", "en el calendario", "Añade un calendario", "Buscando partidos", "del calendario",
     "Temporizador", "Cronómetro", "en pausa", "¡Tiempo!", "listo a las ",
     "Actualizando", "no lo desconectes"},
};
}  // namespace tinybus
