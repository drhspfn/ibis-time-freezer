#pragma once

#include <windows.h>
#include <string>
#include <vector>

struct ProcessInfo {
    DWORD pid;
    std::wstring name;
    std::wstring exePath;
};

std::vector<ProcessInfo> GetProcessList();
std::vector<DWORD> FindAllProcessesByName(const std::wstring& processName);
std::wstring GetExeDirectory();
bool LaunchIbisPaint();
bool InjectDLL(DWORD pid, const std::wstring& dllPath);