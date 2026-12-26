// x3GPS's menu: a small panel drawn over the game's window, opened with a key (Home unless
// x3gps.ini says otherwise) and driven by the keyboard.
//
// shortcut: the panel is a borderless always-on-top window laid over the game's, not something drawn
// into the game's own frames, so a capture of the game alone does not show it. Draw it in the swap
// chain's Present if it has to be in recordings.
#include "x3gps.hpp"
#include "x3console.h" // x3Console's commands and buttons; does nothing when it is not installed

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <iterator>

namespace {

constexpr COLORREF kBack = RGB(8, 10, 14), kAccent = RGB(0, 140, 255), kText = RGB(235, 240, 248), kDim = RGB(130, 142, 160);
constexpr int kWidth = 460, kHeader = 46, kRowHeight = 34, kFooter = 30; // at a 1080-line game window
constexpr int kZoomStep = 10, kZoomLeast = 30, kZoomMost = 300;           // percent of the game's own
constexpr int kVisible = 14; // rows on screen at once; the list scrolls

const wchar_t* const kToggles[] = {L"ignore_one_way", L"best_side", L"shortest_distance"};
const int kToggleDefaults[] = {1, 1, 0};

// A row of the menu: what it shows, the setting it reads and writes, and how it changes.
enum class Kind { Preset, Toggle, Highways, Colour, ColourMission, Number };
struct Row {
    const wchar_t* label;
    const wchar_t* name; // the setting in x3gps.ini (null for the preset row)
    Kind kind;
    int otherwise, least, most, step;
    const wchar_t* unit;  // after a number, e.g. L" %" or L" m"
    const wchar_t* gate;  // a toggle that dims this row when it is off (null: never dimmed)
};
constexpr Row kRows[] = {
    {L"Preset", nullptr, Kind::Preset, 0, 0, 0, 1, L"", nullptr},
    {L"Allow wrong-way roads", L"ignore_one_way", Kind::Toggle, 1, 0, 1, 1, L"", nullptr},
    {L"Route to the better side of the pin", L"best_side", Kind::Toggle, 1, 0, 1, 1, L"", nullptr},
    {L"Shortest distance, not quickest", L"shortest_distance", Kind::Toggle, 0, 0, 1, 1, L"", nullptr},
    {L"Avoid highways", L"avoid_highways", Kind::Highways, 1, 0, 2, 1, L"", nullptr},
    {L"Minimap zoom on foot", L"minimap_zoom", Kind::Number, 100, kZoomLeast, kZoomMost, kZoomStep, L" %", nullptr},
    {L"Minimap zoom driving", L"minimap_zoom_driving", Kind::Number, 100, kZoomLeast, kZoomMost, kZoomStep, L" %", nullptr},
    {L"Route arrows on the road", L"arrows", Kind::Toggle, 1, 0, 1, 1, L"", nullptr},
    {L"Arrow colour", L"arrows_colour", Kind::Colour, 7, 0, 9, 1, L"", L"arrows"},
    {L"Arrow spacing", L"arrows_spacing", Kind::Number, 5, 3, 10, 1, L" m", L"arrows"},
    {L"Arrow distance", L"arrows_distance", Kind::Number, 200, 50, 600, 50, L" m", L"arrows"},
    {L"Arrows pulse", L"arrows_pulse", Kind::Toggle, 1, 0, 1, 1, L"", L"arrows"},
    {L"Arrows on mission routes", L"arrows_mission", Kind::Toggle, 1, 0, 1, 1, L"", L"arrows"},
    {L"Mission arrow colour", L"arrows_mission_colour", Kind::ColourMission, 9, 0, 9, 1, L"", L"arrows_mission"},
    {L"Fewer curves (longer if needed)", L"fewer_curves", Kind::Toggle, 0, 0, 1, 1, L"", nullptr},
    {L"Dynamic zoom (speed, turns)", L"minimap_zoom_dynamic", Kind::Toggle, 1, 0, 1, 1, L"", nullptr},
    {L"Arrows in the turn's lane", L"arrows_lane", Kind::Toggle, 1, 0, 1, 1, L"", nullptr},
    {L"Arrows opacity", L"arrows_opacity", Kind::Number, 100, 0, 100, 5, L" %", L"arrows"},
    {L"Curve penalty", L"curve_penalty", Kind::Number, 40, 0, 1000, 5, L" m/rad", L"fewer_curves"},
    {L"Sharp bend from", L"curve_sharp_deg", Kind::Number, 34, 0, 90, 1, L" deg", L"fewer_curves"},
    {L"Sharp bend extra", L"curve_sharp_extra", Kind::Number, 80, 0, 500, 10, L" %", L"fewer_curves"},
    {L"U-turn from", L"curve_uturn_deg", Kind::Number, 109, 90, 180, 1, L" deg", L"fewer_curves"},
    {L"U-turn extra", L"curve_uturn_extra", Kind::Number, 250, 0, 1000, 10, L" %", L"fewer_curves"},
    {L"Charge end-to-pin distance", L"curve_end_distance", Kind::Toggle, 1, 0, 1, 1, L"", L"fewer_curves"},
    {L"Route least gain", L"route_min_gain", Kind::Number, 60, 0, 500, 10, L" m", L"best_side"},
    {L"Route least gain share", L"route_min_gain_share", Kind::Number, 10, 0, 100, 1, L" %", L"best_side"},
    {L"Route clear gain", L"route_clear_gain", Kind::Number, 25, 0, 100, 5, L" %", L"best_side"},
    {L"Route stop every", L"route_stop_every", Kind::Number, 4, 1, 16, 1, L"", L"best_side"},
    {L"Route near ring", L"route_ring_near", Kind::Number, 14, 5, 60, 1, L" m", L"best_side"},
    {L"Route far ring", L"route_ring_far", Kind::Number, 28, 10, 120, 2, L" m", L"best_side"},
    {L"Route trial timeout", L"route_trial_ms", Kind::Number, 2500, 500, 10000, 250, L" ms", L"best_side"},
    {L"Route curve samples", L"route_curve_samples", Kind::Number, 96, 16, 400, 8, L"", L"best_side"},
    {L"Route end slack", L"route_end_slack", Kind::Number, 30, 0, 200, 5, L" m", L"best_side"},
    {L"Route too short", L"route_too_short", Kind::Number, 150, 0, 1000, 25, L" m", L"best_side"},
    {L"Zoom full speed", L"zoom_speed_full", Kind::Number, 45, 10, 120, 5, L" m/s", L"minimap_zoom_dynamic"},
    {L"Zoom speed share", L"zoom_speed_share", Kind::Number, 40, 0, 90, 5, L" %", L"minimap_zoom_dynamic"},
    {L"Zoom turn reach", L"zoom_turn_reach", Kind::Number, 100, 0, 400, 10, L" m", L"minimap_zoom_dynamic"},
    {L"Zoom turn share", L"zoom_turn_share", Kind::Number, 22, 0, 80, 2, L" %", L"minimap_zoom_dynamic"},
    {L"Zoom turn sharp", L"zoom_turn_full_deg", Kind::Number, 69, 10, 180, 5, L" deg", L"minimap_zoom_dynamic"},
    {L"Zoom easing", L"zoom_ease", Kind::Number, 35, 5, 100, 5, L" %", L"minimap_zoom_dynamic"},
    {L"Lane offset", L"arrows_lane_offset", Kind::Number, 175, 0, 500, 25, L" cm", L"arrows_lane"},
    {L"Lane turn reach", L"arrows_lane_reach", Kind::Number, 120, 0, 400, 10, L" m", L"arrows_lane"},
    {L"Lane turn from", L"arrows_lane_turn_deg", Kind::Number, 26, 5, 90, 1, L" deg", L"arrows_lane"},
};
constexpr int kRowCount = static_cast<int>(std::size(kRows));

// A preset is the three switches at once, in kToggles' order.
struct Preset {
    const wchar_t* name;
    int values[3];
};
constexpr Preset kPresets[] = {
    {L"Default", {0, 0, 0}}, // the game's own routes
    {L"Smart", {1, 1, 0}},
    {L"Shortest", {1, 1, 1}},
    {L"Legal", {0, 1, 0}},
};
// The arrows' colours, in the order of arrows.inc's kArrowColours.
const wchar_t* const kArrowColours[] = {L"Route", L"White", L"Yellow", L"Orange", L"Red", L"Pink", L"Purple", L"Blue", L"Green", L"Race pink"};
constexpr int kArrowColourCount = static_cast<int>(std::size(kArrowColours));
const wchar_t* const kHighways[] = {L"Off", L"Bicycles, scooters", L"Always"}; // avoid_highways 0, 1, 2
constexpr int kPresetCount = static_cast<int>(std::size(kPresets));

HWND g_panel = nullptr;
bool g_open = false;
int g_row = 0, g_top = 0;
UINT g_open_key = VK_HOME;

int get(const wchar_t* name, int otherwise) { return static_cast<int>(GetPrivateProfileIntW(L"x3gps", name, otherwise, x3gps_ini())); }
void set(const wchar_t* name, int value)
{
    wchar_t text[16];
    std::swprintf(text, std::size(text), L"%d", value);
    WritePrivateProfileStringW(L"x3gps", name, text, x3gps_ini());
}

int highways()
{
    const int value = get(L"avoid_highways", 1);
    return value < 0 || value > 2 ? 1 : value;
}

int arrow_colour(bool mission)
{
    const int otherwise = mission ? 9 : 7;
    const int value = get(mission ? L"arrows_mission_colour" : L"arrows_colour", otherwise);
    return value < 0 || value >= kArrowColourCount ? otherwise : value;
}

// Which preset the switches are, or -1.
int preset()
{
    for (int p = 0; p < kPresetCount; ++p) {
        bool same = true;
        for (int i = 0; i < 3; ++i)
            same = same && (get(kToggles[i], kToggleDefaults[i]) != 0) == (kPresets[p].values[i] != 0);
        if (same)
            return p;
    }
    return -1;
}

// The row of a setting, or null.
const Row* row_named(const wchar_t* name)
{
    for (const Row& r : kRows)
        if (r.name && !_wcsicmp(r.name, name))
            return &r;
    return nullptr;
}

// Whether the row is dimmed: a switch that is off, or a row whose gate is off.
bool dimmed(const Row& r)
{
    if (r.kind == Kind::Toggle)
        return !get(r.name, r.otherwise);
    if (r.kind == Kind::Highways)
        return !highways();
    if (r.gate) {
        const Row* g = row_named(r.gate);
        if (g && !get(g->name, g->otherwise))
            return true;
    }
    return false;
}

// Left, right or Enter on the chosen row.
void change(int by)
{
    const Row& r = kRows[g_row];
    switch (r.kind) {
    case Kind::Preset: {
        const int now = preset();
        const Preset& next = kPresets[now < 0 ? 0 : (now + by + kPresetCount) % kPresetCount];
        for (int i = 0; i < 3; ++i)
            set(kToggles[i], next.values[i]);
        break;
    }
    case Kind::Toggle:
        set(r.name, !get(r.name, r.otherwise));
        break;
    case Kind::Highways:
        set(r.name, (highways() + by + 3) % 3);
        break;
    case Kind::Colour:
        set(r.name, (arrow_colour(false) + by + kArrowColourCount) % kArrowColourCount);
        break;
    case Kind::ColourMission:
        set(r.name, (arrow_colour(true) + by + kArrowColourCount) % kArrowColourCount);
        break;
    case Kind::Number: {
        const int value = get(r.name, r.otherwise) + by * r.step;
        set(r.name, value < r.least ? r.least : value > r.most ? r.most : value);
        break;
    }
    }
}

void value_text(int row, wchar_t* out, std::size_t size)
{
    const Row& r = kRows[row];
    switch (r.kind) {
    case Kind::Preset: {
        const int p = preset();
        std::swprintf(out, size, L"‹ %ls ›", p < 0 ? L"Custom" : kPresets[p].name);
        break;
    }
    case Kind::Toggle:
        std::swprintf(out, size, L"%ls", get(r.name, r.otherwise) ? L"ON" : L"OFF");
        break;
    case Kind::Highways:
        std::swprintf(out, size, L"‹ %ls ›", kHighways[highways()]);
        break;
    case Kind::Colour:
    case Kind::ColourMission:
        std::swprintf(out, size, L"‹ %ls ›", kArrowColours[arrow_colour(r.kind == Kind::ColourMission)]);
        break;
    case Kind::Number:
        std::swprintf(out, size, L"‹ %d%ls ›", get(r.name, r.otherwise), r.unit);
        break;
    }
}

// The game's window: the largest visible top-level one of this process.
HWND game_window()
{
    struct Found {
        HWND window;
        long long area;
    } found{};
    EnumWindows(
        [](HWND window, LPARAM out) -> BOOL {
            DWORD process = 0;
            GetWindowThreadProcessId(window, &process);
            RECT r;
            if (process != GetCurrentProcessId() || window == g_panel || !IsWindowVisible(window) || !GetClientRect(window, &r))
                return TRUE;
            auto& best = *reinterpret_cast<Found*>(out);
            if (const long long area = static_cast<long long>(r.right) * r.bottom; area > best.area)
                best = {window, area};
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found.window;
}

bool game_in_front()
{
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

// Sizes follow the game window's height. Returns the scale in 1/1000.
int place()
{
    RECT client{};
    POINT corner{};
    const HWND game = game_window();
    if (!game || !GetClientRect(game, &client) || !ClientToScreen(game, &corner))
        return 1000;
    const int scale = max(600, MulDiv(client.bottom, 1000, 1080));
    const int shown = kRowCount < kVisible ? kRowCount : kVisible;
    SetWindowPos(g_panel, HWND_TOPMOST, corner.x + MulDiv(48, scale, 1000), corner.y + MulDiv(180, scale, 1000), MulDiv(kWidth, scale, 1000),
                 MulDiv(kHeader + shown * kRowHeight + kFooter, scale, 1000), SWP_NOACTIVATE | SWP_SHOWWINDOW);
    return scale;
}

void show(bool open)
{
    g_open = open;
    if (open) {
        place();
        SetTimer(g_panel, 1, 250, nullptr);
        InvalidateRect(g_panel, nullptr, FALSE);
    } else {
        KillTimer(g_panel, 1);
        ShowWindow(g_panel, SW_HIDE);
    }
}

void key_name(UINT key, wchar_t* out, int size)
{
    LONG scan = static_cast<LONG>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC)) << 16;
    if (key >= VK_PRIOR && key <= VK_DELETE)
        scan |= 1 << 24; // the navigation keys are "extended": without this Home reads as "Num 7"
    if (!GetKeyNameTextW(scan, out, size))
        std::swprintf(out, size, L"key %u", key);
}

void paint(HDC screen)
{
    RECT all;
    GetClientRect(g_panel, &all);
    const int scale = MulDiv(all.right, 1000, kWidth);
    auto px = [scale](int v) { return MulDiv(v, scale, 1000); };
    const HDC dc = CreateCompatibleDC(screen); // drawn off screen, then copied: no flicker
    const HBITMAP bitmap = CreateCompatibleBitmap(screen, all.right, all.bottom);
    const HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
    const HFONT font = CreateFontW(-px(17), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const HFONT title = CreateFontW(-px(22), 0, 0, 0, FW_BOLD, TRUE, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const HBRUSH back = CreateSolidBrush(kBack), accent = CreateSolidBrush(kAccent);
    SetBkMode(dc, TRANSPARENT);

    FillRect(dc, &all, back);
    RECT edge{0, 0, px(4), all.bottom}; // the x3 look: black, square, a blue edge
    FillRect(dc, &edge, accent);
    RECT line{px(4), px(kHeader) - px(2), all.right, px(kHeader)};
    FillRect(dc, &line, accent);

    RECT head{px(18), 0, all.right - px(14), px(kHeader) - px(2)};
    HGDIOBJ old_font = SelectObject(dc, title);
    SetTextColor(dc, kAccent);
    DrawTextW(dc, L"x3GPS", -1, &head, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    SelectObject(dc, font);
    SetTextColor(dc, kDim);
    wchar_t counter[32];
    std::swprintf(counter, std::size(counter), L"%d / %d   v%ls", g_row + 1, kRowCount, TEXT(X3GPS_VERSION));
    DrawTextW(dc, counter, -1, &head, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);

    const int shown = kRowCount < kVisible ? kRowCount : kVisible;
    for (int i = 0; i < shown; ++i) {
        const int row = g_top + i;
        if (row >= kRowCount)
            break;
        RECT r{px(4), px(kHeader + i * kRowHeight), all.right, px(kHeader + (i + 1) * kRowHeight)};
        const bool chosen = row == g_row;
        if (chosen)
            FillRect(dc, &r, accent);
        r.left = px(18);
        r.right -= px(14);
        wchar_t value[48];
        value_text(row, value, std::size(value));
        const bool off = dimmed(kRows[row]);
        SetTextColor(dc, chosen ? RGB(0, 0, 0) : kText);
        DrawTextW(dc, kRows[row].label, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        SetTextColor(dc, chosen ? RGB(0, 0, 0) : off ? kDim : kAccent);
        DrawTextW(dc, value, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
    }

    wchar_t key[32], hint[96];
    key_name(g_open_key, key, static_cast<int>(std::size(key)));
    std::swprintf(hint, std::size(hint), L"↑↓ move    ←→ change    %ls close", key);
    RECT foot{px(18), all.bottom - px(kFooter), all.right - px(14), all.bottom};
    SetTextColor(dc, kDim);
    DrawTextW(dc, hint, -1, &foot, DT_SINGLELINE | DT_VCENTER | DT_LEFT);

    BitBlt(screen, 0, 0, all.right, all.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old_font);
    SelectObject(dc, old_bitmap);
    DeleteObject(font);
    DeleteObject(title);
    DeleteObject(back);
    DeleteObject(accent);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

LRESULT CALLBACK panel_proc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_PAINT) {
        PAINTSTRUCT ps;
        paint(BeginPaint(window, &ps));
        EndPaint(window, &ps);
        return 0;
    }
    if (message == WM_APP) { // x3Console's button, from its thread
        show(!g_open);
        return 0;
    }
    if (message == WM_TIMER) { // follow the game's window, and go when it is no longer in front
        if (!game_in_front())
            show(false);
        else
            place();
        return 0;
    }
    return DefWindowProcW(window, message, w, l);
}

// Every key press of the system passes here while the game runs; only the game's own are looked at.
// Keys the menu uses are kept from the game, so the arrows do not also steer.
LRESULT CALLBACK keys(int code, WPARAM w, LPARAM l)
{
    const auto& key = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(l);
    if (code != HC_ACTION || (w != WM_KEYDOWN && w != WM_SYSKEYDOWN) || !game_in_front())
        return CallNextHookEx(nullptr, code, w, l);
    if (key.vkCode == g_open_key) {
        g_open_key = static_cast<UINT>(get(L"open_key", VK_HOME)); // a new key takes effect at the next press of the old one
        show(!g_open);
        return 1;
    }
    if (!g_open)
        return CallNextHookEx(nullptr, code, w, l);
    switch (key.vkCode) {
    case VK_UP: g_row = (g_row + kRowCount - 1) % kRowCount; break;
    case VK_DOWN: g_row = (g_row + 1) % kRowCount; break;
    case VK_PRIOR: g_row = (g_row + kRowCount - kVisible) % kRowCount; break;
    case VK_NEXT: g_row = (g_row + kVisible) % kRowCount; break;
    case VK_LEFT: change(-1); break;
    case VK_RIGHT:
    case VK_RETURN: change(1); break;
    case VK_BACK:
    case VK_ESCAPE: show(false); return 1;
    default: return CallNextHookEx(nullptr, code, w, l);
    }
    // keep the chosen row on screen
    if (g_row < g_top)
        g_top = g_row;
    if (g_row >= g_top + kVisible)
        g_top = g_row - kVisible + 1;
    if (g_top > kRowCount - kVisible)
        g_top = kRowCount - kVisible < 0 ? 0 : kRowCount - kVisible;
    InvalidateRect(g_panel, nullptr, FALSE);
    return 1;
}

// The settings x3Console's "gps" command reads and writes: the menu's rows by their names in x3gps.ini.
struct Setting {
    const wchar_t* name;
    int otherwise, least, most;
};

void say(const char* format, ...)
{
    char text[160];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof text, format, args);
    va_end(args);
    x3console_print("x3gps", text);
}

// "gps menu" opens or closes the menu, "gps" lists the settings, "gps <setting>" shows one, "gps <setting> <value>" sets it, "gps preset <name>" the three switches.
// Runs on x3Console's thread: it only writes x3gps.ini, which the game's side reads as the menu's changes.
void gps_command(const char* args, void*)
{
    char word[32] = "", what[32] = "";
    const int got = std::sscanf(args, "%31s %31s", word, what);
    wchar_t name[32], value[32];
    std::swprintf(name, std::size(name), L"%hs", word);
    std::swprintf(value, std::size(value), L"%hs", what);
    if (!_wcsicmp(name, L"menu")) { // the menu belongs to its own thread
        PostMessageW(g_panel, WM_APP, 0, 0);
        return;
    }
    if (got < 1 || !_wcsicmp(name, L"preset")) {
        bool found = false;
        for (int p = 0; got == 2 && p < kPresetCount; ++p)
            if (!_wcsicmp(value, kPresets[p].name)) {
                found = true;
                for (int i = 0; i < 3; ++i)
                    set(kToggles[i], kPresets[p].values[i]);
            }
        if (got == 2 && !found)
            say("\x1b[31mno preset named %s\x1b[0m", what);
        const int now = preset();
        say("preset = %ls  \x1b[2m(default, smart, shortest, legal)\x1b[0m", now < 0 ? L"custom" : kPresets[now].name);
    }
    bool known = got < 1 || !_wcsicmp(name, L"preset");
    for (const Row& r : kRows) {
        if (!r.name || (got >= 1 && _wcsicmp(name, r.name)))
            continue;
        known = true;
        if (got == 2) {
            char* end = nullptr;
            const long to = std::strtol(what, &end, 10);
            if (end == what || *end) // "gps arrows on" would otherwise read as 0 and turn them off
                say("\x1b[31m%s is not a number\x1b[0m", what);
            else
                set(r.name, to < r.least ? r.least : to > r.most ? r.most : static_cast<int>(to));
        }
        say("%ls = %d  \x1b[2m(%d to %d)\x1b[0m", r.name, get(r.name, r.otherwise), r.least, r.most);
    }
    if (!known)
        say("\x1b[31mno setting named %s\x1b[0m: type gps for the list", word);
    InvalidateRect(g_panel, nullptr, FALSE);
}

void menu_button(const char*, void*) { PostMessageW(g_panel, WM_APP, 0, 0); }

DWORD WINAPI menu_thread(void* self)
{
    WNDCLASSW type{};
    type.lpfnWndProc = &panel_proc;
    type.hInstance = static_cast<HINSTANCE>(self);
    type.lpszClassName = L"x3GPS";
    RegisterClassW(&type);
    // Never takes the focus or the mouse: the game stays the window in front.
    g_panel = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, type.lpszClassName,
                              L"x3GPS", WS_POPUP, 0, 0, kWidth, kHeader, nullptr, nullptr, type.hInstance, nullptr);
    if (!g_panel)
        return 0;
    SetLayeredWindowAttributes(g_panel, 0, 238, LWA_ALPHA);
    x3console_register("gps", "[setting] [value]", "x3GPS: lists its settings, shows or sets one (gps preset smart), or opens its menu (gps menu)", &gps_command, nullptr);
    x3console_add_button("x3gps", "Open the menu", &menu_button, nullptr);
    g_open_key = static_cast<UINT>(get(L"open_key", VK_HOME));
    const HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, &keys, static_cast<HINSTANCE>(self), 0);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
        DispatchMessageW(&message);
    if (hook)
        UnhookWindowsHookEx(hook);
    return 0;
}

} // namespace

void x3gps_menu(HINSTANCE self)
{
    if (HANDLE thread = CreateThread(nullptr, 0, &menu_thread, self, 0, nullptr))
        CloseHandle(thread);
}
