// VI-Presence: GTA VI mod that shows GTA VI Rich Presence on Discord.
// Drop VI-Presence.dll into the "mods" folder beside vodka.exe. Edit settings below, then run build.bat.
// Game memory layout (GTA VI 1.0.2.1) comes from VISE research (MIT): https://github.com/letilav0/VISE
// Vehicle names come from gta6master (MIT): https://github.com/oakboat/gta6master
#include <winsock2.h>
#include <afunix.h>
#include <windows.h>
#include <string>
#include <cstdio>
#include <cmath>
#include <vector>
#include <unordered_set>
#include "presence.h"

// ---- fixed settings ----
static const char* AppId         = "1445160676522856458"; // Discord app "Grand Theft Auto VI" (name + icon)
static const char* Name          = "Grand Theft Auto VI (PC)"; // the game title on the card; ShowPC=no leaves out " (PC)"
const char* LargeImage    = "https://cdn.discordapp.com/app-icons/1445160676522856458/251322eb2a778edc62ecce8d791e3701.png?size=512";
const char* LargeText     = "Grand Theft Auto VI";
const char* JasonImage    = "https://raw.githubusercontent.com/IkBrian/VI-Presence/main/images/jason.png"; // bottom-right badge while playing Jason: https:// URL of a jpg/png, "" = none
const char* LuciaImage    = "https://raw.githubusercontent.com/IkBrian/VI-Presence/main/images/lucia.png"; // same, for Lucia
const char* JasonName     = "Jason Duval";        // badge hover text
const char* LuciaName     = "Lucia Caminos";
static const DWORD PollMs        = 2000;  // how often the game is checked for changes
static const DWORD RefreshMs     = 15000; // resend at least this often; also reconnects after a Discord restart
static const DWORD ClockMs       = 5000;  // the in-game clock moves ~1 minute per 2 s: resend it at most this often (Discord allows ~5 per 20 s)
// ------------------

// ---- player settings: VI-Presence.ini next to the DLL, written with these defaults on first run ----
// Each entry: ini key, the value in use, default, help line written above it in the ini.
struct Setting { const char* section; const char* key; std::string value; const char* def; const char* help; };
static Setting Settings[] = {
    { "Lines", "Preset", "", "",
        "1. PICK A LOOK\r\n"
        ";    Type one of these names after Preset= , or leave it empty to write your own lines (step 2).\r\n"
        ";\r\n"
        ";    default    Driving through Vice City\r\n"
        ";               Playing as Lucia \xC2\xB7 \xE2\x98\x85\xE2\x98\x85\r\n"
        ";\r\n"
        ";    minimal    Driving through Vice City\r\n"
        ";\r\n"
        ";    clock      Driving through Vice City\r\n"
        ";               Playing as Lucia \xC2\xB7 14:05 \xC2\xB7 \xE2\x98\x85\xE2\x98\x85\r\n"
        ";\r\n"
        ";    driver     Driving through Vice City\r\n"
        ";               Bravado Bison \xC2\xB7 72 mph \xC2\xB7 \xE2\x98\x85\xE2\x98\x85\r\n"
        ";\r\n"
        ";    full       Driving through Vice City \xC2\xB7 14:05\r\n"
        ";               Playing as Lucia \xC2\xB7 Bravado Bison \xC2\xB7 72 mph \xC2\xB7 \xE2\x98\x85\xE2\x98\x85\r\n"
        ";\r\n"
        ";    streamer   Driving through Leonida\r\n"
        ";               Playing as Lucia            (never shows where you are)\r\n"
        ";\r\n"
        ";    Example:  Preset=driver" },
    { "Lines", "Line2", "", "activity",
        "2. OR WRITE YOUR OWN LINES   (only used while Preset is empty)\r\n"
        ";    Line2 is the top line, Line3 the one below it. Join parts with + , for example  Line3=character+time\r\n"
        ";\r\n"
        ";    activity    Exploring / Driving / Riding / Cycling / Flying / Sailing / Swimming, or the mission you're on\r\n"
        ";    character   Playing as Jason / Playing as Lucia\r\n"
        ";    stars       your wanted stars \xE2\x98\x85\xE2\x98\x85\xE2\x98\x85   (nothing while you're not wanted)\r\n"
        ";    time        the in-game clock, 14:05\r\n"
        ";    region      the town or area you're in, Vice City / Hamlet / Port Gellhorn   (the water on a boat)\r\n"
        ";    place       the neighborhood or island, Bayside / Ocean Beach   (the town where there's none)\r\n"
        ";    vehicle     the vehicle you're in, Bravado Bison   (nothing on foot)\r\n"
        ";    speed       how fast your vehicle goes, 72 mph\r\n"
        ";    weather     the weather, Sunny / Rainy / Thunderstorm / Hurricane\r\n"
        ";    cash        the cash you carry, $1,009\r\n"
        ";    bank        your bank balance, Bank $99,097\r\n"
        ";    bag         the money in the bags you carry, Bag $480   (nothing without a bag)\r\n"
        ";    progress    how far you are in the story, from your last save, 45.5% complete\r\n"
        ";    build       the PC port you play on, LarpCity v1.3.1\r\n"
        ";    any other text is shown exactly as you type it:  Line3=Cruising with the crew\r\n"
        ";    nothing after the = hides the line:  Line3=" },
    { "Lines", "Line3", "", "character+stars", nullptr },
    { "Lines", "Separator", "", " \xC2\xB7 ", "3. EXTRAS\r\n;    Separator   what goes between joined parts" },
    { "Lines", "BuildVersion", "", "yes", ";    BuildVersion  yes: LarpCity v1.3.1   no: LarpCity" },
    { "Lines", "BuildName", "", "", ";    BuildName   your own name for the port, if the found one is wrong   (nothing after the =: find it)" },
    { "Lines", "TimeFormat", "", "24h", ";    TimeFormat  24h (14:05) or 12h (2:05 PM)" },
    { "Lines", "ProgressDecimal", "", "yes", ";    ProgressDecimal  yes: 45.5% complete   no: 46% complete" },
    { "Lines", "SpeedUnit", "", "mph", ";    SpeedUnit   mph or kmh" },
    { "Lines", "ShowPC", "", "yes", ";    ShowPC      yes: Grand Theft Auto VI (PC)   no: Grand Theft Auto VI" },
    { "Lines", "CharacterPicture", "", "yes", ";    CharacterPicture  yes: Jason's or Lucia's picture in the corner of the game logo   no: only the logo" },
    { "Text", "MenuText", "", "In the main menu",
        "4. CHANGE THE WORDS   (optional)\r\n"
        ";    {region} is replaced by the town or area you're in, {place} by the neighborhood, %s by the mission name." },
    { "Text", "MissionFormat", "", "Mission: %s", nullptr },
    { "Text", "MissionText", "", "On a mission", nullptr },
    { "Text", "ExploringText", "", "Exploring {region}", nullptr },
    { "Text", "DrivingText", "", "Driving through {region}", nullptr },
    { "Text", "FlyingText", "", "Flying over {region}", nullptr },
    { "Text", "SailingText", "", "Sailing through {region}", nullptr },
    { "Text", "RidingText", "", "Riding through {region}", nullptr },
    { "Text", "CyclingText", "", "Cycling through {region}", nullptr },
    { "Text", "SwimmingText", "", "Swimming in {region}", nullptr },
    { "Text", "RegionFallback", "", "Leonida", ";    RegionFallback is used outside the known areas, and always with Preset=streamer." },
    { "Text", "JasonText", "", "Playing as Jason", nullptr },
    { "Text", "LuciaText", "", "Playing as Lucia", nullptr },
    { "Text", "StarText", "", "\xE2\x98\x85", nullptr },
    { "Text", "CashFormat", "", "$%s", ";    In CashFormat, BankFormat and BagFormat %s is the amount; in ProgressFormat it's the percentage." },
    { "Text", "BankFormat", "", "Bank $%s", nullptr },
    { "Text", "BagFormat", "", "Bag $%s", nullptr },
    { "Text", "ProgressFormat", "", "%s complete", nullptr },
    { "Buttons", "Button1Label", "", "Get VI-Presence",
        "5. BUTTONS ON YOUR CARD   (others see them, you don't)\r\n"
        ";    Label up to 32 characters, the link must start with https://\r\n"
        ";    To remove the Get VI-Presence button, leave its label empty:  Button1Label=" },
    { "Buttons", "Button1Url", "", "https://github.com/IkBrian/VI-Presence", nullptr },
    { "Buttons", "Button2Label", "", "", nullptr },
    { "Buttons", "Button2Url", "", "", nullptr },
    { "Updates", "CheckUpdates", "", "yes",
        "6. UPDATES\r\n"
        ";    CheckUpdates  yes: ask GitHub once per game start whether a newer VI-Presence is out (shown in the F12 window)   no: never" },
};
static const std::string& Get(const char* key)
{
    for (auto& s : Settings) if (!strcmp(s.key, key)) return s.value;
    static const std::string none; return none;
}
// ------------------

// ---- game memory (only for this exact game build; other builds get the basic presence) ----
static const DWORD GameImageSize    = 184995840;  // game_scarlett_master.exe 1.0.2.1; native ports add their own code after the game's, so theirs is larger
static const DWORD GameTimestamp    = 0x6AF783D4;
static const DWORD PartnerGetterRva = 0x045174B0; // PLAYER::_GET_PARTNER_PLAYER_CHARACTER_HASH: mov rax,[rip+d]; test rax,rax; je; mov eax,[rax+138h]; ret
static const DWORD MissionSetterRva = 0x03E95DE0; // SET_MISSION_FLAG setter: cmp [rip+d],cl; je +6; mov [rip+d],cl; ret
static const DWORD JasonHash = 0x072B3FF4, LuciaHash = 0xD058819F; // persChar hashes
static const DWORD ThreadArrayRva = 0x09DF7858; // GtaThread** (u16 count at +8); walked by the thread iterator at 0x01CD35B0
static const DWORD PlayerPedRva   = 0x0AB56E38; // CPed* of the local player (read by 0x004B0330, behind PLAYER_PED_ID)
// Entity components: an entity's id (+0x9C) picks a row; row*stride+column gives a u16 slot in an index table, and the
// slot picks an entry in that column's array (base/stride in the tables object). Same reads as 0x04F68B80 / 0x04DD7540.
static const DWORD CompStrideRva = 0x0ABBEECC, CompIndexRva = 0x0ABBEED8, CompTablesRva = 0x0ABBEEE8;
static const DWORD VehicleColumn = 0x47, VehicleTable = 0x470; // ped's vehicle link: +0x10 bit 0x20 = in a vehicle, +0x898 = CVehicle*
static const DWORD WantedColumn  = 0x4A, WantedTable  = 0x4A0; // ped's law data: +0x5F2C = wanted level 0..6 (GET_PLAYER_WANTED_LEVEL)
static const DWORD ClockHoursRva   = 0x03CE3130; // behind GET_CLOCK_HOURS: mov eax,[rip+d]; ret
static const DWORD ClockMinutesRva = 0x03CE3120; // behind GET_CLOCK_MINUTES: same shape
// behind _GET_PREV_WEATHER_TYPE_HASH_NAME: mov eax,[rip+d] (index); mov rcx,[rip+d] (weather types, 0x38 each, hash at +0); imul; mov eax,[rcx+rax]; ret.
// The next index and the blend (f32) follow the previous index (+4, +8), as GET_CURR_WEATHER_STATE reads them.
static const DWORD WeatherGetterRva = 0x03EB0580;
// model info by index (what GET_ENTITY_MODEL calls): and ecx,3FFFFFh; ...; bitmap [rip+d]; array [rip+d]; imul ecx,[rip+d] (stride).
// An entity's +0x20 holds its archetype; the archetype's +0x5C is the model index; the model info's +0x60 the 64-bit model key.
static const DWORD ModelInfoRva = 0x04E929D0;
static BYTE* gameBase;
static BYTE *weatherIndex, *weatherTypes;                                  // i32 prev index (+4 next, +8 blend f32), CWeatherType* array
static BYTE *modelBitmap, *modelArray, *modelStride;                       // u8 bitmap*, model info** array*, u32 stride
static BYTE* partnerMgrPtr; // address of the g_PlayerStoryMgr pointer
static BYTE* missionFlag;   // u8, non-zero while a mission runs
static BYTE *clockHours, *clockMinutes;                                    // i32 each
#include "missions.h"
// ------------------

static HANDLE pipe = INVALID_HANDLE_VALUE;
static SOCKET sock = INVALID_SOCKET;  // Discord's Unix socket instead of the pipe, under Wine (see Connect)
static char logPath[MAX_PATH];
static char path[MAX_PATH];   // the ini
static int nonce;

void Log(const std::string& msg)
{
    HANDLE f = CreateFileA(logPath, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME t; GetLocalTime(&t);
    char stamp[32]; snprintf(stamp, sizeof stamp, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
    std::string line = stamp + msg + "\r\n";
    DWORD n; WriteFile(f, line.data(), (DWORD)line.size(), &n, nullptr);
    CloseHandle(f);
}

// ---------- game reading: read-only, every read guarded so a bad address can't crash the game ----------

static bool SafeCopy(void* dst, const void* src, size_t n)
{
    __try { memcpy(dst, src, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The runner maps the game exe into its own memory; find it by its PE header (same check VISE uses).
static BYTE* FindGame()
{
    MEMORY_BASIC_INFORMATION m;
    for (BYTE* a = nullptr; VirtualQuery(a, &m, sizeof m) == sizeof m; a = (BYTE*)m.BaseAddress + m.RegionSize)
    {
        if (m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || m.RegionSize < 0x1000) continue;
        IMAGE_DOS_HEADER dos;
        if (!SafeCopy(&dos, m.BaseAddress, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
            dos.e_lfanew <= 0 || dos.e_lfanew > 0x800) continue;
        IMAGE_NT_HEADERS64 nt;
        if (SafeCopy(&nt, (BYTE*)m.BaseAddress + dos.e_lfanew, sizeof nt) && nt.Signature == IMAGE_NT_SIGNATURE &&
            nt.FileHeader.TimeDateStamp == GameTimestamp && nt.OptionalHeader.SizeOfImage >= GameImageSize)
            return (BYTE*)m.BaseAddress;
    }
    return nullptr;
}

// Take the data addresses from the game's own instructions, only if those instructions are exactly as expected.
static void ResolveGame(BYTE* base)
{
    BYTE c[19]; int d1, d2;
    BYTE* getter = base + PartnerGetterRva;
    if (SafeCopy(c, getter, 19) && c[0] == 0x48 && c[1] == 0x8B && c[2] == 0x05 && c[7] == 0x48 && c[8] == 0x85 &&
        c[9] == 0xC0 && c[12] == 0x8B && c[13] == 0x80 && c[14] == 0x38 && c[15] == 0x01 && c[16] == 0 && c[17] == 0 && c[18] == 0xC3)
    {
        memcpy(&d1, c + 3, 4);
        partnerMgrPtr = getter + 7 + d1;
    }
    BYTE* setter = base + MissionSetterRva;
    if (SafeCopy(c, setter, 15) && c[0] == 0x38 && c[1] == 0x0D && c[6] == 0x74 && c[7] == 0x06 &&
        c[8] == 0x88 && c[9] == 0x0D && c[14] == 0xC3)
    {
        memcpy(&d1, c + 2, 4); memcpy(&d2, c + 10, 4);
        if (setter + 6 + d1 == setter + 14 + d2) missionFlag = setter + 6 + d1;
    }
    auto rip = [](BYTE* at, int dispOffset, int instrEnd) { int d; memcpy(&d, at + dispOffset, 4); return at + instrEnd + d; };
    BYTE* h = base + ClockHoursRva; BYTE* m = base + ClockMinutesRva;
    BYTE ch[7], cm[7];
    if (SafeCopy(ch, h, 7) && SafeCopy(cm, m, 7) && ch[0] == 0x8B && ch[1] == 0x05 && ch[6] == 0xC3 &&
        cm[0] == 0x8B && cm[1] == 0x05 && cm[6] == 0xC3)
    {
        clockHours = rip(h, 2, 6); clockMinutes = rip(m, 2, 6);
    }
    static const BYTE weatherCode[] = { 0x8B, 0x05, 0, 0, 0, 0, 0x48, 0x8B, 0x0D, 0, 0, 0, 0, 0x48, 0x6B, 0xC0, 0x38, 0x8B, 0x04, 0x01, 0xC3 };
    static const BYTE modelCode[] = { 0x81, 0xE1, 0xFF, 0xFF, 0x3F, 0x00, 0x81, 0xF9, 0xFF, 0xFF, 0x3F, 0x00, 0x74, 0x3B, 0x48, 0x8B, 0x05, 0, 0, 0, 0,
        0x89, 0xCA, 0x41, 0x89, 0xC9, 0xC1, 0xEA, 0x03, 0x41, 0x83, 0xE1, 0x07, 0x44, 0x0F, 0xB6, 0x04, 0x10, 0x48, 0x8B, 0x05, 0, 0, 0, 0,
        0x48, 0x85, 0xC0, 0x0F, 0x94, 0xC2, 0x45, 0x0F, 0xA3, 0xC8, 0x73, 0x17, 0x84, 0xD2, 0x75, 0x17, 0x0F, 0xAF, 0x0D, 0, 0, 0, 0,
        0x48, 0x8B, 0x04, 0x08, 0xC3 };
    // the bytes must match exactly, except the rip offsets (the zeros above, which never are 0 in the game)
    auto same = [](BYTE* at, const BYTE* code, size_t n) {
        BYTE b[80];
        if (n > sizeof b || !SafeCopy(b, at, n)) return false;
        for (size_t i = 0; i < n; i++) if (code[i] && b[i] != code[i]) return false;
        return true;
    };
    BYTE* w = base + WeatherGetterRva;
    if (same(w, weatherCode, sizeof weatherCode)) { weatherIndex = rip(w, 2, 6); weatherTypes = rip(w, 9, 13); }
    BYTE* mi = base + ModelInfoRva;
    if (same(mi, modelCode, sizeof modelCode)) { modelBitmap = rip(mi, 17, 21); modelArray = rip(mi, 41, 45); modelStride = rip(mi, 64, 68); }
    Log(std::string("game found; character ") + (partnerMgrPtr ? "ok" : "NOT matched") + ", mission flag " + (missionFlag ? "ok" : "NOT matched")
        + ", clock " + (clockHours ? "ok" : "NOT matched") + ", weather " + (weatherIndex ? "ok" : "NOT matched")
        + ", vehicle models " + (modelArray ? "ok" : "NOT matched"));
}

// The game stores the *partner* protagonist; the one you play is the other one. 'J', 'L' or 0.
static char Character()
{
    BYTE* mgr = nullptr; DWORD partner = 0;
    if (!partnerMgrPtr || !SafeCopy(&mgr, partnerMgrPtr, 8) || !mgr || !SafeCopy(&partner, mgr + 0x138, 4)) return 0;
    return partner == JasonHash ? 'L' : partner == LuciaHash ? 'J' : 0;
}

// Rockstar's string hash (Jenkins one-at-a-time, lowercased).
static DWORD Joaat(const char* s)
{
    DWORD h = 0;
    for (; *s; s++) { h += (BYTE)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

// Title of a running mission script, or "" if none of the known ones runs.
static const char* MissionName()
{
    BYTE* threads = nullptr; WORD count = 0;
    if (!SafeCopy(&threads, gameBase + ThreadArrayRva, 8) || !SafeCopy(&count, gameBase + ThreadArrayRva + 8, 2) || !threads) return "";
    for (WORD i = 0; i < count && i < 2048; i++)
    {
        BYTE* t = nullptr; DWORD hash = 0, id = 0; BYTE state = 7;
        if (!SafeCopy(&t, threads + i * 8, 8) || !t || !SafeCopy(&hash, t + 0x2B8, 4) ||
            !SafeCopy(&state, t + 0x344, 1) || !SafeCopy(&id, t + 0x348, 4) || !id || state >= 4) continue;
        for (auto& m : Missions) if (Joaat(m[0]) == hash) return m[1];
    }
    return "";
}

// The component entry of an entity for one column, or nullptr.
static BYTE* Component(BYTE* entity, DWORD column, DWORD table)
{
    DWORD id = 0, stride = 0; WORD slot = 0xFFFF; BYTE *index = nullptr, *tables = nullptr; UINT64 base = 0, size = 0;
    if (!SafeCopy(&id, entity + 0x9C, 4) || (id & 0x3E0000) != 0x60000) return nullptr;
    if (!SafeCopy(&stride, gameBase + CompStrideRva, 4) || !SafeCopy(&index, gameBase + CompIndexRva, 8) || !index ||
        !SafeCopy(&slot, index + ((UINT64)(id & 0x1FFFF) * stride + column) * 2, 2) || slot == 0xFFFF ||
        !SafeCopy(&tables, gameBase + CompTablesRva, 8) || !tables ||
        !SafeCopy(&base, tables + table, 8) || !SafeCopy(&size, tables + table + 8, 8) || !base) return nullptr;
    return (BYTE*)(base + slot * size);
}

// World position of an entity: +0x70 holds a local x,y,z (floats) plus a 32 m tile x,y (int16 at +0xC/+0xE),
// combined as GET_ENTITY_COORDS does (0x04DC3790: local + 32 * tile; z is used as is).
static bool Position(BYTE* entity, float out[3])
{
    BYTE b[16]; float x, y, z; short tx, ty;
    if (!SafeCopy(b, entity + 0x70, 16)) return false;
    memcpy(&x, b, 4); memcpy(&y, b + 4, 4); memcpy(&z, b + 8, 4); memcpy(&tx, b + 12, 2); memcpy(&ty, b + 14, 2);
    out[0] = x + 32.0f * tx; out[1] = y + 32.0f * ty; out[2] = z;
    for (int i = 0; i < 3; i++) if (!(out[i] > -60000 && out[i] < 60000)) return false;  // also rejects NaN
    return true;
}

// 64-bit model key of an entity (what GET_ENTITY_MODEL returns), or 0.
static UINT64 ModelKey(BYTE* entity)
{
    BYTE *archetype = nullptr, *bitmap = nullptr, *array = nullptr, *info = nullptr; DWORD index = 0, stride = 0; BYTE bits = 0; UINT64 key = 0;
    if (!modelArray || !SafeCopy(&archetype, entity + 0x20, 8) || !archetype || !SafeCopy(&index, archetype + 0x5C, 4)) return 0;
    index &= 0x3FFFFF;
    if (index == 0x3FFFFF || !SafeCopy(&bitmap, modelBitmap, 8) || !bitmap || !SafeCopy(&bits, bitmap + (index >> 3), 1) ||
        !(bits >> (index & 7) & 1) || !SafeCopy(&array, modelArray, 8) || !array || !SafeCopy(&stride, modelStride, 4) ||
        !SafeCopy(&info, array + (DWORD)(index * stride), 8) || !info || !SafeCopy(&key, info + 0x60, 8)) return 0;
    return key;
}

#include "vehicles.h"
static const char* VehicleName(UINT64 key)
{
    for (auto& v : Vehicles) if (v.model == key) return v.name;
    return "";
}
static char VehicleKind(UINT64 key)  // 'R' motorcycle/quad, 'C' bicycle, 0 anything else
{
    for (auto& v : Vehicles) if (v.model == key) return v.kind;
    return 0;
}

#include "regions.h"
// Where you are on the map: the first region of each kind whose outline holds the point (Regions is sorted best-first).
struct Where { const char *area = "", *place = "", *water = ""; };
static Where WhereAt(const float p[3])
{
    Where w;
    for (auto& r : Regions)
    {
        const char*& slot = r.kind == 'A' ? w.area : r.kind == 'P' ? w.place : w.water;
        if (*slot || p[0] < r.minX || p[0] > r.maxX || p[1] < r.minY || p[1] > r.maxY) continue;
        bool in = false;  // even-odd ray cast
        for (int i = 0, j = r.count - 1; i < r.count; j = i++)
        {
            const float *a = RegionPoints[r.first + i], *b = RegionPoints[r.first + j];
            if ((a[1] > p[1]) != (b[1] > p[1]) && p[0] < (b[0] - a[0]) * (p[1] - a[1]) / (b[1] - a[1]) + a[0]) in = !in;
        }
        if (in) slot = r.name;
    }
    return w;
}

#include "weather.h"
#include "builds.h"
// The weather you mostly see: the next type once the blend is past half way. "" for a type not in weather.h.
static const char* WeatherName()
{
    int idx[2] = { -1, -1 }; float blend = 0; BYTE* types = nullptr; DWORD hash = 0;
    if (!weatherIndex || !SafeCopy(idx, weatherIndex, 8) || !SafeCopy(&blend, weatherIndex + 8, 4)) return "";
    int i = blend > 0.5f ? idx[1] : idx[0];
    if (i < 0 || i > 255 || !SafeCopy(&types, weatherTypes, 8) || !types || !SafeCopy(&hash, types + i * 0x38, 4)) return "";
    for (auto& w : Weathers) if (w.hash == hash)
    {
        int h = -1;  // the game's weather app shows a moon at night, so no "Sunny" after dark
        if (!strcmp(w.name, "Sunny") && clockHours && SafeCopy(&h, clockHours, 4) && (h >= 20 || (h >= 0 && h < 6))) return "Clear skies";
        return w.name;
    }
    static DWORD logged[16]; static int n;  // each unknown type once, so the real names can be worked out from a player's log
    bool seen = false; for (int k = 0; k < n; k++) seen |= logged[k] == hash;
    if (!seen && n < 16) { logged[n++] = hash; char b[64]; snprintf(b, sizeof b, "weather: unknown type 0x%08X (slot %d)", hash, i); Log(b); }
    return "";
}

enum class Travel { Foot, Drive, Fly, Sail, Ride, Cycle, Swim };
static const DWORD SwimColumn = 0x32, SwimTable = 0x320; // ped's motion data: +0x234 bit 0x40 = swimming (IS_PED_SWIMMING 0x04BD1AB0 -> 0x00DCF180)
struct Player { Travel travel; int wanted; bool placed; float pos[3]; BYTE* vehicle; UINT64 model; };

static Player ReadPlayer()
{
    Player pl{};
    BYTE* ped = nullptr;
    if (!SafeCopy(&ped, gameBase + PlayerPedRva, 8) || !ped) return pl;
    if (BYTE* link = Component(ped, VehicleColumn, VehicleTable))
    {
        BYTE flags = 0; BYTE* vehicle = nullptr;
        if (SafeCopy(&flags, link + 0x10, 1) && (flags & 0x20) && SafeCopy(&vehicle, link + 0x898, 8) && vehicle)
        {
            BYTE type = 0;  // CVehicle +0xFA: 1 plane, 5 heli, 6 blimp, 9..11 boats (what IS_PED_IN_ANY_BOAT reads)
            SafeCopy(&type, vehicle + 0xFA, 1);
            pl.travel = type == 1 || type == 5 || type == 6 ? Travel::Fly : type >= 9 && type <= 11 ? Travel::Sail : Travel::Drive;
            pl.vehicle = vehicle; pl.model = ModelKey(vehicle);
            char kind = VehicleKind(pl.model);  // bikes have no type value of their own here, so go by the model
            if (kind == 'R') pl.travel = Travel::Ride; else if (kind == 'C') pl.travel = Travel::Cycle;
        }
    }
    BYTE motion = 0;
    if (!pl.vehicle) if (BYTE* m = Component(ped, SwimColumn, SwimTable)) if (SafeCopy(&motion, m + 0x234, 1) && (motion & 0x40)) pl.travel = Travel::Swim;
    pl.placed = Position(pl.vehicle ? pl.vehicle : ped, pl.pos);  // a seated ped's position is its vehicle's (0x00350210)
    if (BYTE* law = Component(ped, WantedColumn, WantedTable))
        if (!SafeCopy(&pl.wanted, law + 0x5F2C, 4) || pl.wanted < 0 || pl.wanted > 6) pl.wanted = 0;
    return pl;
}

// Vehicle speed in m/s from how far it moved since the last poll; -1 when unknown (on foot, new vehicle, teleport).
static float VehicleSpeed(const Player& pl)
{
    static BYTE* lastVehicle; static float last[3]; static DWORD lastTick;
    DWORD now = GetTickCount(); float speed = -1;
    if (pl.vehicle && pl.placed && pl.vehicle == lastVehicle && now - lastTick >= 500)
    {
        float dx = pl.pos[0] - last[0], dy = pl.pos[1] - last[1], dz = pl.pos[2] - last[2];
        speed = sqrtf(dx * dx + dy * dy + dz * dz) / ((now - lastTick) / 1000.0f);
        if (speed > 250) speed = -1;  // ~900 km/h: a teleport or a load, not driving
    }
    lastVehicle = pl.placed ? pl.vehicle : nullptr; memcpy(last, pl.pos, sizeof last); lastTick = now;
    return speed;
}

// Line 2 / line 3 setting of a preset, or nullptr for a name that isn't one.
const char* const Presets[] = { "default", "minimal", "clock", "driver", "full", "streamer" };
const int PresetCount = _countof(Presets);
const char* PresetLine(const std::string& preset, int line)
{
    static const char* lines[][2] = {
        { "activity", "character+stars" }, { "activity", "" }, { "activity", "character+time+stars" },
        { "activity", "vehicle+speed+stars" }, { "activity+time", "character+vehicle+speed+stars" }, { "activity", "character" },
    };
    for (int i = 0; i < PresetCount; i++) if (!_stricmp(preset.c_str(), Presets[i])) return lines[i][line == 2 ? 0 : 1];
    return nullptr;
}
static std::string LineSpec(int line)
{
    const char* p = PresetLine(Get("Preset"), line);
    return p ? p : Get(line == 2 ? "Line2" : "Line3");
}
static LineStyle StyleFromSettings()
{
    LineStyle s;
    s.separator = Get("Separator"); s.star = Get("StarText"); s.twelveHour = Get("TimeFormat") == "12h";
    s.progressDecimal = _stricmp(Get("ProgressDecimal").c_str(), "no") != 0;
    s.kmh = !_stricmp(Get("SpeedUnit").c_str(), "kmh") || !_stricmp(Get("SpeedUnit").c_str(), "km/h");
    s.hideArea = !_stricmp(Get("Preset").c_str(), "streamer");
    s.buildVersion = _stricmp(Get("BuildVersion").c_str(), "no") != 0;
    s.cashFormat = Get("CashFormat"); s.bankFormat = Get("BankFormat"); s.bagFormat = Get("BagFormat"); s.progressFormat = Get("ProgressFormat");
    return s;
}

// "%s" in a player's format replaced by the value (not printf: the format comes from the ini)
static std::string Fill(std::string format, const std::string& value)
{
    size_t at = format.find("%s");
    return at == std::string::npos ? format : format.replace(at, 2, value);
}
// 99097 -> "99,097"
static std::string Dollars(long long v)
{
    std::string d = std::to_string(v < 0 ? -v : v), out;
    for (size_t i = 0; i < d.size(); i++) { if (i && (d.size() - i) % 3 == 0) out += ','; out += d[i]; }
    return (v < 0 ? "-" : "") + out;
}

std::string BuildLine(const std::string& spec, const Parts& p, const LineStyle& s)
{
    std::string out, part;
    for (size_t i = 0; i <= spec.size(); i++)
    {
        if (i < spec.size() && spec[i] != '+') { part += spec[i]; continue; }
        while (!part.empty() && part.back() == ' ') part.pop_back();   // allow "character + stars"
        while (!part.empty() && part[0] == ' ') part.erase(0, 1);
        std::string k = part; for (char& c : k) if (c >= 'A' && c <= 'Z') c += 32;
        std::string text = k == "activity" ? (s.hideArea ? p.activityHidden : p.activity) : k == "character" ? p.character
            : k == "region" ? (s.hideArea ? "" : p.region) : k == "place" ? (s.hideArea ? "" : p.place)
            : k == "vehicle" ? p.vehicle : k == "weather" ? p.weather
            : k == "time" || k == "speed" || k == "stars" || k == "cash" || k == "bank" || k == "bag" || k == "progress" ? ""
            : k == "build" ? p.build + (s.buildVersion && !p.buildVersion.empty() ? " " + p.buildVersion : "") : part;
        char b[32];
        if (k == "time" && s.changing && p.hour >= 0 && p.hour < 24 && p.minute >= 0 && p.minute < 60)
        {
            if (s.twelveHour) snprintf(b, sizeof b, "%d:%02d %s", p.hour % 12 ? p.hour % 12 : 12, p.minute, p.hour < 12 ? "AM" : "PM");
            else snprintf(b, sizeof b, "%02d:%02d", p.hour, p.minute);
            text = b;
        }
        if (k == "speed" && s.changing && p.speed >= 0)
            text = std::to_string((int)lroundf(p.speed * (s.kmh ? 3.6f : 2.23694f))) + (s.kmh ? " km/h" : " mph");
        if (k == "stars") for (int n = 0; n < p.wanted; n++) text += s.star;
        if (k == "cash" && p.cash >= 0) text = Fill(s.cashFormat, Dollars(p.cash));
        if (k == "bank" && p.bank >= 0) text = Fill(s.bankFormat, Dollars(p.bank));
        if (k == "bag" && p.bag > 0) text = Fill(s.bagFormat, Dollars(p.bag));  // nothing without a bag
        if (k == "progress" && p.progress >= 0) { snprintf(b, sizeof b, "%.*f%%", s.progressDecimal ? 1 : 0, p.progress); text = Fill(s.progressFormat, b); }
        if (!text.empty()) out += (out.empty() ? "" : s.separator) + text;
        part.clear();
    }
    return out;
}

// details = line 2, state = line 3.
struct Presence { std::string details, state; const char* image; const char* imageText; std::string key; };  // key: the lines without the clock

static SRWLOCK settingsLock = SRWLOCK_INIT;  // guards Settings values and lastParts across the game thread and the window thread
static Parts lastParts;
Parts LastParts() { AcquireSRWLockShared(&settingsLock); Parts p = lastParts; ReleaseSRWLockShared(&settingsLock); return p; }

// Reads everything a line can show. The activity text is built here because it depends on the Text settings.
// ---------- money: the money HUD's own totals ----------
// The money HUD (map, weapon wheel) reads one story-script object: its class has type 0x8DEBFB98 at +0x18, and it holds
// cash (i32 +0x08), bank (i32 +0x0C, both bank accounts) and the money in the bags you carry (i32 +0x30). It lives in the
// script heap (base at image+0xABCE1E8), with no fixed path to it, so the heap is searched for that class once and the
// find is kept while it stays valid. Found and checked live on 2026-12-21 (game build 1.0.2.1).
static BYTE* hudMoney;
static UINT64 hudMoneyClass;
static DWORD hudMoneyRetry;

// Like SafeCopy, but a bad address just fails: no exception, so searching many guesses stays quiet for the runner.
static bool ProbeCopy(void* dst, const void* src, size_t n)
{
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), src, dst, n, &got) && got == n;
}

static BYTE* FindHudMoney()
{
    BYTE* heap = nullptr;
    MEMORY_BASIC_INFORMATION mi;
    if (!SafeCopy(&heap, gameBase + 0xABCE1E8, 8) || !heap || !VirtualQuery(heap, &mi, sizeof mi) || mi.State != MEM_COMMIT) return nullptr;
    // shortcut: only the heap's first region (13 MB in testing); search the following regions too if it's ever missed
    const size_t size = std::min<size_t>((BYTE*)mi.BaseAddress + mi.RegionSize - heap, 64 << 20) & ~size_t(7);
    std::vector<UINT64> mem(size / 8);
    if (!ProbeCopy(mem.data(), heap, size)) return nullptr;
    const UINT64 lo = UINT64(heap), hi = lo + size, image = UINT64(gameBase);
    std::unordered_set<UINT64> tried;
    for (size_t i = 0; i < mem.size(); i++)
    {
        const UINT64 v = mem[i];
        // a class lives outside the heap and outside the game file; objects start with their class
        if (v < 0x10000 || v > 0x7FFFFFFFFFFF || (v & 7) || (v >= lo && v < hi) || (v >= image && v < image + 0xB06D000)) continue;
        if (v != hudMoneyClass)
        {
            if (hudMoneyClass || !tried.insert(v).second) continue;
            UINT32 type = 0;
            if (!ProbeCopy(&type, (void*)(v + 0x18), 4) || type != 0x8DEBFB98) continue;
            hudMoneyClass = v;
        }
        char found[64]; snprintf(found, sizeof found, "money: found the HUD totals at heap+0x%zx", i * 8); Log(found);
        return heap + i * 8;
    }
    return nullptr;
}

static void ReadMoney(Parts& p)
{
    int f[13];  // the object's first 0x34 bytes
    if (hudMoney && (!SafeCopy(f, hudMoney, sizeof f) || *(UINT64*)f != hudMoneyClass)) hudMoney = nullptr;  // freed or moved
    if (!hudMoney && GetTickCount() - hudMoneyRetry >= 20000)
    {
        hudMoneyRetry = GetTickCount();
        hudMoney = FindHudMoney();
        if (hudMoney && !SafeCopy(f, hudMoney, sizeof f)) hudMoney = nullptr;
    }
    if (!hudMoney || f[2] < 0 || f[3] < 0 || f[12] < 0) return;
    p.cash = f[2]; p.bank = f[3]; p.bag = f[12];
}

// ---------- story progress: the completion % in the newest save's header ----------
// A save is <data>\<title id>\saves\<user>\<container>\SARC*\v*\0 and starts "ASAV"; the % is a float at 0x158.
static void NewestSave(std::string dir, const char* const* rest, std::string& best, FILETIME& bestTime)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\" + *rest).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do
    {
        if (fd.cFileName[0] == '.') continue;
        const std::string path = dir + "\\" + fd.cFileName;
        if (!rest[1]) { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && CompareFileTime(&fd.ftLastWriteTime, &bestTime) > 0) { best = path; bestTime = fd.ftLastWriteTime; } }
        else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) NewestSave(path, rest + 1, best, bestTime);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

static float StoryProgress()
{
    static float pct = -1;
    static DWORD last = 0;
    if (last && GetTickCount() - last < 30000) return pct;  // saves happen every few minutes at most
    last = GetTickCount() | 1;
    // shortcut: the known runners' save folders, newest save of any of them; add a runner here when its saves aren't found
    std::vector<std::string> roots;
    char b[MAX_PATH];
    if (GetEnvironmentVariableA("LARP_DATA_DIR", b, MAX_PATH)) roots.push_back(b);
    if (GetEnvironmentVariableA("APPDATA", b, MAX_PATH)) roots.push_back(std::string(b) + "\\app.skuza.vodka\\data");
    if (GetEnvironmentVariableA("LOCALAPPDATA", b, MAX_PATH)) roots.push_back(std::string(b) + "\\victory\\data");
    if (OnWine() && GetEnvironmentVariableA("HOME", b, MAX_PATH) && b[0] == '/')
    {
        std::string home = std::string("Z:") + b;
        for (char& c : home) if (c == '/') c = '\\';
        roots.push_back(home + "\\.local\\share\\vodka\\data");
    }
    static const char* const pattern[] = { "*", "saves", "*", "*", "SARC*", "v*", "0", nullptr };
    std::string best; FILETIME bestTime{};
    for (auto& r : roots) NewestSave(r, pattern, best, bestTime);
    pct = -1;
    HANDLE f = best.empty() ? INVALID_HANDLE_VALUE : CreateFileA(best.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return pct;
    char hdr[0x15C]; DWORD n = 0;
    if (ReadFile(f, hdr, sizeof hdr, &n, nullptr) && n == sizeof hdr && !memcmp(hdr, "ASAV", 4))
    {
        float v; memcpy(&v, hdr + 0x158, 4);
        if (v >= 0 && v <= 100) pct = v;
    }
    CloseHandle(f);
    return pct;
}

static Parts ReadParts()
{
    Parts p;
    p.who = gameBase ? Character() : 0;
    if (!p.who) return p;  // no protagonist yet = main menu (or a loading screen)
    p.inGame = true;
    Player pl = ReadPlayer();
    Where w = pl.placed ? WhereAt(pl.pos) : Where{};
    bool onWater = pl.travel == Travel::Sail || pl.travel == Travel::Swim;
    p.region = onWater && *w.water ? w.water : w.area;   // a boat in Catalan Bay is sailing through Catalan Bay
    p.place = onWater && *w.water ? w.water : *w.place ? w.place : w.area;
    p.vehicle = VehicleName(pl.model);
    p.weather = WeatherName();
    p.speed = VehicleSpeed(pl);
    p.wanted = pl.wanted;
    ReadMoney(p);
    p.progress = StoryProgress();
    Build build = CurrentBuild(); p.build = Get("BuildName").empty() ? build.name : Get("BuildName"); p.buildVersion = build.version;
    if (clockHours && (!SafeCopy(&p.hour, clockHours, 4) || !SafeCopy(&p.minute, clockMinutes, 4))) p.hour = p.minute = -1;
    p.character = Get(p.who == 'J' ? "JasonText" : "LuciaText");
    std::string activity = Get(pl.travel == Travel::Fly ? "FlyingText" : pl.travel == Travel::Sail ? "SailingText"
        : pl.travel == Travel::Drive ? "DrivingText" : pl.travel == Travel::Ride ? "RidingText"
        : pl.travel == Travel::Cycle ? "CyclingText" : pl.travel == Travel::Swim ? "SwimmingText" : "ExploringText");
    BYTE onMission = 0;
    if (missionFlag && SafeCopy(&onMission, missionFlag, 1) && onMission)
    {
        const char* name = MissionName();
        activity = Get(*name ? "MissionFormat" : "MissionText");
        size_t at = activity.find("%s");  // not snprintf: the format comes from the player's ini
        if (*name && at != std::string::npos) activity.replace(at, 2, name);
    }
    auto fill = [&](std::string a, const std::string& region, const std::string& place) {
        const std::string& fallback = Get("RegionFallback");
        for (size_t at; (at = a.find("{region}")) != std::string::npos; ) a.replace(at, 8, region.empty() ? fallback : region);
        for (size_t at; (at = a.find("{place}")) != std::string::npos; ) a.replace(at, 7, place.empty() ? fallback : place);
        return a;
    };
    p.activity = fill(activity, p.region, p.place);
    p.activityHidden = fill(activity, "", "");
    return p;
}

static Presence Read()
{
    Parts p = ReadParts();
    AcquireSRWLockExclusive(&settingsLock); lastParts = p; ReleaseSRWLockExclusive(&settingsLock);
    if (!p.inGame) return { Get("MenuText"), "", "", "", Get("MenuText") };
    LineStyle s = StyleFromSettings();
    Presence r{ BuildLine(LineSpec(2), p, s), BuildLine(LineSpec(3), p, s), p.who == 'J' ? JasonImage : LuciaImage, p.who == 'J' ? JasonName : LuciaName };
    if (!_stricmp(Get("CharacterPicture").c_str(), "no")) r.image = "";
    s.changing = false;
    r.key = BuildLine(LineSpec(2), p, s) + " | " + BuildLine(LineSpec(3), p, s);
    return r;
}

// ---------- Discord IPC ----------

// Frame: int32 opcode, int32 length (little-endian), UTF-8 JSON
static bool Send(int op, const std::string& json)
{
    std::string frame(8, '\0');
    int len = (int)json.size();
    memcpy(&frame[0], &op, 4);
    memcpy(&frame[4], &len, 4);
    frame += json;
    if (sock != INVALID_SOCKET)
        return send(sock, frame.data(), (int)frame.size(), 0) == (int)frame.size();
    DWORD n;
    return WriteFile(pipe, frame.data(), (DWORD)frame.size(), &n, nullptr) && n == frame.size();
}

static bool ReadExact(void* buf, DWORD size)
{
    for (DWORD got = 0, n; got < size; got += n)
        if (sock != INVALID_SOCKET)
        {
            int r = recv(sock, (char*)buf + got, int(size - got), 0);
            if (r <= 0) return false;
            n = DWORD(r);
        }
        else if (!ReadFile(pipe, (char*)buf + got, size - got, &n, nullptr) || n == 0) return false;
    return true;
}

// Returns the reply body, or "" if the pipe broke or Discord closed it (opcode 2).
static std::string Receive()
{
    int header[2];
    if (!ReadExact(header, 8) || header[1] < 0 || header[1] > 1 << 20) return "";
    std::string body(header[1], '\0');
    if (!ReadExact(&body[0], header[1]) || header[0] == 2) return "";
    return body;
}

static void Disconnect()
{
    if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
    if (sock != INVALID_SOCKET) closesocket(sock);
    pipe = INVALID_HANDLE_VALUE;
    sock = INVALID_SOCKET;
}

bool OnWine() { return GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != nullptr; }

static bool Handshake(const std::string& name)
{
    std::string ready = Send(0, std::string("{\"v\":1,\"client_id\":\"") + AppId + "\"}") ? Receive() : "";
    if (ready.find("\"READY\"") != std::string::npos) { Log("connected to " + name); return true; }
    Log("handshake rejected on " + name + ": " + ready);
    Disconnect();
    return false;
}

// Under Wine/Proton, Linux Discord (and Vesktop/arRPC) listen on Unix sockets, not Windows pipes. Wine's winsock maps
// AF_UNIX paths from Windows form, so the Linux path is reached through Z:, which runners map to /.
static bool ConnectUnix()
{
    static bool started = false, told = false;
    if (!started) { WSADATA w; started = WSAStartup(MAKEWORD(2, 2), &w) == 0; }
    char run[MAX_PATH] = "/run/user/1000";
    GetEnvironmentVariableA("XDG_RUNTIME_DIR", run, sizeof run);  // Wine passes the Linux environment through
    std::string base = std::string("Z:") + run;
    for (char& c : base) if (c == '/') c = '\\';
    std::string tried;
    for (const char* sub : { "", "\\app\\com.discordapp.Discord", "\\.flatpak\\dev.vencord.Vesktop\\xdg-run", "\\snap.discord" })
        for (int i = 0; i < 10; i++)
        {
            std::string name = base + sub + "\\discord-ipc-" + std::to_string(i);
            sockaddr_un a{ AF_UNIX };
            if (name.size() >= sizeof a.sun_path) continue;
            memcpy(a.sun_path, name.c_str(), name.size() + 1);
            sock = socket(AF_UNIX, SOCK_STREAM, 0);
            if (sock == INVALID_SOCKET) { if (!told) Log("Wine: no AF_UNIX sockets (" + std::to_string(WSAGetLastError()) + ")"); told = true; return false; }
            if (connect(sock, (sockaddr*)&a, sizeof a) == 0) { if (Handshake(name)) return true; continue; }
            if (i == 0) tried += " " + name + " (" + std::to_string(WSAGetLastError()) + ")";
            closesocket(sock); sock = INVALID_SOCKET;
        }
    if (!told) Log("Wine: no Discord socket found; tried" + tried);  // once, not every retry
    told = true;
    return false;
}

static bool Connect()
{
    for (int i = 0; i < 10; i++)
    {
        std::string name = "\\\\.\\pipe\\discord-ipc-" + std::to_string(i);
        pipe = CreateFileA(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (pipe != INVALID_HANDLE_VALUE && Handshake(name)) return true;
    }
    return OnWine() && ConnectUnix();
}

// Text is JSON-escaped: it can come from the player's ini.
static void Field(std::string& s, const char* key, const char* value)
{
    if (!*value) return;
    s += std::string(",\"") + key + "\":\"";
    for (const char* c = value; *c; c++)
        if (*c == '"' || *c == '\\') { s += '\\'; s += *c; }
        else if ((BYTE)*c < 0x20) s += ' ';
        else s += *c;
    s += '"';
}

// Discord rejects the whole status if a line is under 2 or over 128 bytes: drop short ones, cut long ones on a UTF-8 boundary.
static std::string Clip(std::string s, size_t max = 128)
{
    if (s.size() < 2) return "";
    if (s.size() > max) { size_t n = max; while (n && ((BYTE)s[n] & 0xC0) == 0x80) n--; s.resize(n); }
    return s;
}

static bool SendActivity(long long startMs, const Presence& p)
{
    std::string assets;  // each Field adds a leading comma; drop the first one
    Field(assets, "large_image", LargeImage);
    Field(assets, "large_text", LargeText);
    if (*p.image) { Field(assets, "small_image", p.image); Field(assets, "small_text", p.imageText); }
    std::string activity = "{\"type\":0,\"timestamps\":{\"start\":" + std::to_string(startMs) + "}";
    if (!assets.empty()) activity += ",\"assets\":{" + assets.substr(1) + "}";
    Field(activity, "name", GameTitle(_stricmp(Get("ShowPC").c_str(), "no") != 0).c_str());
    Field(activity, "details", Clip(p.details).c_str());
    Field(activity, "state", Clip(p.state).c_str());
    std::string buttons;
    for (const char* n : { "1", "2" })
    {
        std::string label = Clip(Get((std::string("Button") + n + "Label").c_str()), 32);
        const std::string& url = Get((std::string("Button") + n + "Url").c_str());
        if (label.empty() || url.compare(0, 8, "https://") || url.size() > 512) continue;
        std::string b; Field(b, "label", label.c_str()); Field(b, "url", url.c_str());
        buttons += ",{" + b.substr(1) + "}";
    }
    if (!buttons.empty()) activity += ",\"buttons\":[" + buttons.substr(1) + "]";
    activity += "}";

    std::string msg = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" + std::to_string(GetCurrentProcessId())
        + ",\"activity\":" + activity + "},\"nonce\":\"" + std::to_string(++nonce) + "\"}";
    std::string reply = Send(1, msg) ? Receive() : "";
    if (reply.empty() || reply.find("\"evt\":\"ERROR\"") != std::string::npos)
    {
        Log("SET_ACTIVITY failed: " + reply);
        return false;
    }
    return true;
}

static long long ProcessStartUnixMs()
{
    FILETIME created, a, b, c;
    GetProcessTimes(GetCurrentProcess(), &created, &a, &b, &c);
    ULARGE_INTEGER t; t.LowPart = created.dwLowDateTime; t.HighPart = created.dwHighDateTime;
    return (long long)((t.QuadPart - 116444736000000000ULL) / 10000); // FILETIME (1601, 100ns) -> unix ms
}

// Reads VI-Presence.ini (beside the DLL); writes it with the defaults first if it doesn't exist.

static FILETIME iniTime;      // its last-write time when it was read, to notice saves
static void LoadSettings()
{
    strcpy_s(path, logPath);
    strcpy_s(strrchr(path, '.'), 5, ".ini");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES)
    {
        // First line is a comment, so a UTF-8 BOM added by an editor can't break the first [section].
        std::string ini = "; ===== VI-Presence settings =====\r\n"
            "; Save this file and your Discord status changes within a few seconds, even while you play.\r\n"
            "; Lines starting with ; are notes. Delete this file to get all defaults back.\r\n", section;
        for (auto& s : Settings)
        {
            if (section != s.section) { section = s.section; ini += "\r\n[" + section + "]\r\n"; }
            if (s.help && *s.help == ';') ini += std::string(s.help) + "\r\n";  // a note that belongs to the step above
            else if (s.help) ini += std::string(ini.compare(ini.size() - 3, 3, "]\r\n") ? "\r\n" : "") + "; " + s.help + "\r\n";
            std::string v = s.def;  // quoted when it starts or ends with a space, which Windows would trim otherwise
            ini += std::string(s.key) + "=" + (!v.empty() && (v[0] == ' ' || v.back() == ' ') ? "\"" + v + "\"" : v) + "\r\n";
        }
        HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
        DWORD n; if (f != INVALID_HANDLE_VALUE) { WriteFile(f, ini.data(), (DWORD)ini.size(), &n, nullptr); CloseHandle(f); Log("wrote default settings"); }
    }
    AcquireSRWLockExclusive(&settingsLock);  // the settings window reads these from its own thread
    for (auto& s : Settings)
    {
        char b[1024];
        GetPrivateProfileStringA(s.section, s.key, s.def, b, sizeof b, path);
        s.value = b;
    }
    ReleaseSRWLockExclusive(&settingsLock);
    WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExA(path, GetFileExInfoStandard, &a)) iniTime = a.ftLastWriteTime;
    Log("settings: Preset=" + Get("Preset") + ", Line2=" + LineSpec(2) + ", Line3=" + LineSpec(3));
}

// ---------- for the settings window (menu.cpp) ----------
std::string GameTitle(bool withPc)
{
    std::string t = Name;
    if (!withPc && t.size() > 5 && !t.compare(t.size() - 5, 5, " (PC)")) t.resize(t.size() - 5);
    return t;
}
std::string SettingValue(const char* key) { AcquireSRWLockShared(&settingsLock); std::string v = Get(key); ReleaseSRWLockShared(&settingsLock); return v; }
const char* SettingsPath() { return path; }
void SaveSetting(const char* section, const char* key, std::string v)
{
    if (!v.empty() && (v[0] == ' ' || v.back() == ' ')) v = "\"" + v + "\"";  // Windows trims unquoted outer spaces
    WritePrivateProfileStringA(section, key, v.c_str(), path);  // the same byte-for-byte path GetPrivateProfileStringA reads
}
static long long startMs;
long long StartUnixMs() { return startMs; }

static DWORD WINAPI Run(LPVOID)
{
    Log("started, version " VI_PRESENCE_VERSION);
    LoadSettings();
    StartMenu();
    if (Joaat("WORLD") != 0x9099ABE4) Log("BUG: joaat self-check failed, mission names won't match");
    {   // weather.h / vehicles.h tables: hurricane is named, bikes and bicycles are tagged
        bool hurricane = false; int r = 0, c = 0;
        for (auto& w : Weathers) hurricane |= w.hash == Joaat("HURRICANE") && !strcmp(w.name, "Hurricane");
        for (auto& v : Vehicles) { r += v.kind == 'R'; c += v.kind == 'C'; }
        if (!hurricane || !r || !c) Log("BUG: weather/vehicle table self-check failed");
    }
    {   // self-check of the line builder and JSON/Discord text handling
        LineStyle ls; ls.separator = " | "; ls.star = "*";
        Parts pt; pt.activity = "Driving"; pt.activityHidden = "Hidden"; pt.region = "Hamlet"; pt.wanted = 2; pt.vehicle = "Banshee";
        pt.speed = 10; pt.hour = 14; pt.minute = 5;
        std::string j;
        Field(j, "k", "a\"b\\c\n");
        bool ok = BuildLine(" Activity + stars+Hi there ", pt, ls) == "Driving | ** | Hi there"
            && BuildLine("vehicle+speed+time", pt, ls) == "Banshee | 22 mph | 14:05"
            && Clip("x").empty() && Clip(std::string(130, 'a')).size() == 128 && Clip("ab\xE2\x98\x85\xE2\x98\x85", 3) == "ab" && Clip("ab\xE2\x98\x85\xE2\x98\x85", 6) == "ab\xE2\x98\x85"
            && j == ",\"k\":\"a\\\"b\\\\c \"";
        ls.twelveHour = ls.kmh = true;
        ok = ok && BuildLine("speed+time", pt, ls) == "36 km/h | 2:05 PM";
        ls.hideArea = true; ls.changing = false;
        ok = ok && BuildLine("activity+region+time+speed", pt, ls) == "Hidden";
        pt.wanted = 0; ok = ok && BuildLine("stars", pt, ls).empty() && BuildLine("", pt, ls).empty();
        pt.cash = 1009; pt.bank = 99097; pt.bag = 0; pt.progress = 45.54f;
        ok = ok && BuildLine("cash+bank+bag+progress", pt, ls) == "$1,009 | Bank $99,097 | 45.5% complete"
            && Dollars(0) == "0" && Dollars(999) == "999" && Dollars(1000) == "1,000" && Dollars(123456789) == "123,456,789";
        ls.progressDecimal = false; ok = ok && BuildLine("progress", pt, ls) == "46% complete";
        pt.bag = 480; ls.bagFormat = "%s in bags"; ok = ok && BuildLine("bag", pt, ls) == "480 in bags";
        pt.build = "LarpCity"; pt.buildVersion = "v1.3.1"; ok = ok && BuildLine("build", pt, ls) == "LarpCity v1.3.1";
        ls.buildVersion = false; ok = ok && BuildLine("build", pt, ls) == "LarpCity";
        Build c = BuildFromCaption("Game Title | LarpCity v1.3.1-rc.3 60 fps 16.6 ms/frame"), l = BuildFromCaption("Game Title | larp 60 fps 16.6 ms/frame"),
            f = BuildFromFiles("D:\\Ports\\x\\bin\\larp-znver5.exe", "", "LarpMoreBetter 0.8.1 for Windows x64\nversion=0.8.1", "", ""),
            v = BuildFromFiles("D:\\Game 1.0.2.1\\vodka-rdna\\target\\release\\vodka.exe", "", "", "# VODKA", "\n## 1.5.0-pre.2 - x"),
            t = BuildFromFiles("D:\\t\\runner\\tequila.exe", "", "build: TEQUILA-3.1.1\nrelease: 3.1.1", "", ""),
            h = BuildFromFiles("D:\\Ports\\Mine\\larp.exe", "companyname\n\nlarp-more-better\nproductversion\n\n0.9.1\n", "", "", "");
        ok = ok && c.name == "LarpCity" && c.version == "v1.3.1-rc.3" && l.name.empty() && f.name == "LarpMoreBetter" && f.version == "v0.8.1"
            && v.name == "VODKA-RDNA" && v.version == "v1.5.0-pre.2" && t.name == "tequila" && t.version == "v3.1.1"
            && h.name == "larp-more-better" && h.version == "v0.9.1";
        float bayside[3] = { -488, 1252, 5 }, lento[3] = { -2275.6f, -5709, 3 }, gellhorn[3] = { -6373.7f, 3844, 5 }, sea[3] = { 9000, 9000, 0 };
        Where b = WhereAt(bayside), k = WhereAt(lento), g = WhereAt(gellhorn), s = WhereAt(sea);
        ok = ok && !strcmp(b.area, "Vice City") && !strcmp(b.place, "Bayside") && !strcmp(k.area, "Key Lento") && !strcmp(k.water, "Gambit Bay")
            && !strcmp(g.area, "Port Gellhorn") && !*s.area && !*s.place && !strcmp(s.water, "Atlantic Ocean");
        Log(ok ? "self-check ok" : "BUG: line builder self-check failed");
    }
    long long start = startMs = ProcessStartUnixMs();
    std::string shown = "\n", shownKey = shown; // impossible values, so the first pass always sends
    DWORD lastSend = 0;
    for (;;)
    {
        if (!gameBase && (gameBase = FindGame())) ResolveGame(gameBase);
        WIN32_FILE_ATTRIBUTE_DATA a;
        if (GetFileAttributesExA(path, GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &iniTime))
        {
            Log("settings file saved, reloading");
            LoadSettings();
            shownKey = "\n";  // resend now, even if the lines didn't change (e.g. only a button did)
        }
        Presence p = Read();
        std::string now = p.details + " | " + p.state;
        DWORD since = GetTickCount() - lastSend;
        if (p.key != shownKey || (now != shown && since >= ClockMs) || since >= RefreshMs)
        {
            if (pipe == INVALID_HANDLE_VALUE && sock == INVALID_SOCKET) Connect();
            if ((pipe != INVALID_HANDLE_VALUE || sock != INVALID_SOCKET) && SendActivity(start, p))
            {
                if (p.key != shownKey) Log("presence: " + now);  // clock-only changes aren't logged
                shown = now; shownKey = p.key;
            }
            else Disconnect();
            lastSend = GetTickCount();
        }
        Sleep(PollMs);
    }
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(self);
        GetModuleFileNameA(self, logPath, MAX_PATH);
        char* slash = strrchr(logPath, '\\') + 1;
        strcpy_s(slash, MAX_PATH - (slash - logPath), "VI-Presence.log");
        CloseHandle(CreateThread(nullptr, 0, Run, nullptr, 0, nullptr));
    }
    return TRUE;
}

// Test without the game: rundll32 VI-Presence.dll,Test [path\to\game_scarlett_master.exe]
// Shows the presence and the settings window until you close it; with the exe path it also maps the game file to check that
// FindGame/ResolveGame match.
extern "C" __declspec(dllexport) void CALLBACK Test(HWND, HINSTANCE, LPSTR cmd, int)
{
    if (cmd && *cmd) LoadLibraryExA(cmd, nullptr, DONT_RESOLVE_DLL_REFERENCES);
    char page[4] = "0"; GetEnvironmentVariableA("VIPRESENCE_PAGE", page, sizeof page);  // which page to open the window on
    Sleep(1000); OpenMenu(atoi(page));
    for (int i = 0; i < 3600 && MenuOpen(); i++) Sleep(500);  // until the window is closed (at most 30 minutes)
}
