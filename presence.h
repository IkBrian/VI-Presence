// Shared by VI-Presence.cpp (reads the game, talks to Discord) and menu.cpp (the F12 settings window).
#pragma once
#ifndef RC_INVOKED  // VI-Presence.rc only needs the version
#include <string>
#endif

#define VI_PRESENCE_VERSION "1.6.1"  // also the release tag (v1.6.1); the update check compares against it
#define VI_PRESENCE_VERSION_NUMBERS 1,6,1,0  // the same version, for the DLL's file properties

// Everything a status line can show, as read from the game on the last poll.
struct Parts
{
    bool inGame = false;                    // false: main menu or loading screen
    char who = 0;                           // 'J' or 'L'
    std::string activity, activityHidden;   // the activity text; the same with the area left out (Preset=streamer)
    std::string character, region, place, vehicle, weather;
    int hour = -1, minute = -1, wanted = 0; // in-game clock (-1 = unknown), wanted stars
    float speed = -1;                       // vehicle speed in m/s, -1 = none
    long long cash = -1, bank = -1, bag = -1; // dollars as the money HUD shows them, -1 = unknown
    std::string build, buildVersion;        // the PC port running the game: "LarpCity", "v1.3.1" ("" = unknown)
    float progress = -1;                    // story completion % from the newest save, -1 = unknown
};

// How parts are written out: what the player picked in the settings.
struct LineStyle
{
    std::string separator, star;
    bool twelveHour = false, kmh = false;
    bool progressDecimal = true; // false: 46% instead of 45.5%
    bool hideArea = false;     // Preset=streamer: never say where you are
    bool buildVersion = true;  // false: the port's name without its version
    bool changing = true;      // false leaves out the clock and speed (they change all the time)
    std::string cashFormat = "$%s", bankFormat = "Bank $%s", bagFormat = "Bag $%s", progressFormat = "%s complete";
};

// One status line from a spec like "character+time": known parts are filled in, anything else is shown as typed.
std::string BuildLine(const std::string& spec, const Parts& p, const LineStyle& s);
// A preset's spec for line 2 or 3, or nullptr if the name isn't a preset.
const char* PresetLine(const std::string& preset, int line);
extern const char* const Presets[];  // the preset names, in menu order
extern const int PresetCount;

std::string SettingValue(const char* key);                               // thread-safe read of a loaded setting
void SaveSetting(const char* section, const char* key, std::string value); // writes the ini; the game thread reloads it
const char* SettingsPath();
std::string GameTitle(bool withPc);  // "Grand Theft Auto VI (PC)", or without " (PC)"
Parts LastParts();                                                         // what the game thread read last
long long StartUnixMs();                                                   // when the game started (Discord's timer)
void Log(const std::string& line);
bool OnWine();  // running under Wine/Proton (Linux, Steam Deck)

extern const char *LargeImage, *JasonImage, *LuciaImage;
extern const char *LargeText, *JasonName, *LuciaName;

void StartMenu();  // menu.cpp: starts the window thread (F12 opens the window)
bool MenuOpen();
void OpenMenu(int page = 0);  // opens it now, on page 0 Look / 1 Lines / 2 Options (Test)
