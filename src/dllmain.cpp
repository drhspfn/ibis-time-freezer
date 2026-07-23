#include <windows.h>
#include <MinHook.h>

using GetTickCount64Fn = ULONGLONG (WINAPI*)();

static GetTickCount64Fn originalGetTickCount64 = nullptr;
static ULONGLONG frozenTick = 0;

ULONGLONG WINAPI hookedGetTickCount64() {
    return frozenTick;
}

DWORD WINAPI InitializeHook(LPVOID) {
    frozenTick = ::GetTickCount64();

    if (MH_Initialize() != MH_OK) {
        return 1;
    }

    if (MH_CreateHookApi(
            L"kernel32.dll",
            "GetTickCount64",
            reinterpret_cast<LPVOID>(&hookedGetTickCount64),
            reinterpret_cast<LPVOID*>(&originalGetTickCount64)
        ) != MH_OK) {
        return 2;
    }

    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        return 3;
    }

    return 0;
}

BOOL WINAPI DllMain(
    HINSTANCE instance,
    DWORD reason,
    LPVOID reserved
) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            DisableThreadLibraryCalls(instance);
            CreateThread(
                nullptr,
                0,
                InitializeHook,
                nullptr,
                0,
                nullptr
            );
            break;

        case DLL_PROCESS_DETACH:
            MH_Uninitialize();
            break;
    }

    return TRUE;
}