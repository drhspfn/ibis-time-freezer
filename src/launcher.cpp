#include "launcher.h"
#include <tlhelp32.h>
#include <iostream>
#include <shobjidl.h>
#include <shlwapi.h>

std::vector<ProcessInfo> GetProcessList() {
    std::vector<ProcessInfo> processes;
    
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return processes;
    }

    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snap, &entry)) {
        do {
            ProcessInfo info;
            info.pid = entry.th32ProcessID;
            info.name = entry.szExeFile;
            
            HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, info.pid);
            if (hProcess) {
                wchar_t path[MAX_PATH];
                DWORD size = MAX_PATH;
                if (QueryFullProcessImageNameW(hProcess, 0, path, &size)) {
                    info.exePath = path;
                }
                CloseHandle(hProcess);
            }
            
            processes.push_back(info);
        } while (Process32NextW(snap, &entry));
    }

    CloseHandle(snap);
    return processes;
}

std::vector<DWORD> FindAllProcessesByName(const std::wstring& processName) {
    std::vector<DWORD> pids;
    auto processes = GetProcessList();
    
    for (const auto& proc : processes) {
        if (_wcsicmp(proc.name.c_str(), processName.c_str()) == 0) {
            pids.push_back(proc.pid);
        }
    }
    
    return pids;
}

std::wstring GetExeDirectory() {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring fullPath(path);
    size_t pos = fullPath.find_last_of(L"\\/");
    if (pos != std::wstring::npos) {
        return fullPath.substr(0, pos);
    }
    return L".";
}

bool LaunchIbisPaint() {
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        std::wcout << L"ERROR: CoInitializeEx failed" << std::endl;
        return false;
    }

    IApplicationActivationManager* pActMgr = nullptr;
    hr = CoCreateInstance(
        CLSID_ApplicationActivationManager,
        NULL,
        CLSCTX_LOCAL_SERVER,
        IID_IApplicationActivationManager,
        (LPVOID*)&pActMgr
    );

    if (FAILED(hr)) {
        std::wcout << L"ERROR: Failed to create IApplicationActivationManager" << std::endl;
        CoUninitialize();
        return false;
    }

    DWORD dwPID = 0;
    hr = pActMgr->ActivateApplication(
        L"ibisinc.ibisPaint_sxbx2qs82h9wr!App",
        NULL,
        AO_NONE,
        &dwPID
    );

    pActMgr->Release();
    CoUninitialize();

    if (FAILED(hr)) {
        std::wcout << L"ERROR: Failed to launch ibisPaint (code: " << hr << L")" << std::endl;
        return false;
    }

    std::wcout << L"[+] ibisPaint launched (PID: " << dwPID << L")" << std::endl;
    return true;
}

bool InjectDLL(DWORD pid, const std::wstring& dllPath) {
    HANDLE hProcess = OpenProcess(
        PROCESS_CREATE_THREAD |
        PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION |
        PROCESS_VM_WRITE |
        PROCESS_VM_READ,
        FALSE, 
        pid
    );
    
    if (!hProcess) {
        std::wcout << L"ERROR: Failed to open process (code: " << GetLastError() << L")" << std::endl;
        return false;
    }
    
    SIZE_T dllPathSize = (dllPath.length() + 1) * sizeof(wchar_t);
    LPVOID remoteMemory = VirtualAllocEx(
        hProcess,
        NULL,
        dllPathSize,
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );
    
    if (!remoteMemory) {
        std::wcout << L"ERROR: Memory allocation failed (code: " << GetLastError() << L")" << std::endl;
        CloseHandle(hProcess);
        return false;
    }
    
    if (!WriteProcessMemory(
        hProcess,
        remoteMemory,
        dllPath.c_str(),
        dllPathSize,
        NULL))
    {
        std::wcout << L"ERROR: WriteProcessMemory failed (code: " << GetLastError() << L")" << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }
    
    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    LPVOID loadLibraryAddr = (LPVOID)GetProcAddress(kernel32, "LoadLibraryW");
    
    if (!loadLibraryAddr) {
        std::wcout << L"ERROR: LoadLibraryW not found" << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }
    
    HANDLE remoteThread = CreateRemoteThread(
        hProcess,
        NULL,
        0,
        (LPTHREAD_START_ROUTINE)loadLibraryAddr,
        remoteMemory,
        0,
        NULL
    );
    
    if (!remoteThread) {
        std::wcout << L"ERROR: CreateRemoteThread failed (code: " << GetLastError() << L")" << std::endl;
        VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }
    
    WaitForSingleObject(remoteThread, INFINITE);
    
    DWORD exitCode = 0;
    GetExitCodeThread(remoteThread, &exitCode);
    
    CloseHandle(remoteThread);
    VirtualFreeEx(hProcess, remoteMemory, 0, MEM_RELEASE);
    CloseHandle(hProcess);
    
    if (exitCode == 0) {
        std::wcout << L"ERROR: LoadLibraryW returned NULL" << std::endl;
        return false;
    }
    
    return true;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    std::wcout << L"[*] Launching ibisPaint..." << std::endl;
    
    if (!LaunchIbisPaint()) {
        std::wcout << L"FAILED: Could not launch ibisPaint" << std::endl;
        system("pause");
        return 1;
    }
    
    Sleep(2000);
    
    std::wstring targetProcess = L"ibisPaint.exe";
    std::wstring dllName = L"speedhook.dll";
    
    std::wstring exeDir = GetExeDirectory();
    std::wstring dllFullPath = exeDir + L"\\" + dllName;
    
    if (GetFileAttributesW(dllFullPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::wcout << L"ERROR: DLL not found: " << dllFullPath << std::endl;
        system("pause");
        return 1;
    }
    
    std::wcout << L"[*] Looking for process: " << targetProcess << std::endl;
    
    DWORD targetPid = 0;
    int attempts = 0;
    
    while (attempts < 10) {
        auto pids = FindAllProcessesByName(targetProcess);
        if (!pids.empty()) {
            targetPid = pids[0];
            break;
        }
        attempts++;
        Sleep(500);
    }
    
    if (targetPid == 0) {
        std::wcout << L"ERROR: Process not found: " << targetProcess << std::endl;
        system("pause");
        return 1;
    }
    
    std::wcout << L"[+] Process found (PID: " << targetPid << L")" << std::endl;
    
    bool success = InjectDLL(targetPid, dllFullPath);
    
    if (success) {
        std::wcout << L"SUCCESS: DLL injected into " << targetProcess 
                   << L" (PID: " << targetPid << L")" << std::endl;
    } else {
        std::wcout << L"FAILED: DLL injection failed" << std::endl;
    }
    
    system("pause");
    return success ? 0 : 1;
}