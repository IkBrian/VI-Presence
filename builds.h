// Which PC port (build) runs the game. Ports name themselves in up to five places, best first: the window caption
// ("Game Title | LarpCity v1.3.1 60 fps ..."), BUILD.txt ("LarpMoreBetter 0.8.1 for Windows x64"), and for the
// exe names that forks share, the product name inside its programs ("Larp More Better"), the README or folder.
// Else it's the exe's own name.
struct Build { std::string name, version; };
struct BuildName { const char* find; const char* name; };

// how a port writes its name, by its exe or caption
static const BuildName BuildExes[] = {
    {"bogdy", "VIctory Suspect"}, {"clancy", "Clancy"}, {"darner", "Darner"}, {"flint-vi", "Flint-VI"}, {"foolery-larp", "Thanos Larp"}, {"hyperport", "Hyperport"},
    {"jaxe", "JAXE"},
    {"kelvaroq-engine", "Kelvaroq"}, {"kestrel-next", "Kestrel-Next"}, {"larpmorebetter", "larp-more-better"}, {"leila", "Leila"}, {"leonida", "Leonida"}, {"palmline", "Palmline"}, {"ravana", "Ravana"},
    {"revive-runtime", "ReVIve"}, {"tequila", "TEQUILA"}, {"thanos", "Thanos Larp"}, {"vcrr", "VCRR"}, {"victory", "VIctory"}, {"victory-amd", "VIctory Bogdy"},
    {"vodka", "VODKA"}, {"whiskey", "Whiskey"}, {"yotikz", "Yotikz"},
};
// larp.exe, victory.exe and vodka.exe are used by many ports: looked for in the README's title and the folder names, in this order
static const BuildName BuildForks[] = {
    {"larp-more-better", "larp-more-better"}, {"larpmorebetter", "larp-more-better"}, {"vodka-rdna", "VODKA-RDNA"}, {"whiskey", "Whiskey"},
    {"larp-amd", "larp-amd"}, {"gimzzy", "Gimzzy"}, {"larpcity", "LarpCity"}, {"cnf-larp-community", "LarpCity"}, {"cnf-larp", "CNF larp"},
    {"victory-suspect", "VIctory Suspect"}, {"bogdy", "VIctory Bogdy"}, {"ocean drive", "OceanDrive"}, {"oceandrive", "OceanDrive"}, {"sandbar", "VIctory-SandBar"}, {"foxhound", "FoxHound"},
    {"revictory", "ReVIctory"}, {"vividia", "VIvidia"}, {"victory-nvidia", "VIctory-NVIDIA"}, {"kilo-nvidia", "VIctory-NVIDIA"},
};

// The first version number in s ("0.8.1", "v1.3.1-rc.3") as v0.8.1, or "". at: where it starts. 1.0.2.1 is the game's own.
static std::string FindVersion(const std::string& s, size_t* at = nullptr)
{
    auto digit = [&](size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; };
    auto word = [&](size_t i) { return digit(i) || (i < s.size() && ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z')); };
    for (size_t i = 0; i < s.size(); i++)
    {
        if (!digit(i) || (i && (word(i - 1) || s[i - 1] == '.') && !((s[i - 1] | 32) == 'v' && (i == 1 || !word(i - 2))))) continue;
        size_t e = i; int dots = 0;
        while (digit(e) || (s[e] == '.' && digit(e + 1))) if (s[e++] == '.') dots++;
        if (!dots || !s.compare(i, e - i, "1.0.2.1")) { i = e; continue; }
        if (e < s.size() && s[e] == '-' && word(e + 1)) { e++; while (word(e) || (e < s.size() && (s[e] == '.' || s[e] == '-') && word(e + 1))) e++; }
        if (at) *at = i && (s[i - 1] | 32) == 'v' ? i - 1 : i;
        return "v" + s.substr(i, e - i);
    }
    return "";
}

// "Game Title | LarpCity v1.3.1 60 fps 16.6 ms/frame": the name and version in front of the frame rate
static Build BuildFromCaption(const std::string& caption)
{
    Build b;
    size_t end = caption.find(" fps");
    size_t bar = end == std::string::npos ? end : caption.rfind(" | ", end);
    if (bar == std::string::npos) return b;
    std::string s = caption.substr(bar + 3, end - bar - 3);
    size_t rate = s.rfind(' ');  // the frame rate itself
    if (rate == std::string::npos) return b;
    s.resize(rate);
    b.name = s.substr(0, s.find(' '));
    b.version = FindVersion(s.substr(b.name.size()));
    if (!_stricmp(b.name.c_str(), "larp") || !_stricmp(b.name.c_str(), "VIctory")) b.name.clear();  // what forks left unchanged
    return b;
}

// The version info inside a port's program, one text per line, lower case and "-" for spaces: "productname\n\nlarp-more-better\n..."
static std::string ProductInfo(const std::string& file)
{
    std::string s;
    // read as data, so nothing in it runs. Not GetFileVersionInfo: ports and mods put their own version.dll beside the game
    HMODULE m = LoadLibraryExA(file.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!m) return s;
    if (HRSRC r = FindResourceA(m, MAKEINTRESOURCEA(1), MAKEINTRESOURCEA(16)))  // 16: RT_VERSION
        if (auto t = (const wchar_t*)LockResource(LoadResource(m, r)))
            for (DWORD i = 0; i < SizeofResource(m, r) / 2; i++)
                if (t[i] < 128) s += !t[i] ? '\n' : t[i] == ' ' ? '-' : t[i] >= 'A' && t[i] <= 'Z' ? char(t[i] + 32) : char(t[i]);
    FreeLibrary(m);
    return s;
}

// exe: the port's full path; product: its ProductInfo; build, readme, versions: the start of its BUILD.txt, README.md and its version file or changelog
static Build BuildFromFiles(const std::string& exe, const std::string& product, const std::string& build, const std::string& readme, const std::string& versions)
{
    Build b;
    size_t slash = exe.rfind('\\') + 1, at = 0;
    std::string folder = exe.substr(0, slash), base = exe.substr(slash, exe.rfind('.') - slash);
    if (size_t cpu = base.find("-znver"); cpu != std::string::npos) base.resize(cpu);
    std::string first = build.substr(0, build.find_first_of("\r\n"));
    if (!FindVersion(first, &at).empty() && at > 1 && at <= 32 && first.find_first_of(":=") >= at) b.name = first.substr(0, first.find_last_not_of(' ', at - 1) + 1);
    bool shared = !_stricmp(base.c_str(), "larp") || !_stricmp(base.c_str(), "victory") || !_stricmp(base.c_str(), "vodka");
    std::string where = readme.substr(0, readme.find_first_of("\r\n")) + folder;
    for (char& c : where) if (c >= 'A' && c <= 'Z') c += 32;
    for (const std::string& in : { product, where })
        if (b.name.empty() && shared) for (auto& f : BuildForks) if (in.find(f.find) != std::string::npos) { b.name = f.name; break; }
    if (b.name.empty()) b.name = base;
    size_t v = product.find("productversion");
    for (const std::string& s : { build, v == std::string::npos ? "" : product.substr(v), versions, readme.substr(0, readme.find_first_of("\r\n")), folder }) if (b.version.empty()) b.version = FindVersion(s);
    return b;
}

// Reads them for this process. The caption shows up a while after the game starts, so it's asked again until it names the port.
static Build CurrentBuild()
{
    static Build files, caption;
    if (files.name.empty())
    {
        char exe[MAX_PATH] = "";
        GetModuleFileNameA(nullptr, exe, MAX_PATH - 1);
        std::string path = exe, dirs[2] = { path.substr(0, path.rfind('\\')) };
        dirs[1] = dirs[0].substr(0, dirs[0].rfind('\\'));
        // built from source: <port>\target\release\vodka.exe
        if (std::string t = "\\target"; dirs[1].size() > t.size() && !_stricmp(dirs[1].c_str() + dirs[1].size() - t.size(), t.c_str())) dirs[1].resize(dirs[1].size() - t.size());
        auto read = [&](const char* name) {
            for (auto& d : dirs)
                if (FILE* f; !fopen_s(&f, (d + "\\" + name).c_str(), "rb"))
                {
                    std::string s(4096, '\0');
                    s.resize(fread(&s[0], 1, s.size(), f)); fclose(f);
                    return s.compare(0, 3, "\xEF\xBB\xBF") ? s : s.substr(3);
                }
            return std::string();
        };
        std::string versions = read("installed-version.txt") + "\n" + read("VERSION") + "\n", log = "\n" + read("CHANGELOG.md");
        for (size_t i = 0; (i = log.find("\n## ", i)) != std::string::npos; i++) versions += log.substr(i, log.find('\n', i + 1) - i);
        // the first program beside the game (its launcher) that names a known port
        std::string product;
        for (auto& d : dirs)
        {
            WIN32_FIND_DATAA f; HANDLE h = product.empty() ? FindFirstFileA((d + "\\*.exe").c_str(), &f) : INVALID_HANDLE_VALUE;
            if (h == INVALID_HANDLE_VALUE) continue;
            do
            {
                std::string info = ProductInfo(d + "\\" + f.cFileName);
                for (auto& k : BuildForks) if (info.find(k.find) != std::string::npos) { product = info; break; }
            } while (product.empty() && FindNextFileA(h, &f));
            FindClose(h);
        }
        files = BuildFromFiles(path, product, read("BUILD.txt"), read("README.md"), versions);
    }
    if (caption.name.empty())
        EnumWindows([](HWND w, LPARAM out) -> BOOL {
            DWORD pid = 0; GetWindowThreadProcessId(w, &pid);
            wchar_t text[512]; char utf8[1024];
            // InternalGetWindowText, not GetWindowText: that one waits for the game's window thread
            if (pid != GetCurrentProcessId() || !IsWindowVisible(w) || !InternalGetWindowText(w, text, 512)
                || !WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8, sizeof utf8, nullptr, nullptr)) return TRUE;
            Build b = BuildFromCaption(utf8);
            if (b.name.empty()) return TRUE;
            *(Build*)out = b;
            return FALSE;
        }, (LPARAM)&caption);
    Build b{ caption.name.empty() ? files.name : caption.name, caption.version.empty() ? files.version : caption.version };
    for (auto& e : BuildExes) if (!_stricmp(b.name.c_str(), e.find)) { b.name = e.name; break; }
    return b;
}
