// Samuel Nuncio - CMPS 2143
// Opens the result in the default image viewer.
#include "Platform.h"

#if defined(_WIN32)
#include <windows.h>
#include <shellapi.h>
#else
#include <cstdlib>
namespace {
// Keep a filename as one shell argument, including spaces and apostrophes.
std::string quotePath(const std::string& path)
{
    std::string result = "'";
    for (char ch : path) {
        if (ch == '\'')
            result += "'\\''";
        else
            result += ch;
    }
    return result + "'";
}
}
#endif

// Uses the image path; returns whether the OS accepted the open request.
bool openInDefaultViewer(const std::string& path)
{
    if (path.empty())
        return false;
#if defined(_WIN32)
    return reinterpret_cast<INT_PTR>(ShellExecuteA(
        nullptr, "open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#elif defined(__APPLE__)
    std::string command = "open " + quotePath(path);
    return std::system(command.c_str()) == 0;
#else
    std::string command = "xdg-open " + quotePath(path) + " >/dev/null 2>&1";
    return std::system(command.c_str()) == 0;
#endif
}
