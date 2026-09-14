#pragma once
#include "FileManager.hpp"
#include <imgui.h>
#include <unordered_map>
#include <vector>

struct FileDialogOpenFileConfig
{
    bool showHiddenFiles = false;
    ImFont *iconFont = nullptr;
};

struct FileDialogOpenDirectoryConfig
{
    bool showHiddenDirectories = false;
};

struct WidgetData
{
    bool opened = false;
    std::string search;
    std::string selectedPath;
    FileManager manager;
    std::vector<FileEntry> entries;
};

class FileDialog
{
public:
    bool OpenFile(std::string_view label, std::string_view rootDirectory, std::string &file, bool *opened = nullptr, const FileDialogOpenFileConfig &config = {});
    bool OpenDirectory(std::string_view label, std::string_view rootDirectory, std::string &directory, bool *opened = nullptr, const FileDialogOpenDirectoryConfig &config = {});

private:
    std::unordered_map<std::string, WidgetData> mData;
};

struct ShaderPath
{
    std::string vertexPath;
    std::string fragmentPath;
    std::string id;
};
