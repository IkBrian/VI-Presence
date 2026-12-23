// The F12 settings window: its own borderless window (D3D11 + Dear ImGui), styled like VI Trainer. It never touches the
// game: every choice is written to VI-Presence.ini, which the game thread reloads, and the Discord card on the right is
// built with the same BuildLine as the real status, so it shows exactly what your friends will see.
#include <windows.h>
#include <d3d11.h>
#include <GL/gl.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <urlmon.h>
#include <wincodec.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <initializer_list>
#include <string>
#include <thread>
#include <vector>

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_opengl2.h"
#include "imgui_impl_win32.h"
#include "presence.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

const unsigned char kLucideFont[] = {
#include "lucide_font.inc"
};

// ---------- Lucide icons (codepoints from lucide-static, as in VI Trainer) ----------
struct Icon { char s[4]; };
constexpr Icon icon(unsigned cp) { return {{char(0xE0 | (cp >> 12)), char(0x80 | ((cp >> 6) & 0x3F)), char(0x80 | (cp & 0x3F)), 0}}; }
constexpr ImWchar kIconRanges[] = {0xE000, 0xE5FF, 0};
namespace ic {
constexpr Icon user = icon(0xe19f), map_pin = icon(0xe111), car = icon(0xe1d5), settings = icon(0xe154), shield = icon(0xe158),
               navigation = icon(0xe123), gauge = icon(0xe1bf), clock = icon(0xe087), x = icon(0xe1b2), check = icon(0xe06c),
               keyboard = icon(0xe284), folder = icon(0xe0d7), cloud_sun = icon(0xe216), activity = icon(0xe038),
               sparkles = icon(0xe412), trash = icon(0xe18e), arrow_up = icon(0xe04a), timer = icon(0xe1e0), bell = icon(0xe059),
               wallet = icon(0xe204), landmark = icon(0xe23a), briefcase = icon(0xe062), book_open = icon(0xe05f);
}

// ---------- VI Trainer's GTA VI palette ----------
ImVec4 rgb(int hex, float a = 1.0f) { return ImVec4(((hex >> 16) & 0xFF) / 255.0f, ((hex >> 8) & 0xFF) / 255.0f, (hex & 0xFF) / 255.0f, a); }
const ImVec4 kViolet = rgb(0x3b146b), kPurple = rgb(0x7b208f), kMagenta = rgb(0xc9349b), kCoralPink = rgb(0xf36a78),
             kCoral = rgb(0xf87572), kOrange = rgb(0xff9b55), kYellow = rgb(0xffb458);
const ImVec4 kPage = rgb(0x12081f), kCard = rgb(0x1c0d33), kRaised = rgb(0x281347), kAccentBg = rgb(0x351862);
const ImVec4 kBorder = rgb(0x3a1d63), kText = rgb(0xfff4ee), kMuted = rgb(0xc3abd8), kInk = rgb(0x1d0a33);
const ImVec4 kBrand = kCoralPink, kGood = rgb(0x4fe0a6), kWarn = kYellow;

ImU32 col(const ImVec4& c, float alpha = 1.0f) { return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * alpha)); }
ImVec4 lerp(const ImVec4& a, const ImVec4& b, float t) { return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t); }

// A rounded rectangle with a gradient: a white rounded rect whose vertices are recoloured, keeping their edge alpha.
void gradient_rect(ImDrawList* dl, ImVec2 a, ImVec2 b, std::initializer_list<ImVec4> stops, float rounding, float alpha = 1.0f, bool vertical = false)
{
    const int start = dl->VtxBuffer.Size;
    dl->AddRectFilled(a, b, IM_COL32_WHITE, rounding);
    const std::vector<ImVec4> c(stops);
    for (int i = start; i < dl->VtxBuffer.Size; ++i)
    {
        ImDrawVert& v = dl->VtxBuffer[i];
        const float span = vertical ? b.y - a.y : b.x - a.x;
        const float t = std::clamp(span > 0 ? ((vertical ? v.pos.y - a.y : v.pos.x - a.x) / span) : 0.0f, 0.0f, 1.0f) * (c.size() - 1);
        const size_t k = std::min(static_cast<size_t>(t), c.size() - 2);
        ImVec4 out = lerp(c[k], c[k + 1], t - k);
        out.w *= alpha * ((v.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
        v.col = ImGui::ColorConvertFloat4ToU32(out);
    }
}
void sunset(ImDrawList* dl, ImVec2 a, ImVec2 b, float rounding, float alpha = 1.0f) { gradient_rect(dl, a, b, {kMagenta, kCoralPink, kOrange}, rounding, alpha); }

constexpr float kWidth = 420, kHeader = 54;
float kHeight = 600;  // made smaller on short screens when the window is created

HWND g_window{}, g_game{};
ID3D11Device* g_device{};
ID3D11DeviceContext* g_context{};
IDXGISwapChain* g_swap{};
ID3D11RenderTargetView* g_target{};
HDC g_dc{};    // OpenGL instead of D3D11 under Wine (see create_gl)
bool g_gl{};
ImFont *g_body{}, *g_bold{}, *g_title{}, *g_small{}, *g_icon{};
bool g_drag_zone{};
std::atomic<bool> g_visible{false};

enum class Page { Look, Lines, Options };
Page g_page = Page::Look;

std::string g_decimal;  // ProgressDecimal, kept like g_set below

// ---------- the settings this window edits: a local copy, written to the ini on every change ----------
struct Local { std::string preset, line2, line3, time, speed, separator, star, button1, showPc, updates, picture; } g_set;
void load_settings()
{
    g_decimal = SettingValue("ProgressDecimal");
    g_set = {SettingValue("Preset"), SettingValue("Line2"), SettingValue("Line3"), SettingValue("TimeFormat"), SettingValue("SpeedUnit"),
             SettingValue("Separator"), SettingValue("StarText"), SettingValue("Button1Label"), SettingValue("ShowPC"), SettingValue("CheckUpdates"),
             SettingValue("CharacterPicture")};
}
std::string g_build_version;  // BuildVersion, kept like g_set
void save(const char* section, const char* key, std::string& field, const std::string& value)
{
    field = value;
    SaveSetting(section, key, value);
}
LineStyle style_now()
{
    LineStyle s;
    s.separator = g_set.separator; s.star = g_set.star; s.twelveHour = g_set.time == "12h";
    s.progressDecimal = _stricmp(g_decimal.c_str(), "no") != 0;
    s.kmh = !_stricmp(g_set.speed.c_str(), "kmh") || !_stricmp(g_set.speed.c_str(), "km/h");
    s.hideArea = !_stricmp(g_set.preset.c_str(), "streamer");
    s.buildVersion = _stricmp(g_build_version.c_str(), "no") != 0;
    s.cashFormat = SettingValue("CashFormat"); s.bankFormat = SettingValue("BankFormat");
    s.bagFormat = SettingValue("BagFormat"); s.progressFormat = SettingValue("ProgressFormat");
    return s;
}
std::string spec_now(int line)
{
    const char* p = PresetLine(g_set.preset, line);
    return p ? p : line == 2 ? g_set.line2 : g_set.line3;
}
// Editing lines while a preset is on: start from the preset's lines so nothing jumps.
void to_custom()
{
    if (!PresetLine(g_set.preset, 2)) return;
    save("Lines", "Line2", g_set.line2, PresetLine(g_set.preset, 2));
    save("Lines", "Line3", g_set.line3, PresetLine(g_set.preset, 3));
    save("Lines", "Preset", g_set.preset, "");
}

// What lines show while you're not in the game yet: an example, so every choice has something to show.
Parts example_parts()
{
    Parts p;
    p.inGame = true; p.who = 'L';
    p.activity = "Driving through Vice City"; p.activityHidden = "Driving through Leonida";
    p.character = SettingValue("LuciaText"); p.region = "Vice City"; p.place = "Ocean Beach"; p.vehicle = "Bravado Bison";
    p.weather = "Sunny"; p.hour = 14; p.minute = 5; p.speed = 32.2f; p.wanted = 2;
    p.cash = 1009; p.bank = 99097; p.bag = 480; p.progress = 45.5f; p.build = "LarpCity"; p.buildVersion = "v1.3.1";
    return p;
}

// ---------- images for the Discord card: downloaded once in the background (the same URLs Discord shows) ----------
struct Picture { const char* url; std::vector<unsigned char> rgba; int w = 0, h = 0; std::atomic<bool> ready{false}; ID3D11ShaderResourceView* srv = nullptr; GLuint gl = 0; };
Picture g_pictures[3];  // large image, Jason badge, Lucia badge
std::atomic<bool> g_pictures_started{false};

void load_picture(Picture& p)
{
    if (!p.url || !*p.url) return;
    std::wstring url(p.url, p.url + strlen(p.url));
    wchar_t file[MAX_PATH];
    if (FAILED(URLDownloadToCacheFileW(nullptr, url.c_str(), file, MAX_PATH, 0, nullptr))) return;
    IWICImagingFactory* wic = nullptr; IWICBitmapDecoder* dec = nullptr; IWICBitmapFrameDecode* frame = nullptr; IWICFormatConverter* conv = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic))) &&
        SUCCEEDED(wic->CreateDecoderFromFilename(file, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &dec)) &&
        SUCCEEDED(dec->GetFrame(0, &frame)) && SUCCEEDED(wic->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)))
    {
        UINT w = 0, h = 0;
        conv->GetSize(&w, &h);
        if (w && h && w <= 2048 && h <= 2048)
        {
            p.rgba.resize(size_t(w) * h * 4);
            if (SUCCEEDED(conv->CopyPixels(nullptr, w * 4, UINT(p.rgba.size()), p.rgba.data()))) { p.w = int(w); p.h = int(h); p.ready = true; }
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (dec) dec->Release();
    if (wic) wic->Release();
}
// ---------- update check: once per game start, in the background ----------
std::string g_update;  // the newer release's tag (v1.6.0), or "" while there is none
std::atomic<bool> g_update_ready{false};

// "v1.10.0" > "v1.9.2": compares major, minor, patch as numbers
bool newer(const char* tag, const char* mine)
{
    int a[3]{}, b[3]{};
    if (sscanf_s(tag, "v%d.%d.%d", &a[0], &a[1], &a[2]) < 2 || sscanf_s(mine, "%d.%d.%d", &b[0], &b[1], &b[2]) < 2) return false;
    for (int i = 0; i < 3; i++) if (a[i] != b[i]) return a[i] > b[i];
    return false;
}

void check_update()
{
    // the time in the query skips Windows' download cache; GitHub ignores it. /latest leaves out pre-releases.
    const std::wstring url = L"https://api.github.com/repos/IkBrian/VI-Presence/releases/latest?t=" + std::to_wstring(GetTickCount64());
    wchar_t file[MAX_PATH];
    if (FAILED(URLDownloadToCacheFileW(nullptr, url.c_str(), file, MAX_PATH, 0, nullptr))) { Log("update check: GitHub didn't answer"); return; }
    HANDLE f = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    std::string json(4096, '\0');  // tag_name is near the start
    DWORD n = 0;
    ReadFile(f, json.data(), DWORD(json.size()), &n, nullptr);
    CloseHandle(f);
    json.resize(n);
    const size_t at = json.find("\"tag_name\":\"");
    if (at == std::string::npos) return;
    const size_t start = at + 12, end = json.find('"', start);
    const std::string tag = json.substr(start, end == std::string::npos || end - start > 20 ? 0 : end - start);
    if (newer(tag.c_str(), VI_PRESENCE_VERSION)) { g_update = tag; g_update_ready = true; Log("update available: " + tag); }
}

void start_pictures()
{
    if (g_pictures_started.exchange(true)) return;
    g_pictures[0].url = LargeImage; g_pictures[1].url = JasonImage; g_pictures[2].url = LuciaImage;
    std::thread([] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        for (auto& p : g_pictures) load_picture(p);
        CoUninitialize();
    }).detach();
}
// The picture's texture once it has arrived, else null (the card then draws a placeholder).
ImTextureID texture(Picture& p)
{
    if (g_gl)
    {
        if (!p.gl && p.ready)
        {
            glGenTextures(1, &p.gl);
            glBindTexture(GL_TEXTURE_2D, p.gl);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, p.w, p.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p.rgba.data());
            p.ready = false;
        }
        return p.gl ? (ImTextureID)(intptr_t)p.gl : ImTextureID{};
    }
    if (!p.srv && p.ready && g_device)
    {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = UINT(p.w); d.Height = UINT(p.h); d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{p.rgba.data(), UINT(p.w * 4), 0};
        ID3D11Texture2D* tex = nullptr;
        if (SUCCEEDED(g_device->CreateTexture2D(&d, &data, &tex)))
        {
            g_device->CreateShaderResourceView(tex, nullptr, &p.srv);
            tex->Release();
        }
        p.ready = false;  // uploaded (or failed): don't try again every frame
    }
    return p.srv ? (ImTextureID)(intptr_t)p.srv : ImTextureID{};
}

// ---------- components (VI Trainer's shadcn-style widgets) ----------
enum class Variant { Default, Secondary, Outline, Ghost };

bool button(const char* label, Variant v = Variant::Secondary, float width = 0, const Icon* lead = nullptr, float height = 36)
{
    ImGui::PushID(label);
    ImGui::PushID(lead);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImFont* font = v == Variant::Default ? g_bold : g_body;
    const float label_w = *label ? font->CalcTextSizeA(font->FontSize, FLT_MAX, 0, label).x : 0;
    const float content = label_w + (lead ? (label_w > 0 ? 24.0f : 16.0f) : 0.0f);
    const float w = width > 0 ? width : content + 32;
    const bool pressed = ImGui::InvisibleButton("##b", ImVec2(w, height));
    const bool hovered = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
    ImVec4 bg{0, 0, 0, 0}, fg = kText, border{0, 0, 0, 0};
    switch (v)
    {
    case Variant::Default: fg = kInk; break;
    case Variant::Secondary: bg = hovered ? kAccentBg : kRaised; break;
    case Variant::Outline: bg = hovered ? kRaised : ImVec4(0, 0, 0, 0), border = kBorder; break;
    case Variant::Ghost: bg = hovered ? kRaised : ImVec4(0, 0, 0, 0), fg = hovered ? kText : kMuted; break;
    }
    if (held) bg.w *= 0.8f;
    auto* dl = ImGui::GetWindowDrawList();
    const ImVec2 b(p.x + w, p.y + height);
    if (v == Variant::Default)
    {
        sunset(dl, p, b, 7, held ? 0.85f : 1.0f);
        if (hovered) dl->AddRectFilled(p, b, col(rgb(0xffffff), 0.10f), 7);
    }
    else if (bg.w > 0) dl->AddRectFilled(p, b, col(bg), 7);
    if (border.w > 0) dl->AddRect(p, b, col(border), 7);
    float x = p.x + (w - content) / 2;
    if (lead) { dl->AddText(g_icon, 16, ImVec2(x, p.y + (height - 16) / 2), col(fg), lead->s); x += 24; }
    if (label_w > 0) dl->AddText(font, font->FontSize, ImVec2(x, p.y + (height - font->FontSize) / 2 - 1), col(fg), label);
    ImGui::PopID();
    ImGui::PopID();
    return pressed;
}

// A row of options where one is picked (shadcn <ToggleGroup>). Returns the clicked index or -1.
int segmented(const char* id, std::initializer_list<const char*> options, int selected, float width)
{
    ImGui::PushID(id);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const int n = int(options.size());
    const float h = 32, w = width / n;
    auto* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), col(kPage), 8);
    dl->AddRect(p, ImVec2(p.x + width, p.y + h), col(kBorder), 8);
    int clicked = -1, i = 0;
    for (const char* label : options)
    {
        ImGui::SetCursorScreenPos(ImVec2(p.x + i * w, p.y));
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##s", ImVec2(w, h))) clicked = i;
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        const ImVec2 a(p.x + i * w + 3, p.y + 3), b(p.x + (i + 1) * w - 3, p.y + h - 3);
        if (i == selected) sunset(dl, a, b, 6);
        else if (hovered) dl->AddRectFilled(a, b, col(kRaised), 6);
        ImFont* f = i == selected ? g_bold : g_body;
        const ImVec2 t = f->CalcTextSizeA(f->FontSize, FLT_MAX, 0, label);
        dl->AddText(f, f->FontSize, ImVec2((a.x + b.x - t.x) / 2, (a.y + b.y - t.y) / 2 - 1), col(i == selected ? kInk : kText), label);
        ++i;
    }
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
    ImGui::Dummy(ImVec2(width, 0));
    ImGui::PopID();
    return clicked;
}

// The text, cut with "..." so it fits in width.
std::string fit(ImFont* f, const std::string& s, float width)
{
    if (f->CalcTextSizeA(f->FontSize, FLT_MAX, 0, s.c_str()).x <= width) return s;
    std::string t = s;
    while (!t.empty() && f->CalcTextSizeA(f->FontSize, FLT_MAX, 0, (t + "...").c_str()).x > width)
    {
        t.pop_back();
        while (!t.empty() && (t.back() & 0xC0) == 0x80) t.pop_back();  // whole UTF-8 characters only
        if (!t.empty() && (unsigned char)t.back() >= 0xC0) t.pop_back();
    }
    return t + "...";
}

// ---------- the Discord card ----------
// Your activity as Discord shows it (title, line 2, line 3, timer, button), on a GTA VI sunset gradient.
void discord_card(float width)
{
    Parts parts = LastParts();
    if (!parts.inGame) parts = example_parts();
    const LineStyle st = style_now();
    const std::string details = BuildLine(spec_now(2), parts, st), state = BuildLine(spec_now(3), parts, st);
    const std::string button1 = g_set.button1;

    auto* dl = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const float pad = 14, img = 64, height = pad + img + pad + (button1.empty() ? 0 : 36);
    const ImVec2 e(o.x + width, o.y + height);
    gradient_rect(dl, o, e, {rgb(0x2a0f4f), rgb(0x5c1a7a), rgb(0xa02a84), rgb(0xe0566f)}, 12);
    gradient_rect(dl, o, e, {rgb(0x000000, 0.0f), rgb(0x000000, 0.35f)}, 12, 1.0f, true);  // darker at the bottom so text reads
    dl->AddRect(o, e, col(rgb(0xffffff), 0.12f), 12);

    // game picture with the character badge in its corner
    const ImVec2 ia(o.x + pad, o.y + pad), ib(ia.x + img, ia.y + img);
    if (ImTextureID t = texture(g_pictures[0])) dl->AddImageRounded(t, ia, ib, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 8);
    else
    {
        dl->AddRectFilled(ia, ib, col(kInk), 8);
        const ImVec2 vi = g_title->CalcTextSizeA(22, FLT_MAX, 0, "VI");
        dl->AddText(g_title, 22, ImVec2((ia.x + ib.x - vi.x) / 2, (ia.y + ib.y - vi.y) / 2), col(kBrand), "VI");
    }
    if (_stricmp(g_set.picture.c_str(), "no"))
    {
        const float r = 11;
        const ImVec2 bc(ib.x - 2, ib.y - 2);
        dl->AddCircleFilled(bc, r + 2.5f, col(rgb(0x3a1360)), 32);
        if (ImTextureID t = texture(g_pictures[parts.who == 'J' ? 1 : 2]))
            dl->AddImageRounded(t, ImVec2(bc.x - r, bc.y - r), ImVec2(bc.x + r, bc.y + r), ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, r);
        else dl->AddCircleFilled(bc, r, col(kCoralPink), 32);
    }

    // text column
    const float tx = ib.x + 14, tw = e.x - pad - tx;
    float y = ia.y - 1;
    dl->AddText(g_bold, g_bold->FontSize, ImVec2(tx, y), col(rgb(0xffffff)),
                fit(g_bold, GameTitle(_stricmp(g_set.showPc.c_str(), "no") != 0), tw).c_str());
    y += 18;
    for (const std::string* s : {&details, &state})
        if (!s->empty()) { dl->AddText(g_small, g_small->FontSize, ImVec2(tx, y), col(rgb(0xffffff), 0.88f), fit(g_small, *s, tw).c_str()); y += 16; }
    long long secs = (long long)GetTickCount64() / 1000;
    if (StartUnixMs())
    {
        FILETIME ft; GetSystemTimeAsFileTime(&ft);
        ULARGE_INTEGER t; t.LowPart = ft.dwLowDateTime; t.HighPart = ft.dwHighDateTime;
        secs = (long long)((t.QuadPart - 116444736000000000ULL) / 10000 - StartUnixMs()) / 1000;
    }
    char timer[32];
    if (secs >= 3600) snprintf(timer, sizeof timer, "%lld:%02lld:%02lld elapsed", secs / 3600, secs / 60 % 60, secs % 60);
    else snprintf(timer, sizeof timer, "%02lld:%02lld elapsed", secs / 60, secs % 60);
    dl->AddText(g_small, g_small->FontSize, ImVec2(tx, y), col(rgb(0xffffff), 0.6f), timer);

    if (!button1.empty())  // others see it on your card
    {
        const ImVec2 ba(o.x + pad, ib.y + 10), bb(e.x - pad, ib.y + 10 + 28);
        dl->AddRectFilled(ba, bb, col(rgb(0xffffff), 0.14f), 7);
        const std::string l = fit(g_bold, button1, bb.x - ba.x - 16);
        const ImVec2 ts = g_bold->CalcTextSizeA(g_bold->FontSize, FLT_MAX, 0, l.c_str());
        dl->AddText(g_bold, g_bold->FontSize, ImVec2((ba.x + bb.x - ts.x) / 2, (ba.y + bb.y - ts.y) / 2 - 1), col(rgb(0xffffff)), l.c_str());
    }
    ImGui::Dummy(ImVec2(width, height));
}

// ---------- pages ----------
struct PartInfo { const char* key; const char* label; const Icon* glyph; const char* hint; };
const PartInfo kParts[] = {
    {"activity", "Activity", &ic::activity, "Driving through Vice City, or the mission"},
    {"character", "Character", &ic::user, "Playing as Jason / Lucia"},
    {"stars", "Wanted stars", &ic::shield, "Only while you're wanted"},
    {"time", "Clock", &ic::clock, "The in-game time"},
    {"region", "Town", &ic::map_pin, "Vice City, Hamlet, Port Gellhorn"},
    {"place", "Neighborhood", &ic::navigation, "Bayside, Ocean Beach"},
    {"vehicle", "Vehicle", &ic::car, "The vehicle you're in"},
    {"speed", "Speed", &ic::gauge, "How fast you're going"},
    {"weather", "Weather", &ic::cloud_sun, "Sunny, Rainy, Hurricane"},
    {"cash", "Cash", &ic::wallet, "The cash you carry"},
    {"bank", "Bank", &ic::landmark, "Your bank balance"},
    {"bag", "Bag money", &ic::briefcase, "Only while you carry a bag"},
    {"progress", "Story %", &ic::book_open, "From your last save"},
    {"build", "Build", &ic::settings, "The PC port you play on"},
};
const PartInfo* part_info(const std::string& token)
{
    for (auto& p : kParts) if (!_stricmp(p.key, token.c_str())) return &p;
    return nullptr;
}
std::vector<std::string> split(const std::string& spec)
{
    std::vector<std::string> out;
    std::string part;
    for (size_t i = 0; i <= spec.size(); i++)
    {
        if (i < spec.size() && spec[i] != '+') { part += spec[i]; continue; }
        while (!part.empty() && part.back() == ' ') part.pop_back();
        while (!part.empty() && part[0] == ' ') part.erase(0, 1);
        if (!part.empty()) out.push_back(part);
        part.clear();
    }
    return out;
}
std::string join(const std::vector<std::string>& parts)
{
    std::string s;
    for (auto& p : parts) s += (s.empty() ? "" : "+") + p;
    return s;
}

// A small muted heading.
void heading(const char* text)
{
    ImGui::PushFont(g_small); ImGui::PushStyleColor(ImGuiCol_Text, kMuted); ImGui::TextUnformatted(text); ImGui::PopStyleColor(); ImGui::PopFont();
}

// The looks as a simple list: the card above already previews the one you pick.
void page_look(float width)
{
    static const char* what[] = {"Activity, character and stars", "Just what you're doing", "Adds the clock", "Vehicle and speed",
                                 "Everything", "Never shows where you are"};
    int current = -1;  // Preset=, or the preset your own lines match
    for (int i = 0; i < PresetCount; i++)
        if (!_stricmp(g_set.preset.c_str(), Presets[i]) || (g_set.preset.empty() && g_set.line2 == PresetLine(Presets[i], 2) &&
                                                             g_set.line3 == PresetLine(Presets[i], 3) && i != 5))
            current = i;
    auto row = [&](int i, const char* title, const char* sub, bool on) {
        ImGui::PushID(i);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float h = 40;
        const bool clicked = ImGui::InvisibleButton("##row", ImVec2(width, h));
        const bool hovered = ImGui::IsItemHovered();
        auto* dl = ImGui::GetWindowDrawList();
        if (on) gradient_rect(dl, p, ImVec2(p.x + width, p.y + h), {kMagenta, kPurple}, 9, 0.28f);
        else if (hovered) dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), col(kRaised), 9);
        const ImVec2 c(p.x + 20, p.y + h / 2);
        if (on) { dl->AddCircleFilled(c, 8, col(kBrand)); dl->AddCircleFilled(c, 3.5f, col(kInk)); }
        else dl->AddCircle(c, 8, col(kMuted, 0.6f), 0, 1.5f);
        dl->AddText(on ? g_bold : g_body, g_body->FontSize, ImVec2(p.x + 38, p.y + (h - g_body->FontSize) / 2 - 1), col(kText), title);
        const ImVec2 sw = g_small->CalcTextSizeA(g_small->FontSize, FLT_MAX, 0, sub);
        dl->AddText(g_small, g_small->FontSize, ImVec2(p.x + width - 14 - sw.x, p.y + (h - sw.y) / 2), col(kMuted), sub);
        ImGui::PopID();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 8);
        return clicked;
    };
    for (int i = 0; i < PresetCount; i++)
    {
        std::string title = Presets[i]; title[0] = char(toupper(title[0]));
        if (row(i, title.c_str(), what[i], current == i)) save("Lines", "Preset", g_set.preset, Presets[i]);
    }
    if (row(99, "Your own", "Build it in Lines", current < 0))
    {
        if (current >= 0) to_custom();
        g_page = Page::Lines;
    }
}

// One option: its name on the left, the choices on the right.
int option(const char* name, std::initializer_list<const char*> choices, int selected, float width)
{
    const float cw = 220;
    const float y = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(y + 8);
    ImGui::TextUnformatted(name);
    ImGui::SameLine(width - cw);
    ImGui::SetCursorPosY(y);
    const int i = segmented(name, choices, selected, cw);
    ImGui::Dummy(ImVec2(0, 2));
    return i;
}

void line_editor(int line)
{
    std::string& spec = line == 2 ? g_set.line2 : g_set.line3;
    std::vector<std::string> tokens = split(spec_now(line));
    auto store = [&](const std::vector<std::string>& t) {
        to_custom();
        save("Lines", line == 2 ? "Line2" : "Line3", spec, join(t));
    };
    ImGui::PushID(line);
    heading(line == 2 ? "LINE 2" : "LINE 3");
    const float avail = ImGui::GetContentRegionAvail().x;
    auto* dl = ImGui::GetWindowDrawList();
    float x = 0;
    int remove = -1;
    // what's on the line, in order: click one to take it off
    for (size_t i = 0; i < tokens.size(); i++)
    {
        const PartInfo* info = part_info(tokens[i]);
        std::string label = info ? info->label : "\"" + tokens[i] + "\"";
        const float w = g_small->CalcTextSizeA(g_small->FontSize, FLT_MAX, 0, label.c_str()).x + 36;
        if (x > 0 && x + w > avail) x = 0;
        else if (x > 0) ImGui::SameLine(0, 6);
        ImGui::PushID(int(i));
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##chip", ImVec2(w, 28))) remove = int(i);
        const bool hovered = ImGui::IsItemHovered();
        sunset(dl, p, ImVec2(p.x + w, p.y + 28), 14, hovered ? 0.75f : 1.0f);
        dl->AddText(g_small, g_small->FontSize, ImVec2(p.x + 12, p.y + 6), col(kInk), label.c_str());
        dl->AddText(g_icon, 11, ImVec2(p.x + w - 20, p.y + 8.5f), col(kInk, hovered ? 1.0f : 0.6f), ic::x.s);
        ImGui::PopID();
        x += w + 6;
    }
    if (tokens.empty()) { ImGui::PushFont(g_small); ImGui::TextDisabled("Hidden: add a part below"); ImGui::PopFont(); }
    // Story % has a choice of its own, shown while it's on the line
    for (auto& t : tokens)
        if (!_stricmp(t.c_str(), "progress"))
        {
            if (int i = option("Story %", {"45.5%", "46%"}, !_stricmp(g_decimal.c_str(), "no"), kWidth - 32); i >= 0)
                save("Lines", "ProgressDecimal", g_decimal, i ? "no" : "yes");
            break;
        }
    if (remove >= 0) { tokens.erase(tokens.begin() + remove); store(tokens); }
    // Build has a choice of its own, shown while it's on the line
    for (auto& t : tokens)
        if (!_stricmp(t.c_str(), "build"))
        {
            if (int i = option("Build", {"With version", "Name only"}, !_stricmp(g_build_version.c_str(), "no"), kWidth - 32); i >= 0)
                save("Lines", "BuildVersion", g_build_version, i ? "no" : "yes");
            break;
        }
    // parts you can add
    x = 0;
    for (auto& part : kParts)
    {
        bool there = false;
        for (auto& t : tokens) there |= !_stricmp(t.c_str(), part.key);
        if (there) continue;
        std::string label = std::string("+ ") + part.label;
        const float w = g_small->CalcTextSizeA(g_small->FontSize, FLT_MAX, 0, label.c_str()).x + 22;
        if (x > 0 && x + w > avail) x = 0;
        else if (x > 0) ImGui::SameLine(0, 6);
        ImGui::PushID(part.key);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##add", ImVec2(w, 26))) { tokens.push_back(part.key); store(tokens); }
        const bool hovered = ImGui::IsItemHovered();
        if (hovered) ImGui::SetTooltip("%s", part.hint);
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + 26), col(hovered ? kAccentBg : kRaised), 13);
        dl->AddText(g_small, g_small->FontSize, ImVec2(p.x + 11, p.y + 5), col(hovered ? kText : kMuted), label.c_str());
        ImGui::PopID();
        x += w + 6;
    }
    // your own words
    static char text[2][64];
    char* buf = text[line == 2 ? 0 : 1];
    ImGui::SetNextItemWidth(avail - 72);
    const bool enter = ImGui::InputTextWithHint("##own", "Your own words", buf, 64, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine(0, 6);
    if ((button("Add", Variant::Secondary, 60, nullptr, 31) || enter) && *buf)
    {
        std::string t = buf;
        t.erase(std::remove(t.begin(), t.end(), '+'), t.end());  // + joins parts
        if (!t.empty()) { tokens.push_back(t); store(tokens); }
        *buf = 0;
    }
    ImGui::PopID();
}

void page_lines()
{
    line_editor(2);
    ImGui::Dummy(ImVec2(0, 4));
    line_editor(3);
}

void page_options(float width)
{
    if (int i = option("Game name", {"With (PC)", "Without"}, _stricmp(g_set.showPc.c_str(), "no") ? 0 : 1, width); i >= 0)
        save("Lines", "ShowPC", g_set.showPc, i ? "no" : "yes");
    if (int i = option("Character picture", {"Show", "Hide"}, !_stricmp(g_set.picture.c_str(), "no"), width); i >= 0)
        save("Lines", "CharacterPicture", g_set.picture, i ? "no" : "yes");
    if (int i = option("Clock", {"14:05", "2:05 PM"}, g_set.time == "12h", width); i >= 0)
        save("Lines", "TimeFormat", g_set.time, i ? "12h" : "24h");
    const bool kmh = !_stricmp(g_set.speed.c_str(), "kmh") || !_stricmp(g_set.speed.c_str(), "km/h");
    if (int i = option("Speed", {"mph", "km/h"}, kmh, width); i >= 0) save("Lines", "SpeedUnit", g_set.speed, i ? "kmh" : "mph");
    static const char* seps[] = {" \xC2\xB7 ", " \xE2\x80\xA2 ", " | ", " - "};
    int sel = -1;
    for (int i = 0; i < 4; i++) if (g_set.separator == seps[i]) sel = i;
    if (int i = option("Separator", {"\xC2\xB7", "\xE2\x80\xA2", "|", "-"}, sel, width); i >= 0) save("Lines", "Separator", g_set.separator, seps[i]);
    if (int i = option("Button", {"Show", "Hide"}, g_set.button1.empty() ? 1 : 0, width); i >= 0)
        save("Buttons", "Button1Label", g_set.button1, i ? "" : "Get VI-Presence");
    if (int i = option("Update check", {"On", "Off"}, _stricmp(g_set.updates.c_str(), "no") ? 0 : 1, width); i >= 0)
        save("Updates", "CheckUpdates", g_set.updates, i ? "no" : "yes");
    ImGui::Dummy(ImVec2(0, 4));
    if (button("Open the settings file", Variant::Ghost, 0, &ic::folder, 30))
        ShellExecuteA(nullptr, "open", "notepad.exe", (std::string("\"") + SettingsPath() + "\"").c_str(), nullptr, SW_SHOWNORMAL);
}

// ---------- frame ----------
struct NavItem { Page page; const char* label; };
const NavItem kNav[] = {{Page::Look, "Look"}, {Page::Lines, "Lines"}, {Page::Options, "Options"}};

void tabs(float width)
{
    ImGui::SetCursorPosX(16);
    int i = segmented("tabs", {kNav[0].label, kNav[1].label, kNav[2].label}, int(g_page), width);
    if (i >= 0) g_page = kNav[i].page;
}

void draw_frame()
{
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(kWidth, kHeight));
    ImGui::Begin("##root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
    auto* dl = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetWindowPos();
    const float inner = kWidth - 32;

    // header: logo, name, game status, close; its empty part drags the window
    gradient_rect(dl, ImVec2(o.x + 16, o.y + 14), ImVec2(o.x + 42, o.y + 40), {kPurple, kMagenta, kOrange}, 7);
    const ImVec2 vi = g_title->CalcTextSizeA(14, FLT_MAX, 0, "VI");
    dl->AddText(g_title, 14, ImVec2(o.x + 29 - vi.x / 2, o.y + 27 - vi.y / 2), col(rgb(0xffffff)), "VI");
    dl->AddText(g_bold, g_bold->FontSize, ImVec2(o.x + 52, o.y + 18), col(kText), "VI-Presence");
    const Parts now = LastParts();
    const char* status = now.inGame ? (now.who == 'J' ? "Jason" : "Lucia") : "Main menu";
    const float sw = g_small->CalcTextSizeA(g_small->FontSize, FLT_MAX, 0, status).x;
    dl->AddCircleFilled(ImVec2(o.x + kWidth - 62 - sw, o.y + 27), 3.5f, col(now.inGame ? kGood : kWarn));
    dl->AddText(g_small, g_small->FontSize, ImVec2(o.x + kWidth - 54 - sw, o.y + 19), col(kMuted), status);
    ImGui::SetCursorPos(ImVec2(kWidth - 42, 11));
    if (button("", Variant::Ghost, 30, &ic::x, 30)) g_visible = false;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Close (F12)");

    ImGui::SetCursorPos(ImVec2(16, kHeader));
    if (g_update_ready)
    {
        const std::string label = "Update available: " + g_update + "  -  download";
        if (button(label.c_str(), Variant::Default, inner, nullptr, 30))
            ShellExecuteA(nullptr, "open", "https://github.com/IkBrian/VI-Presence/releases/latest", nullptr, nullptr, SW_SHOWNORMAL);
        ImGui::SetCursorPosX(16);
    }
    discord_card(inner);
    ImGui::Dummy(ImVec2(0, 2));
    tabs(inner);
    ImGui::SetCursorPos(ImVec2(16, ImGui::GetCursorPosY() + 10));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 4);
    ImGui::BeginChild("page", ImVec2(inner + 8, kHeight - ImGui::GetCursorPosY() - 12), 0);
    ImGui::PushItemWidth(inner);
    switch (g_page)
    {
    case Page::Look: page_look(inner); break;
    case Page::Lines: page_lines(); break;
    case Page::Options: page_options(inner); break;
    }
    ImGui::PopItemWidth();
    ImGui::EndChild();
    ImGui::PopStyleVar();

    const ImVec2 m = ImGui::GetIO().MousePos;
    g_drag_zone = !ImGui::IsAnyItemHovered() && m.y >= o.y && m.y < o.y + kHeader - 8 && m.x >= o.x && m.x < o.x + kWidth;
    ImGui::End();
}

void apply_style()
{
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowPadding = ImVec2(0, 0);
    st.WindowBorderSize = 0;
    st.ChildBorderSize = 1;
    st.FrameRounding = 7;
    st.ChildRounding = 10;
    st.PopupRounding = 8;
    st.ScrollbarRounding = 6;
    st.FramePadding = ImVec2(10, 7);
    st.ItemSpacing = ImVec2(8, 10);
    st.FrameBorderSize = 1;
    auto& c = st.Colors;
    c[ImGuiCol_WindowBg] = kPage;
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = kCard;
    c[ImGuiCol_Border] = kBorder;
    c[ImGuiCol_Text] = kText;
    c[ImGuiCol_TextDisabled] = kMuted;
    c[ImGuiCol_FrameBg] = kPage;
    c[ImGuiCol_FrameBgHovered] = kCard;
    c[ImGuiCol_FrameBgActive] = kCard;
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = kBorder;
    c[ImGuiCol_ScrollbarGrabHovered] = kAccentBg;
    c[ImGuiCol_ScrollbarGrabActive] = kAccentBg;
    c[ImGuiCol_TextSelectedBg] = rgb(0x35d7ff, 0.35f);
    c[ImGuiCol_NavCursor] = kBrand;
}

// ---------- window + D3D11 ----------
bool create_device(HWND w)
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = w;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL got;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_device, &got, &g_context);
    if (FAILED(hr))  // a second device can fail on some setups: software rendering is fine for a settings window
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_device, &got, &g_context);
    if (FAILED(hr)) return false;
    ID3D11Texture2D* back = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    if (back) { g_device->CreateRenderTargetView(back, nullptr, &g_target); back->Release(); }
    return g_target != nullptr;
}

// Wine runners such as VODKA's use DXVK's dxgi.dll with Wine's own d3d11.dll, whose device creation then calls a dxgi
// export DXVK doesn't have, and Wine aborts the whole game. OpenGL goes through the host driver instead.
bool create_gl(HWND w)
{
    g_dc = GetDC(w);
    PIXELFORMATDESCRIPTOR pfd{sizeof pfd, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    const int format = ChoosePixelFormat(g_dc, &pfd);
    if (!format || !SetPixelFormat(g_dc, format, &pfd)) return false;
    HGLRC rc = wglCreateContext(g_dc);
    return rc && wglMakeCurrent(g_dc, rc);
}

LRESULT CALLBACK wnd_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    if (ImGui_ImplWin32_WndProcHandler(w, msg, wp, lp)) return TRUE;
    switch (msg)
    {
    case WM_NCHITTEST:
    {
        const LRESULT hit = DefWindowProcW(w, msg, wp, lp);
        return (hit == HTCLIENT && g_drag_zone) ? HTCAPTION : hit;
    }
    case WM_CLOSE: g_visible = false; return 0;
    case WM_KEYDOWN: if (wp == VK_ESCAPE) g_visible = false; break;
    case WM_SYSCOMMAND: if ((wp & 0xFFF0) == SC_KEYMENU) return 0; break;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

bool ours(HWND w)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}

void show(bool visible)
{
    if (visible)
    {
        const HWND fg = GetForegroundWindow();
        if (fg != g_window) g_game = fg;
        load_settings();
        g_build_version = SettingValue("BuildVersion");
        start_pictures();
        MONITORINFO mi{sizeof mi};  // centre on the game's monitor
        GetMonitorInfoW(MonitorFromWindow(g_game ? g_game : fg, MONITOR_DEFAULTTOPRIMARY), &mi);
        SetWindowPos(g_window, HWND_TOPMOST, (mi.rcWork.left + mi.rcWork.right - int(kWidth)) / 2,
                     (mi.rcWork.top + mi.rcWork.bottom - int(kHeight)) / 2, 0, 0, SWP_NOSIZE);
        ShowWindow(g_window, SW_SHOW);
        SetForegroundWindow(g_window);
    }
    else
    {
        ShowWindow(g_window, SW_HIDE);
        if (g_game && IsWindow(g_game)) SetForegroundWindow(g_game);
    }
}

// The first of these fonts that exists, or "": ImGui asserts on a missing file, and Wine prefixes often lack Segoe UI.
std::string font_path(std::initializer_list<const char*> files)
{
    char windir[MAX_PATH];
    GetWindowsDirectoryA(windir, MAX_PATH);
    for (const char* f : files)
        if (std::string p = std::string(windir) + "\\Fonts\\" + f; GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    return {};
}
// A text font plus the symbols the status uses (★ from Segoe UI Symbol; · • from the font itself).
ImFont* add_font(std::initializer_list<const char*> files, float size)
{
    ImGuiIO& io = ImGui::GetIO();
    static const ImWchar text[] = {0x0020, 0x00FF, 0x2000, 0x206F, 0};
    static const ImWchar symbols[] = {0x2600, 0x26FF, 0};
    const std::string path = font_path(files);
    ImFont* f = path.empty() ? nullptr : io.Fonts->AddFontFromFileTTF(path.c_str(), size, nullptr, text);
    if (!f) { ImFontConfig c; c.SizePixels = size; return io.Fonts->AddFontDefault(&c); }
    ImFontConfig merge;
    merge.MergeMode = true;
    if (const std::string sym = font_path({"seguisym.ttf"}); !sym.empty()) io.Fonts->AddFontFromFileTTF(sym.c_str(), size, &merge, symbols);
    return f;
}

DWORD WINAPI menu_thread(LPVOID module)
{
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = HINSTANCE(module);
    wc.lpszClassName = L"VIPresencePanel";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);
    MONITORINFO mi{sizeof mi};  // shorter on small screens (the page scrolls)
    GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY), &mi);
    kHeight = std::clamp(float(mi.rcWork.bottom - mi.rcWork.top - 40), 480.0f, 600.0f);
    g_window = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, wc.lpszClassName, L"VI-Presence", WS_POPUP, 80, 80, int(kWidth), int(kHeight),
                               nullptr, nullptr, wc.hInstance, nullptr);
    const DWORD round = 2;  // DWMWCP_ROUND on Windows 11
    DwmSetWindowAttribute(g_window, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &round, sizeof(round));
    char force_gl[2];
    g_gl = OnWine() || GetEnvironmentVariableA("VIPRESENCE_GL", force_gl, sizeof force_gl);  // the env var tests the Wine path on Windows
    if (!g_window || !(g_gl ? create_gl(g_window) : create_device(g_window)))
    {
        Log(g_gl ? "settings window: couldn't create it (OpenGL)" : "settings window: couldn't create it (Direct3D 11)");
        return 0;
    }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    g_body = add_font({"segoeui.ttf", "tahoma.ttf", "arial.ttf"}, 14.5f);
    g_bold = add_font({"seguisb.ttf", "tahomabd.ttf", "arialbd.ttf"}, 14.5f);
    g_title = add_font({"segoeuib.ttf", "tahomabd.ttf", "arialbd.ttf"}, 20);
    g_small = add_font({"segoeui.ttf", "tahoma.ttf", "arial.ttf"}, 12.5f);
    ImFontConfig icons;
    icons.FontDataOwnedByAtlas = false;
    g_icon = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(kLucideFont), sizeof(kLucideFont), 18, &icons, kIconRanges);
    io.FontDefault = g_body;
    apply_style();
    ImGui_ImplWin32_Init(g_window);
    if (g_gl) ImGui_ImplOpenGL2_Init(); else ImGui_ImplDX11_Init(g_device, g_context);
    Log(g_gl ? "settings window ready (OpenGL): F12 in the game opens it" : "settings window ready: F12 in the game opens it");

    bool f12_was_down = false;
    for (;;)
    {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        // F12 is polled: Windows reserves it from RegisterHotKey. Only while this game (or this window) is in front.
        const bool f12 = (GetAsyncKeyState(VK_F12) & 0x8000) != 0;
        if (f12 && !f12_was_down && ours(GetForegroundWindow())) g_visible = !g_visible;
        f12_was_down = f12;
        if (g_visible != (IsWindowVisible(g_window) != FALSE)) show(g_visible);
        if (!g_visible) { Sleep(16); continue; }
        if (g_gl) ImGui_ImplOpenGL2_NewFrame(); else ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        draw_frame();
        ImGui::Render();
        if (g_gl)
        {
            const ImVec2 size = ImGui::GetIO().DisplaySize;
            glViewport(0, 0, int(size.x), int(size.y));
            glClearColor(kPage.x, kPage.y, kPage.z, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
            SwapBuffers(g_dc);
            Sleep(15);  // vsync isn't guaranteed here: cap it near 60 fps
            continue;
        }
        const float clear[4] = {kPage.x, kPage.y, kPage.z, 1};
        g_context->OMSetRenderTargets(1, &g_target, nullptr);
        g_context->ClearRenderTargetView(g_target, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap->Present(1, 0);  // vsync keeps this window cheap
    }
}

}  // namespace

void StartMenu()
{
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&StartMenu, &self);
    CloseHandle(CreateThread(nullptr, 0, menu_thread, self, 0, nullptr));
    if (_stricmp(SettingValue("CheckUpdates").c_str(), "no")) std::thread([] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); check_update(); CoUninitialize(); }).detach();
    // self-check of the version compare
    if (!newer("v1.10.0", "1.9.2") || newer("v1.5.2", "1.5.2") || newer("v1.4.9", "1.5.0") || !newer("v2.0", "1.9.9") || newer("junk", "1.0.0"))
        Log("BUG: update version compare self-check failed");
}
bool MenuOpen() { return g_visible; }
void OpenMenu(int page) { g_page = Page(std::clamp(page, 0, 2)); g_visible = true; }
