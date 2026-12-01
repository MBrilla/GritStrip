#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>

#define IDR_PAYLOAD_ZIP 101
#define IDR_SETUP_PS1   102

static bool writeResourceToFile(int resourceId, const std::wstring& outPath)
{
    HRSRC hRes = FindResourceW(nullptr, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
    if (!hRes) return false;

    HGLOBAL hData = LoadResource(nullptr, hRes);
    if (!hData) return false;

    DWORD size = SizeofResource(nullptr, hRes);
    const void* ptr = LockResource(hData);
    if (!ptr || size == 0) return false;

    HANDLE hFile = CreateFileW(outPath.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    DWORD written = 0;
    BOOL ok = WriteFile(hFile, ptr, size, &written, nullptr);
    CloseHandle(hFile);
    return ok && written == size;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    wchar_t tempPath[MAX_PATH] = {};
    if (GetTempPathW(MAX_PATH, tempPath) == 0)
        return 1;

    std::wstring workDir = std::wstring(tempPath) + L"GritStripSetup_" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(workDir.c_str(), nullptr);

    std::wstring zipPath = workDir + L"\\GritStrip-payload.zip";
    std::wstring ps1Path = workDir + L"\\setup-payload.ps1";

    if (!writeResourceToFile(IDR_PAYLOAD_ZIP, zipPath) ||
        !writeResourceToFile(IDR_SETUP_PS1, ps1Path))
    {
        MessageBoxW(nullptr, L"Failed to extract GritStrip installer files.",
                    L"GritStrip Setup Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    std::wstring cmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"" + ps1Path + L"\"";
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(L'\0');

    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi = {};
    DWORD exitCode = 1;

    if (CreateProcessW(nullptr, cmdBuf.data(), nullptr, nullptr, FALSE,
                       CREATE_NO_WINDOW, nullptr, workDir.c_str(), &si, &pi))
    {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &exitCode);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
    else
    {
        MessageBoxW(nullptr, L"Could not launch PowerShell installer script.",
                    L"GritStrip Setup Error", MB_OK | MB_ICONERROR);
    }

    DeleteFileW(zipPath.c_str());
    DeleteFileW(ps1Path.c_str());
    RemoveDirectoryW(workDir.c_str());
    return static_cast<int>(exitCode);
}
