// ============================================================================
// GHOST--LEADER // MH2Newgothik EDITION (dllmain.cpp)
// Author: Casper (fall-debug)
// ============================================================================
#include <windows.h>
#include <d3d9.h>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <cstdio>
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include <psapi.h>
#pragma comment(lib, "psapi.lib")

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ============================================================================
// 1. KONFIGURASI MH2Newgothik.ini
// ============================================================================
struct GothikConfig {
    char menuTitle[128] = "GHOST--LEADER // DEBUG SETTINGS";
    int toggleKey = VK_F11;
    int closeKey = VK_ESCAPE;
    bool menuOpen = false;
    bool fullScreenOverlay = true;

    int keyUp = VK_UP;
    int keyDown = VK_DOWN;
    int keyLeft = VK_LEFT;
    int keyRight = VK_RIGHT;
    int keyConfirm = VK_RETURN;
    int keyTabPrev = '1';
    int keyTabNext = '2';

    char customFontFile[128] = "manhunt2.ttf";
    float fontSize = 18.0f;
    float bgAlpha = 0.94f;
    bool enableVHSStatic = true;
    bool enableScanlines = true;

    float accentR = 0.80f, accentG = 0.06f, accentB = 0.10f;
    float textR = 0.92f, textG = 0.90f, textB = 0.86f;

    int selectionCursorStyle = 1; // 1 = Salib kebalik merah, 0 = Panah >>
    bool cursorGlow = true;
    bool enableSpinningPentagram = true;
    float pentagramSpinSpeed = 0.025f;
    float pentagramRadius = 145.0f;
    float pentagramPosXRatio = 0.78f;
    float pentagramPosYRatio = 0.56f;

    bool godMode = false;
    bool infStamina = false;
    bool infAmmo = false;
    bool noReload = false;
    bool oneHitExec = false;
    bool alwaysShadow = false;
    float moveSpeed = 1.0f;
    int executionLevel = 3;
    std::vector<std::string> weapons;
    int selectedWeaponIdx = 0;

    bool freezeAI = false;
    bool blindDeafHunters = false;
    bool firstPersonCam = false;
    bool freeCamNoclip = false;
    float fovOverride = 75.0f;
    bool removeCensorFilter = true;

    uintptr_t imageBase = 0x00400000;
    uintptr_t healthAddr = 0;
    uintptr_t staminaAddr = 0;
    uintptr_t ammoAddr = 0;
    uintptr_t posXAddr = 0;
    uintptr_t posYAddr = 0;
    uintptr_t posZAddr = 0;
    uintptr_t censorFilterAddr = 0;
} g_Cfg;
 // Fungsi Anti-Crash SEH
void SafeWriteFloat(uintptr_t addr, float val) {
    __try {
        if (addr > 0x10000 && !IsBadWritePtr((void*)addr, sizeof(float))) {
            *(float*)addr = val;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

void SafeWriteByte(uintptr_t addr, BYTE val) {
    __try {
        if (addr > 0x10000 && !IsBadWritePtr((void*)addr, sizeof(BYTE))) {
            *(BYTE*)addr = val;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

uintptr_t SafeReadPtr(uintptr_t addr) {
    __try {
        if (addr > 0x10000 && !IsBadReadPtr((void*)addr, sizeof(uintptr_t))) {
            return *(uintptr_t*)addr;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return 0;
}

// Universal Pattern Scanner
uintptr_t FindPattern(const char* pattern, const char* mask) {
    MODULEINFO modInfo = { 0 };
    HMODULE hModule = GetModuleHandleA(NULL);
    if (!hModule) return 0;

    GetModuleInformation(GetCurrentProcess(), hModule, &modInfo, sizeof(MODULEINFO));
    uintptr_t base = (uintptr_t)modInfo.lpBaseOfDll;
    uintptr_t size = (uintptr_t)modInfo.SizeOfImage;
    size_t patternLen = strlen(mask);

    __try {
        for (uintptr_t i = 0; i < size - patternLen; i++) {
            bool found = true;
            for (size_t j = 0; j < patternLen; j++) {
                if (mask[j] != '?' && pattern[j] != *(char*)(base + i + j)) {
                    found = false;
                    break;
                }
            }
            if (found) return base + i;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return 0;
}

// Cache alamat hasil scan otomatis
uintptr_t g_AutoPlayerPtr = 0;
uintptr_t g_AutoWeaponPtr = 0;
bool g_PatternScanned = false;

void ScanGamePatterns() {
    if (g_PatternScanned) return;
    g_PatternScanned = true;

    uintptr_t matchPlayer = FindPattern("\x8B\x0D\x00\x00\x00\x00\x85\xC9\x74\x00\xE8", "xx????xxx?x");
    if (matchPlayer != 0) {
        g_AutoPlayerPtr = SafeReadPtr(matchPlayer + 2);
    }

    uintptr_t matchWeapon = FindPattern("\xA1\x00\x00\x00\x00\x85\xC0\x74\x00\x8B\x48", "x????xxx?xx");
    if (matchWeapon != 0) {
        g_AutoWeaponPtr = SafeReadPtr(matchWeapon + 1);
    }
}

void KeepFullHealth() {
    ScanGamePatterns();
    uintptr_t targetPtr = (g_AutoPlayerPtr != 0) ? g_AutoPlayerPtr : 0x789490;
    uintptr_t player = SafeReadPtr(targetPtr);
    if (player != 0) {
        SafeWriteFloat(player + 0x124, 100.0f);
    }
}

void KeepInfiniteAmmo() {
    ScanGamePatterns();
    if (g_Cfg.ammoAddr != 0) {
        SafeWriteByte(g_Cfg.ammoAddr, 99);
        return;
    }
    uintptr_t targetPtr = (g_AutoWeaponPtr != 0) ? g_AutoWeaponPtr : 0x78149C;
    uintptr_t mgr = SafeReadPtr(targetPtr);
    if (mgr != 0) {
        SafeWriteByte(mgr + 0x10, 99);
    }
}

void KeepAlwaysInShadow() {
    ScanGamePatterns();
    uintptr_t targetPtr = (g_AutoPlayerPtr != 0) ? (g_AutoPlayerPtr + 0x14) : 0x7894A4;
    SafeWriteByte(targetPtr, 1);
}


const char* INI_FILE = ".\\MH2Newgothik.ini";

float ReadIniFloat(const char* sec, const char* key, float def) {
    char buf[64], defStr[64];
    sprintf_s(defStr, "%.3f", def);
    GetPrivateProfileStringA(sec, key, defStr, buf, sizeof(buf), INI_FILE);
    return (float)atof(buf);
}

uintptr_t ReadIniHex(const char* sec, const char* key, const char* def) {
    char buf[64];
    GetPrivateProfileStringA(sec, key, def, buf, sizeof(buf), INI_FILE);
    return (uintptr_t)strtoul(buf, nullptr, 16);
}

void SaveIniHex(const char* key, uintptr_t val) {
    char buf[32];
    sprintf_s(buf, "0x%08X", (unsigned int)val);
    WritePrivateProfileStringA("Memory_Addresses", key, buf, INI_FILE);
}

void LoadMH2NewgothikIni() {
    GetPrivateProfileStringA("General", "MenuTitle", "GHOST--LEADER // DEBUG SETTINGS", g_Cfg.menuTitle, sizeof(g_Cfg.menuTitle), INI_FILE);
    g_Cfg.toggleKey = GetPrivateProfileIntA("General", "ToggleKey", VK_F11, INI_FILE);
    g_Cfg.closeKey = GetPrivateProfileIntA("General", "CloseKey", VK_ESCAPE, INI_FILE);
    g_Cfg.menuOpen = GetPrivateProfileIntA("General", "StartOpen", 0, INI_FILE) != 0;
    g_Cfg.fullScreenOverlay = GetPrivateProfileIntA("General", "FullScreenOverlay", 1, INI_FILE) != 0;

    g_Cfg.keyUp = GetPrivateProfileIntA("Navigation", "KeyUp", VK_UP, INI_FILE);
    g_Cfg.keyDown = GetPrivateProfileIntA("Navigation", "KeyDown", VK_DOWN, INI_FILE);
    g_Cfg.keyLeft = GetPrivateProfileIntA("Navigation", "KeyLeft", VK_LEFT, INI_FILE);
    g_Cfg.keyRight = GetPrivateProfileIntA("Navigation", "KeyRight", VK_RIGHT, INI_FILE);
    g_Cfg.keyConfirm = GetPrivateProfileIntA("Navigation", "KeyConfirm", VK_RETURN, INI_FILE);
    g_Cfg.keyTabPrev = GetPrivateProfileIntA("Navigation", "KeyTabPrev", 'Q', INI_FILE);
    g_Cfg.keyTabNext = GetPrivateProfileIntA("Navigation", "KeyTabNext", 'E', INI_FILE);

    GetPrivateProfileStringA("Visuals_NewGothik", "CustomFontFile", "manhunt2.ttf", g_Cfg.customFontFile, sizeof(g_Cfg.customFontFile), INI_FILE);
    g_Cfg.fontSize = ReadIniFloat("Visuals_NewGothik", "FontSize", 18.0f);
    g_Cfg.bgAlpha = ReadIniFloat("Visuals_NewGothik", "BackgroundAlpha", 0.94f);
    g_Cfg.enableVHSStatic = GetPrivateProfileIntA("Visuals_NewGothik", "EnableVHSStatic", 1, INI_FILE) != 0;
    g_Cfg.enableScanlines = GetPrivateProfileIntA("Visuals_NewGothik", "EnableScanlines", 1, INI_FILE) != 0;

    g_Cfg.accentR = ReadIniFloat("Visuals_NewGothik", "AccentCrimsonR", 0.80f);
    g_Cfg.accentG = ReadIniFloat("Visuals_NewGothik", "AccentCrimsonG", 0.06f);
    g_Cfg.accentB = ReadIniFloat("Visuals_NewGothik", "AccentCrimsonB", 0.10f);
    g_Cfg.textR = ReadIniFloat("Visuals_NewGothik", "TextBoneWhiteR", 0.92f);
    g_Cfg.textG = ReadIniFloat("Visuals_NewGothik", "TextBoneWhiteG", 0.90f);
    g_Cfg.textB = ReadIniFloat("Visuals_NewGothik", "TextBoneWhiteB", 0.86f);

    g_Cfg.selectionCursorStyle = GetPrivateProfileIntA("Symbols_And_Effects", "SelectionCursorStyle", 1, INI_FILE);
    g_Cfg.cursorGlow = GetPrivateProfileIntA("Symbols_And_Effects", "CursorGlow", 1, INI_FILE) != 0;
    g_Cfg.enableSpinningPentagram = GetPrivateProfileIntA("Symbols_And_Effects", "EnableSpinningPentagram", 1, INI_FILE) != 0;
    g_Cfg.pentagramSpinSpeed = ReadIniFloat("Symbols_And_Effects", "PentagramSpinSpeed", 0.025f);
    g_Cfg.pentagramRadius = ReadIniFloat("Symbols_And_Effects", "PentagramRadius", 145.0f);
    g_Cfg.pentagramPosXRatio = ReadIniFloat("Symbols_And_Effects", "PentagramPosXRatio", 0.78f);
    g_Cfg.pentagramPosYRatio = ReadIniFloat("Symbols_And_Effects", "PentagramPosYRatio", 0.56f);

    g_Cfg.godMode = GetPrivateProfileIntA("Player_Defaults", "GodMode", 0, INI_FILE) != 0;
    g_Cfg.infStamina = GetPrivateProfileIntA("Player_Defaults", "InfiniteStamina", 0, INI_FILE) != 0;
    g_Cfg.infAmmo = GetPrivateProfileIntA("Player_Defaults", "InfiniteAmmo", 0, INI_FILE) != 0;
    g_Cfg.noReload = GetPrivateProfileIntA("Player_Defaults", "NoReload", 0, INI_FILE) != 0;
    g_Cfg.oneHitExec = GetPrivateProfileIntA("Player_Defaults", "OneHitExecution", 0, INI_FILE) != 0;
    g_Cfg.alwaysShadow = GetPrivateProfileIntA("Player_Defaults", "AlwaysInShadow", 0, INI_FILE) != 0;
    g_Cfg.moveSpeed = ReadIniFloat("Player_Defaults", "MovementSpeed", 1.0f);
    g_Cfg.executionLevel = GetPrivateProfileIntA("Player_Defaults", "ExecutionLevel", 3, INI_FILE);

    char weaponBuf[512];
    GetPrivateProfileStringA("Player_Defaults", "WeaponList", "Syringe,Crowbar,Glass Shard,Plastic Bag,Baseball Bat,Glock 17,Sawed-Off Shotgun", weaponBuf, sizeof(weaponBuf), INI_FILE);
    g_Cfg.weapons.clear();
    std::stringstream ss(weaponBuf);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) g_Cfg.weapons.push_back(item);
    }
    if (g_Cfg.weapons.empty()) g_Cfg.weapons.push_back("Syringe");

    g_Cfg.freezeAI = GetPrivateProfileIntA("World_And_Camera", "FreezeEnemyAI", 0, INI_FILE) != 0;
    g_Cfg.blindDeafHunters = GetPrivateProfileIntA("World_And_Camera", "BlindAndDeafHunters", 0, INI_FILE) != 0;
    g_Cfg.firstPersonCam = GetPrivateProfileIntA("World_And_Camera", "FirstPersonCam", 0, INI_FILE) != 0;
    g_Cfg.freeCamNoclip = GetPrivateProfileIntA("World_And_Camera", "FreeCamNoclip", 0, INI_FILE) != 0;
    g_Cfg.fovOverride = ReadIniFloat("World_And_Camera", "FOVOverride", 75.0f);
    g_Cfg.removeCensorFilter = GetPrivateProfileIntA("World_And_Camera", "RemoveCensorFilter", 1, INI_FILE) != 0;

    g_Cfg.imageBase = ReadIniHex("Memory_Addresses", "ImageBase", "0x00400000");
    g_Cfg.healthAddr = ReadIniHex("Memory_Addresses", "HealthAddress", "0x00000000");
    g_Cfg.staminaAddr = ReadIniHex("Memory_Addresses", "StaminaAddress", "0x00000000");
    g_Cfg.ammoAddr = ReadIniHex("Memory_Addresses", "AmmoAddress", "0x00000000");
    g_Cfg.posXAddr = ReadIniHex("Memory_Addresses", "PlayerPosXAddress", "0x00000000");
    g_Cfg.posYAddr = ReadIniHex("Memory_Addresses", "PlayerPosYAddress", "0x00000000");
    g_Cfg.posZAddr = ReadIniHex("Memory_Addresses", "PlayerPosZAddress", "0x00000000");
    g_Cfg.censorFilterAddr = ReadIniHex("Memory_Addresses", "CensorFilterAddress", "0x00000000");
}

// ============================================================================
// 2. INTERNAL LIVE RAM SCANNER (FLOAT & 4-BYTE)
// ============================================================================
std::vector<uintptr_t> g_ScanResults;
std::vector<float> g_ScanPrevFloat;

void ScanFirstFloat(float target) {
    g_ScanResults.clear();
    g_ScanPrevFloat.clear();
    MEMORY_BASIC_INFORMATION mbi;
    uintptr_t curr = g_Cfg.imageBase;

    while (curr < 0x7FFFFFFF) {
        if (VirtualQuery((LPCVOID)curr, &mbi, sizeof(mbi))) {
            if (mbi.State == MEM_COMMIT && mbi.Protect == PAGE_READWRITE) {
                float* pData = (float*)mbi.BaseAddress;
                size_t count = mbi.RegionSize / sizeof(float);
                for (size_t i = 0; i < count; i++) {
                    if (std::fabs(pData[i] - target) < 0.05f) {
                        g_ScanResults.push_back((uintptr_t)&pData[i]);
                        g_ScanPrevFloat.push_back(pData[i]);
                    }
                }
            }
            curr += mbi.RegionSize;
        } else {
            curr += 0x1000;
        }
    }
}

void ScanNextFloat(bool decreasedOnly, float exactVal) {
    std::vector<uintptr_t> nextAddrs;
    std::vector<float> nextVals;
    for (size_t i = 0; i < g_ScanResults.size(); i++) {
        if (IsBadReadPtr((void*)g_ScanResults[i], sizeof(float))) continue;
        float val = *(float*)g_ScanResults[i];
        bool ok = decreasedOnly ? (val < g_ScanPrevFloat[i] && val >= 0.0f)
                                : (std::fabs(val - exactVal) < 0.05f);
        if (ok) {
            nextAddrs.push_back(g_ScanResults[i]);
            nextVals.push_back(val);
        }
    }
    g_ScanResults = nextAddrs;
    g_ScanPrevFloat = nextVals;
}

void ApplyActiveCheats() {
        if (g_Cfg.godMode) {
        KeepFullHealth();
    }

    if (g_Cfg.infStamina && g_Cfg.staminaAddr && !IsBadWritePtr((void*)g_Cfg.staminaAddr, sizeof(float)))
        *(float*)g_Cfg.staminaAddr = 100.0f;
    if (g_Cfg.infAmmo) {
        KeepInfiniteAmmo();
    }
        if (g_Cfg.alwaysShadow) {
        KeepAlwaysInShadow();
    }

    if (g_Cfg.removeCensorFilter && g_Cfg.censorFilterAddr && !IsBadWritePtr((void*)g_Cfg.censorFilterAddr, sizeof(int)))
        *(int*)g_Cfg.censorFilterAddr = 0;
}

// ============================================================================
// 3. CUSTOM GRAPHICS: PENTAGRAM BERPUTAR, SCANLINES & SALIB KEBALIK
// ============================================================================
void DrawInvertedCrossCursor(ImDrawList* draw, ImVec2 pos, float size, ImU32 color, bool glow) {
    float cx = pos.x + size * 0.5f;
    float topY = pos.y + 2.0f;
    float botY = pos.y + size * 1.45f;
    float crossY = pos.y + size * 1.05f;
    float halfArm = size * 0.45f;

    if (glow) {
        ImU32 glowCol = IM_COL32(220, 20, 30, 75);
        draw->AddLine(ImVec2(cx, topY - 2), ImVec2(cx, botY + 2), glowCol, 6.0f);
        draw->AddLine(ImVec2(cx - halfArm - 2, crossY), ImVec2(cx + halfArm + 2, crossY), glowCol, 6.0f);
    }
    draw->AddLine(ImVec2(cx, topY), ImVec2(cx, botY), color, 2.5f);
    draw->AddLine(ImVec2(cx - halfArm, crossY), ImVec2(cx + halfArm, crossY), color, 2.5f);
}

void DrawSpinningPentagram(ImDrawList* draw, ImVec2 center, float radius, float angle, ImU32 color) {
    const float PI = 3.14159265f;
    ImU32 outerGlow = IM_COL32(180, 10, 20, 45);
    ImU32 ringCol = IM_COL32(204, 15, 25, 140);

    // Cincin lingkaran luar
    draw->AddCircle(center, radius * 1.12f, outerGlow, 64, 6.0f);
    draw->AddCircle(center, radius * 1.05f, ringCol, 64, 2.0f);
    draw->AddCircle(center, radius * 0.96f, ringCol, 64, 1.5f);

    // 5 titik bintang terbalik (inverted pentagram)
    ImVec2 pts[5];
    for (int i = 0; i < 5; i++) {
        float theta = angle + (PI * 0.5f) + (i * 2.0f * PI / 5.0f);
        pts[i] = ImVec2(center.x + cosf(theta) * radius, center.y + sinf(theta) * radius);
    }

    int order[5] = { 0, 2, 4, 1, 3 };
    for (int i = 0; i < 5; i++) {
        ImVec2 p1 = pts[order[i]];
        ImVec2 p2 = pts[order[(i + 1) % 5]];
        draw->AddLine(p1, p2, outerGlow, 6.0f);
        draw->AddLine(p1, p2, color, 2.2f);
    }
}

// ============================================================================
// 4. UI FULL-SCREEN MANHUNT 2 SETTINGS STYLE
// ============================================================================
int g_ActiveTab = 0;   // 0=PLAYER, 1=WORLD/AI, 2=CAMERA, 3=MEMORY, 4=CONFIG.INI
int g_SelectedRow = 0;
float g_PentagramAngle = 0.0f;

void HandleMenuNavigation(int maxRows) {
    if (GetAsyncKeyState(g_Cfg.keyTabNext) & 1) {
        g_ActiveTab = (g_ActiveTab + 1) % 5;
        g_SelectedRow = 0;
    }
    if (GetAsyncKeyState(g_Cfg.keyTabPrev) & 1) {
        g_ActiveTab = (g_ActiveTab + 4) % 5;
        g_SelectedRow = 0;
    }
    if (GetAsyncKeyState(g_Cfg.keyDown) & 1) {
        g_SelectedRow = (g_SelectedRow + 1) % maxRows;
    }
    if (GetAsyncKeyState(g_Cfg.keyUp) & 1) {
        g_SelectedRow = (g_SelectedRow - 1 + maxRows) % maxRows;
    }
}

void DrawSettingRow(ImDrawList* draw, int rowIdx, const char* label, const char* valueText, float startX, float startY, float rowWidth) {
    float y = startY + rowIdx * 34.0f;
    bool selected = (g_SelectedRow == rowIdx);

    ImU32 crimsonBar = IM_COL32((int)(g_Cfg.accentR * 255), (int)(g_Cfg.accentG * 255), (int)(g_Cfg.accentB * 255), 185);
    ImU32 textCol = IM_COL32((int)(g_Cfg.textR * 255), (int)(g_Cfg.textG * 255), (int)(g_Cfg.textB * 255), 255);
    ImU32 crimsonIcon = IM_COL32(230, 20, 30, 255);

    if (selected) {
        draw->AddRectFilled(ImVec2(startX - 8.0f, y - 4.0f), ImVec2(startX + rowWidth, y + 26.0f), crimsonBar);
        if (g_Cfg.selectionCursorStyle == 1) {
            DrawInvertedCrossCursor(draw, ImVec2(startX - 30.0f, y - 2.0f), 16.0f, crimsonIcon, g_Cfg.cursorGlow);
        } else {
            draw->AddText(ImVec2(startX - 28.0f, y), crimsonIcon, ">>");
        }
    }

    draw->AddText(ImVec2(startX, y), textCol, label);
    ImVec2 valSize = ImGui::CalcTextSize(valueText);
    draw->AddText(ImVec2(startX + rowWidth - valSize.x - 12.0f, y), textCol, valueText);
}

void RenderMH2NewgothikMenu() {
    if (GetAsyncKeyState(g_Cfg.toggleKey) & 1) g_Cfg.menuOpen = !g_Cfg.menuOpen;
    if (g_Cfg.menuOpen && (GetAsyncKeyState(g_Cfg.closeKey) & 1)) g_Cfg.menuOpen = false;
    if (!g_Cfg.menuOpen) return;

    ImGuiIO& io = ImGui::GetIO();
    ImVec2 disp = io.DisplaySize;

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(disp);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.03f, 0.03f, g_Cfg.bgAlpha));

    ImGui::Begin("##MH2NewgothikFull", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImU32 crimsonCol = IM_COL32((int)(g_Cfg.accentR * 255), (int)(g_Cfg.accentG * 255), (int)(g_Cfg.accentB * 255), 255);
    ImU32 boneWhite = IM_COL32((int)(g_Cfg.textR * 255), (int)(g_Cfg.textG * 255), (int)(g_Cfg.textB * 255), 255);
    ImU32 dimText = IM_COL32(160, 155, 150, 220);

    // 1. Efek Scanline VHS
    if (g_Cfg.enableScanlines) {
        for (float y = 0; y < disp.y; y += 4.0f) {
            draw->AddLine(ImVec2(0, y), ImVec2(disp.x, y), IM_COL32(0, 0, 0, 55), 1.0f);
        }
    }

    // 2. Pentagram Berputar di Sisi Kanan
    if (g_Cfg.enableSpinningPentagram) {
        g_PentagramAngle += g_Cfg.pentagramSpinSpeed;
        ImVec2 pentaCenter(disp.x * g_Cfg.pentagramPosXRatio, disp.y * g_Cfg.pentagramPosYRatio);
        DrawSpinningPentagram(draw, pentaCenter, g_Cfg.pentagramRadius, g_PentagramAngle, crimsonCol);
    }

    // 3. Header ala Options Manhunt 2
    float marginX = disp.x * 0.055f;
    draw->AddText(ImVec2(marginX, disp.y * 0.05f), boneWhite, g_Cfg.menuTitle);
    char subHeader[128];
    sprintf_s(subHeader, "[ DIRECTX 9 OVERRIDE // BASE: 0x%08X // EDITION: MH2Newgothik ]", (unsigned int)g_Cfg.imageBase);
    draw->AddText(ImVec2(marginX, disp.y * 0.095f), crimsonCol, subHeader);

    // 4. Bar Tab Horizontal
    const char* tabs[5] = { "PLAYER", "WORLD / AI", "CAMERA", "MEMORY", "CONFIG.INI" };
    float tabY = disp.y * 0.145f;
    float tabW = (disp.x - marginX * 2.0f) / 5.0f;
    for (int t = 0; t < 5; t++) {
        ImVec2 tMin(marginX + t * tabW + 4.0f, tabY);
        ImVec2 tMax(marginX + (t + 1) * tabW - 4.0f, tabY + 30.0f);
        if (t == g_ActiveTab) {
            draw->AddRectFilled(tMin, tMax, IM_COL32(190, 15, 25, 210));
        } else {
            draw->AddRect(tMin, tMax, IM_COL32(120, 115, 115, 140));
        }
        ImVec2 txtSz = ImGui::CalcTextSize(tabs[t]);
        draw->AddText(ImVec2(tMin.x + (tabW - 8.0f - txtSz.x) * 0.5f, tMin.y + 6.0f), boneWhite, tabs[t]);
    }
    draw->AddLine(ImVec2(marginX, tabY + 38.0f), ImVec2(disp.x - marginX, tabY + 38.0f), IM_COL32(140, 130, 130, 140), 1.5f);

    // 5. Konten Masing-Masing Tab
    float listStartY = tabY + 55.0f;
    float listWidth = disp.x * 0.52f;
    bool confirmPressed = (GetAsyncKeyState(g_Cfg.keyConfirm) & 1) != 0;
    bool leftPressed = (GetAsyncKeyState(g_Cfg.keyLeft) & 1) != 0;
    bool rightPressed = (GetAsyncKeyState(g_Cfg.keyRight) & 1) != 0;

    if (g_ActiveTab == 0) { // --- TAB 0: PLAYER ---
        HandleMenuNavigation(10);
        if (confirmPressed || leftPressed || rightPressed) {
            if (g_SelectedRow == 0) g_Cfg.godMode = !g_Cfg.godMode;
            else if (g_SelectedRow == 1) g_Cfg.infStamina = !g_Cfg.infStamina;
            else if (g_SelectedRow == 2) g_Cfg.infAmmo = !g_Cfg.infAmmo;
            else if (g_SelectedRow == 3) g_Cfg.noReload = !g_Cfg.noReload;
            else if (g_SelectedRow == 4) g_Cfg.oneHitExec = !g_Cfg.oneHitExec;
            else if (g_SelectedRow == 5) g_Cfg.alwaysShadow = !g_Cfg.alwaysShadow;
            else if (g_SelectedRow == 6) {
                if (leftPressed) g_Cfg.moveSpeed = max(0.5f, g_Cfg.moveSpeed - 0.25f);
                if (rightPressed) g_Cfg.moveSpeed = min(5.0f, g_Cfg.moveSpeed + 0.25f);
            } else if (g_SelectedRow == 7) {
                if (leftPressed) g_Cfg.executionLevel = (g_Cfg.executionLevel + 3) % 4;
                if (rightPressed || confirmPressed) g_Cfg.executionLevel = (g_Cfg.executionLevel + 1) % 4;
            } else if (g_SelectedRow == 8) {
                int n = (int)g_Cfg.weapons.size();
                if (leftPressed) g_Cfg.selectedWeaponIdx = (g_Cfg.selectedWeaponIdx - 1 + n) % n;
                if (rightPressed) g_Cfg.selectedWeaponIdx = (g_Cfg.selectedWeaponIdx + 1) % n;
            }
        }

        const char* execNames[4] = { "< NORMAL >", "< HASTY / WHITE >", "< VIOLENT / YELLOW >", "< RED / LETHAL >" };
        char spdBuf[32], weapBuf[96], hpBuf[32];
        sprintf_s(spdBuf, "%.2fX", g_Cfg.moveSpeed);
        sprintf_s(weapBuf, "< %s >", g_Cfg.weapons[g_Cfg.selectedWeaponIdx].c_str());
        sprintf_s(hpBuf, "0x%08X", (unsigned int)g_Cfg.healthAddr);

        DrawSettingRow(draw, 0, "GOD MODE (IMMORTAL)", g_Cfg.godMode ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 1, "INFINITE STAMINA", g_Cfg.infStamina ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 2, "INFINITE AMMO", g_Cfg.infAmmo ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 3, "NO RELOAD", g_Cfg.noReload ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 4, "ONE HIT EXECUTION", g_Cfg.oneHitExec ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 5, "ALWAYS IN SHADOW", g_Cfg.alwaysShadow ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 6, "MOVEMENT SPEED", spdBuf, marginX, listStartY, listWidth);
        DrawSettingRow(draw, 7, "EXECUTION LEVEL", execNames[g_Cfg.executionLevel], marginX, listStartY, listWidth);
        DrawSettingRow(draw, 8, "WEAPON SPAWNER", weapBuf, marginX, listStartY, listWidth);
        DrawSettingRow(draw, 9, "ACTIVE HP POINTER", hpBuf, marginX, listStartY, listWidth);
    }
    else if (g_ActiveTab == 1) { // --- TAB 1: WORLD / AI ---
        HandleMenuNavigation(3);
        if (confirmPressed || leftPressed || rightPressed) {
            if (g_SelectedRow == 0) g_Cfg.freezeAI = !g_Cfg.freezeAI;
            else if (g_SelectedRow == 1) g_Cfg.blindDeafHunters = !g_Cfg.blindDeafHunters;
            else if (g_SelectedRow == 2) g_Cfg.removeCensorFilter = !g_Cfg.removeCensorFilter;
        }
        DrawSettingRow(draw, 0, "FREEZE ALL ENEMY AI", g_Cfg.freezeAI ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 1, "BLIND & DEAF HUNTERS", g_Cfg.blindDeafHunters ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 2, "REMOVE CENSOR FILTER", g_Cfg.removeCensorFilter ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
    }
    else if (g_ActiveTab == 2) { // --- TAB 2: CAMERA ---
        HandleMenuNavigation(3);
        if (confirmPressed || leftPressed || rightPressed) {
            if (g_SelectedRow == 0) g_Cfg.firstPersonCam = !g_Cfg.firstPersonCam;
            else if (g_SelectedRow == 1) g_Cfg.freeCamNoclip = !g_Cfg.freeCamNoclip;
            else if (g_SelectedRow == 2) {
                if (leftPressed) g_Cfg.fovOverride = max(45.0f, g_Cfg.fovOverride - 5.0f);
                if (rightPressed) g_Cfg.fovOverride = min(120.0f, g_Cfg.fovOverride + 5.0f);
            }
        }
        char fovBuf[32];
        sprintf_s(fovBuf, "%.1f", g_Cfg.fovOverride);
        DrawSettingRow(draw, 0, "FIRST PERSON MODE", g_Cfg.firstPersonCam ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 1, "FREE CAM / NOCLIP", g_Cfg.freeCamNoclip ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 2, "FOV OVERRIDE", fovBuf, marginX, listStartY, listWidth);
    }
    else if (g_ActiveTab == 3) { // --- TAB 3: LIVE RAM SCANNER ---
        ImGui::SetCursorPos(ImVec2(marginX, listStartY));
        ImGui::BeginChild("ScannerPanel", ImVec2(listWidth, disp.y * 0.62f), false);
        static float targetFloat = 100.0f;
        ImGui::TextColored(ImVec4(0.92f, 0.90f, 0.86f, 1.0f), "LIVE RAM SCANNER (FLOAT - TANPA CHEAT ENGINE)");
        ImGui::InputFloat("Target Value", &targetFloat);
        if (ImGui::Button("First Scan")) ScanFirstFloat(targetFloat);
        ImGui::SameLine();
        if (ImGui::Button("Next (Exact)")) ScanNextFloat(false, targetFloat);
        ImGui::SameLine();
        if (ImGui::Button("Next (Turun)")) ScanNextFloat(true, 0.0f);

        ImGui::Text("Ditemukan: %d alamat", (int)g_ScanResults.size());
        ImGui::Separator();

        int maxShow = g_ScanResults.size() > 10 ? 10 : (int)g_ScanResults.size();
        for (int i = 0; i < maxShow; i++) {
            uintptr_t addr = g_ScanResults[i];
            float curVal = IsBadReadPtr((void*)addr, sizeof(float)) ? 0.0f : *(float*)addr;
            ImGui::Text("0x%08X = %.2f", (unsigned int)addr, curVal);
            ImGui::SameLine();
            char b1[24], b2[24];
            sprintf_s(b1, "Set HP##%d", i);
            sprintf_s(b2, "Set STM##%d", i);
            if (ImGui::SmallButton(b1)) { g_Cfg.healthAddr = addr; SaveIniHex("HealthAddress", addr); }
            ImGui::SameLine();
            if (ImGui::SmallButton(b2)) { g_Cfg.staminaAddr = addr; SaveIniHex("StaminaAddress", addr); }
        }
        ImGui::EndChild();
    }
    else if (g_ActiveTab == 4) { // --- TAB 4: CONFIG.INI ---
        HandleMenuNavigation(2);
        if (confirmPressed) {
            if (g_SelectedRow == 0) LoadMH2NewgothikIni();
            else if (g_SelectedRow == 1) g_Cfg.enableSpinningPentagram = !g_Cfg.enableSpinningPentagram;
        }
        DrawSettingRow(draw, 0, "RELOAD MH2Newgothik.ini", "[ PRESS ENTER ]", marginX, listStartY, listWidth);
        DrawSettingRow(draw, 1, "SPINNING PENTAGRAM EFFECT", g_Cfg.enableSpinningPentagram ? "[ ON ]" : "[ OFF ]", marginX, listStartY, listWidth);
    }

    // 6. Bar Petunjuk Bawah
    float footerY = disp.y * 0.91f;
    draw->AddLine(ImVec2(marginX, footerY - 10.0f), ImVec2(disp.x - marginX, footerY - 10.0f), IM_COL32(140, 130, 130, 140), 1.5f);
    draw->AddText(ImVec2(marginX, footerY), dimText,
        "[UP/DOWN] SELECT   [LEFT/RIGHT] CHANGE   [Q/E] TAB   [ENTER] CONFIRM   [ESC / F11] RESUME GAME");

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

// ============================================================================
// 5. DIRECTX 9 HOOK (ENDSCENE) & DLL ENTRY POINT
// ============================================================================
typedef HRESULT(APIENTRY* EndScene_t)(LPDIRECT3DDEVICE9);
EndScene_t oEndScene = nullptr;
WNDPROC oWndProc = nullptr;
HWND g_hWnd = nullptr;
bool g_ImGuiInitialized = false;

LRESULT CALLBACK HookedWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (g_Cfg.menuOpen && ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
        return true;
    return CallWindowProcA(oWndProc, hWnd, uMsg, wParam, lParam);
}

HRESULT APIENTRY HookedEndScene(LPDIRECT3DDEVICE9 pDevice) {
    if (!g_ImGuiInitialized) {
        D3DDEVICE_CREATION_PARAMETERS params;
        pDevice->GetCreationParameters(&params);
        g_hWnd = params.hFocusWindow;
        oWndProc = (WNDPROC)SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, (LONG_PTR)HookedWndProc);

        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        if (GetFileAttributesA(g_Cfg.customFontFile) != INVALID_FILE_ATTRIBUTES) {
            io.Fonts->AddFontFromFileTTF(g_Cfg.customFontFile, g_Cfg.fontSize);
        }
        ImGui_ImplWin32_Init(g_hWnd);
        ImGui_ImplDX9_Init(pDevice);
        g_ImGuiInitialized = true;
    }

    
    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    RenderMH2NewgothikMenu();

    ImGui::EndFrame();
    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

    return oEndScene(pDevice);
}

void PatchVTable(void** vtable, int index, void* hookFunc, void** origFunc) {
    DWORD oldProtect;
    VirtualProtect(&vtable[index], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect);
    *origFunc = vtable[index];
    vtable[index] = hookFunc;
    VirtualProtect(&vtable[index], sizeof(void*), oldProtect, &oldProtect);
}

DWORD WINAPI MainThread(LPVOID lpParam) {
    LoadMH2NewgothikIni();

    // Tunggu d3d9.dll siap di proses Manhunt2.exe
    HMODULE hD3D9 = nullptr;
    while (!(hD3D9 = GetModuleHandleA("d3d9.dll"))) Sleep(100);

    IDirect3D9* pD3D = Direct3DCreate9(D3D_SDK_VERSION);
    if (!pD3D) return 0;

    D3DPRESENT_PARAMETERS d3dpp = {};
    d3dpp.Windowed = TRUE;
    d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    d3dpp.hDeviceWindow = GetDesktopWindow();

    IDirect3DDevice9* pDummyDevice = nullptr;
    if (SUCCEEDED(pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, d3dpp.hDeviceWindow,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &pDummyDevice))) {
        void** vtable = *(void***)pDummyDevice;
        PatchVTable(vtable, 42, (void*)HookedEndScene, (void**)&oEndScene);
        pDummyDevice->Release();
    }
    pD3D->Release();
      while (true) {
        ApplyActiveCheats();
        Sleep(1);
    }

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
    }
    return TRUE;
}
