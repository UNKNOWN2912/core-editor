#include "FileDialog.hpp"
#include "Core/Macro.hpp"
#include "Icon.hpp"
#include <format>
#include <misc/cpp/imgui_stdlib.h>
#include <vector>

std::string ToLower(const std::string &str)
{
    std::string result;
    result.reserve(str.size());

    for (char ch : str)
    {
        result += std::tolower(ch);
    }

    return result;
}

bool FileDialog::OpenFile(std::string_view label, std::string_view path, std::string &file, bool *opened, const FileDialogOpenFileConfig &config)
{
    WidgetData &data = mData[label.data()];

    if (!data.opened)
    {
        data.manager = FileManager(path);
    }

    if (!ImGui::Begin(label.data(), opened, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
    {
        ImGui::End();
        return false;
    }
    if (ImGui::Button(GetStringUtf8("{}", (char)Icon::Back).c_str()))
    {
        data.manager.NavigateBack();
    }
    ImGui::SameLine();
    if (ImGui::Button(GetStringUtf8("{}", (char)Icon::Front).c_str()))
    {
        data.manager.NavigateForward();
    }

    ImGui::SameLine();
    ImGui::InputText(GetStringUtf8("{}", (char)Icon::Search).c_str(), &data.search);

    ImGui::Text("dir: %s", data.manager.GetCurrentPath().c_str());

    data.manager.GetEntryList(data.entries, data.search, SortType::Type, false);

    if (ImGui::BeginPopup("FileDialogRightClickMenu"))
    {
        if (ImGui::Selectable(GetStringUtf8("{} New Folder", (char)Icon::Add).c_str()))
        {
        }
        if (!data.selectedPath.empty())
        {
            if (ImGui::Selectable(GetStringUtf8("{} Delete", (char)Icon::Delete).c_str()))
            {
            }
        }
        ImGui::EndPopup();
    }

    for (const auto &entry : data.entries)
    {
        Icon icon = entry.isDirectory ? Icon::Folder : Icon::File;

        if (entry.relativePath.find(".png") != std::string::npos)
        {
            icon = Icon::ImageFile;
        }
        if (entry.relativePath.find(".gltf") != std::string::npos)
        {
            icon = Icon::ThreeDimension;
        }

        std::string displayPath = GetStringUtf8("{} {}", (char)icon, entry.relativePath);

        if (ImGui::BeginChild("Selector", {0, 0}, ImGuiChildFlags_FrameStyle | ImGuiChildFlags_ResizeY))
        {
            if (ImGui::Selectable(displayPath.c_str(), data.selectedPath == entry.absolutePath, ImGuiSelectableFlags_AllowDoubleClick))
            {
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    if (entry.isDirectory)
                    {
                        data.manager.ChangeDirectory(entry.absolutePath);
                    }
                    else
                    {
                        data.opened = false;
                        file = entry.absolutePath;
                        ImGui::EndChild();
                        ImGui::End();
                        return true;
                    }
                }
                else
                {
                    LOG("selected: {}, path: {}", data.selectedPath, entry.absolutePath);
                    data.selectedPath = entry.absolutePath;
                }
            }

            ImGui::EndChild();
        }

        if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
        {
            ImGui::OpenPopup("FileDialogRightClickMenu");
        }
    }

    if (ImGui::Button("Open"))
    {
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
    }

    ImGui::End();

    data.opened = true;
    return false;
}

bool FileDialog::OpenDirectory(std::string_view label, std::string_view rootDirectory, std::string &directory, bool *opened, const FileDialogOpenDirectoryConfig &config)
{
    ImGui::Begin(label.data(), opened);

    ImGui::End();

    return false;
}
