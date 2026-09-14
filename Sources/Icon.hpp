#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include <format>
#include <string>

enum class Icon : unsigned char
{
    Hide = 127,
    Sun,
    Edit,
    ImageFile,
    Download,
    Show,
    Mouse,
    CopyFolder,
    Back,
    Front,
    AudioFile,
    Close,
    Bulb,
    Refresh,
    Remove,
    TickMark,
    Keyboard,
    ThreeDimension,
    Settings,
    Save,
    Calender,
    ZoomOut,
    TwoDimension,
    Home,
    Share,
    Stack,
    Fullscreen,
    SaveAs,
    Recent,
    Cancel,
    Add,
    Info,
    AddFolder,
    Star,
    ClearAll,
    JsonFile,
    CopyFile,
    SortAlphabetical,
    Delete,
    File,
    Terminal,
    Warning,
    Error,
    Undo,
    Redo,
    ZoomIn,
    Search,
    Folder
};

std::string GetStringUtf8(const std::string &str);

bool IconButton(const Icon &icon, ImFont *iconFont, ImVec2 size);

template <typename... Args>
std::string GetStringUtf8(std::string_view str, Args... args)
{
    std::string result;

    std::string formatted = std::vformat(str, std::make_format_args(args...));
    for (const unsigned char *p = (const unsigned char *)formatted.data(); *p; p++)
    {
        char buffer[5] = {};
        ImTextCharToUtf8(buffer, (unsigned int)*p);
        result += buffer;
    }

    return result;
}
