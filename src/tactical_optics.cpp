// TacticalOptics.asi (0.1) — Lightweight Night Vision & Thermal optic overlay + live target counter.
// Toggle mode with F8 or ModMenu -> Tactical Optics (Off / Night Vision / Thermal).
// Uses only ViceHook 2D overlay and verified build 1.0.2.1 natives.
#define NOMINMAX
#include "kerosene_addon.h"
#include "nativecaller.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace ids {
constexpr uint64_t PLAYER = 0x6471F11FF69D8A77ull;
constexpr uint64_t EXISTS = 0xD1F0E9882BD42914ull;
constexpr uint64_t WHERE = 0x64E27BA58B6597BBull;
constexpr uint64_t IS_DEAD = 0x18AFB44582A4E077ull;
constexpr uint64_t SET_MAKE = 0xCCDFF9A55E50E9F7ull;
constexpr uint64_t SET_END = 0xEFAB646D8ED43960ull;
constexpr uint64_t SET_ITEM = 0xF05489EDD8A5D1D3ull;
constexpr uint64_t ITEM_IS = 0x2B1050F111FB3F50ull;
constexpr uint64_t ROUND = 0xF9ACE1E1A64A83B4ull;
}

static const KeroseneApiV1* g_api = nullptr;
static KeroItem g_modeRow{};
static int g_mode = 0;  // 0 Off, 1 Night Vision, 2 Thermal
static bool g_prevF8 = false;
static double g_scanAt = 0.0;
static double g_now = 0.0;
static int g_contacts = 0;
static float g_nearest = 0.0f;

static bool yes(uint64_t id, const Entity& e) { return (vh::invoke<uint64_t>(id, e) & 0xFF) != 0; }
static bool exists(const Entity& e) { return e.valid() && yes(ids::EXISTS, e); }

static void scanContacts(const Entity& her) {
    if (g_now < g_scanAt) return;
    g_scanAt = g_now + 0.35;
    const Vector3 p = vh::invoke<Vector3>(ids::WHERE, her, FALSE);
    const int set = vh::invoke<int>(ids::SET_MAKE, TRUE);
    if (!set) { g_contacts = 0; g_nearest = 0.f; return; }
    const int n = std::clamp(vh::invoke<int>(ids::ROUND, p, 120.f, set, 1), 0, 256);
    int alive = 0;
    float best = 9999.f;
    for (int i = 0; i < n; ++i) {
        const int item = vh::invoke<int>(ids::SET_ITEM, i, set);
        if (!item) continue;
        const Entity e = vh::invoke<Entity>(ids::ITEM_IS, item);
        if (!exists(e) || e == her || yes(ids::IS_DEAD, e)) continue;
        const Vector3 q = vh::invoke<Vector3>(ids::WHERE, e, FALSE);
        const float d = std::hypot(q.x - p.x, q.y - p.y);
        ++alive;
        if (d < best) best = d;
    }
    vh::invoke<void>(ids::SET_END, set);
    g_contacts = alive;
    g_nearest = alive ? best : 0.f;
}

static void drawOptic() {
    if (g_mode == 0) return;
    const bool nvg = (g_mode == 1);
    const uint32_t wash = nvg ? 0x16FF4A34u : 0x10287842u;
    const uint32_t vig = nvg ? 0x00140568u : 0x050A2270u;
    const uint32_t accent = nvg ? 0x55FF88CCu : 0xFF9E3DCCu;

    // Full-screen optic wash + subtle top/bottom/side vignette bands
    drawRect(0.f, 0.f, 1.f, 1.f, wash);
    drawRect(0.f, 0.f, 1.f, 0.08f, vig);
    drawRect(0.f, 0.92f, 1.f, 0.08f, vig);
    drawRect(0.f, 0.08f, 0.06f, 0.84f, vig);
    drawRect(0.94f, 0.08f, 0.06f, 0.84f, vig);

    // Subtle corner brackets + center reticle cross
    drawRect(0.492f, 0.499f, 0.006f, 0.002f, accent);
    drawRect(0.502f, 0.499f, 0.006f, 0.002f, accent);
    drawRect(0.499f, 0.488f, 0.002f, 0.008f, accent);
    drawRect(0.499f, 0.504f, 0.002f, 0.008f, accent);

    // Minimal HUD readout
    char buf[96]{};
    if (g_contacts > 0) snprintf(buf, sizeof buf, "%s  |  %d IN 120M  |  NEAREST %.0fM", nvg ? "NVG" : "THERMAL", g_contacts, g_nearest);
    else snprintf(buf, sizeof buf, "%s  |  NO CONTACTS", nvg ? "NVG" : "THERMAL");
    drawText(buf, 0.50f, 0.032f, 0.015f, accent, 1);
}

static void KEROSENE_CALL onMode(void*, int32_t v) {
    g_mode = std::clamp<int>(v, 0, 2);
}

static void KEROSENE_CALL onTick(void*, double dt) {
    g_now += std::clamp(dt, 0.0, 0.25);
    const bool down = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    if (down && !g_prevF8) {
        g_mode = (g_mode + 1) % 3;
        if (g_api) g_api->item_set_list(g_api->context, g_modeRow, g_mode);
    }
    g_prevF8 = down;
    if (g_mode == 0) return;

    const Entity her = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(her)) return;
    scanContacts(her);
    drawOptic();
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "local.tactical-optics");
    snprintf(out->name, sizeof out->name, "Tactical Optics");
    snprintf(out->version, sizeof out->version, "0.1");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    void* c = api->context;
    const KeroMenu page = api->menu_create(c, "Tactical Optics");
    static const char* const modes[] = {"Off", "Night Vision", "Thermal"};
    g_modeRow = api->add_list(c, page, "Optic Mode (F8)", "Cycles Off / Night Vision / Thermal with live contact range readout.", modes, 3, 0, onMode, nullptr);
    api->item_set_saved(c, g_modeRow, 0);
    api->register_tick(c, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { g_mode = 0; }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(h);
    return TRUE;
}
