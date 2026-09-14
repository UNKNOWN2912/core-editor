#include "FileManager.hpp"
#include <cstring>
#include <filesystem>
#include <fstream>

FileManager::FileManager()
{
    ChangeDirectory(std::filesystem::current_path().generic_string(), false);
}

FileManager::FileManager(std::string_view path)
{
    std::string absolutePath = std::filesystem::current_path().generic_string();
    if (std::filesystem::exists(path))
        absolutePath = std::filesystem::canonical(path).generic_string();

    ChangeDirectory(absolutePath, false);
}

FileManager::FileManager(const FileManager &manager) : mPath(manager.mPath), mHistory(manager.mHistory) {}

FileManager::FileManager(FileManager &&manager) : mPath(std::move(manager.mPath)), mHistory(std::move(manager.mHistory)) {}

FileManager &FileManager::operator=(const FileManager &manager)
{
    mPath = manager.mPath;
    mHistory = manager.mHistory;

    return *this;
}

FileManager &FileManager::operator=(FileManager &&manager)
{
    mPath = std::move(manager.mPath);
    mHistory = std::move(manager.mHistory);

    return *this;
}

void FileManager::ChangeDirectory(const std::string &path, bool writeHistory)
{
    if (writeHistory)
        WriteHistory(mPath);
    mPath = std::filesystem::canonical(path).generic_string();
}

void FileManager::NavigateBack()
{
    ChangeDirectory(std::filesystem::path(mPath).parent_path().generic_string());
}

void FileManager::NavigateForward()
{
    mPath = ReadRecentHistory(true);
}

void FileManager::GetEntryList(std::vector<FileEntry> &entries, std::string_view search, SortType sortType, bool showHidden)
{
    auto iterator = std::filesystem::directory_iterator(std::filesystem::path(mPath));
    entries.clear();

    for (const auto &entry : iterator)
    {
        std::string path = std::filesystem::canonical(entry.path()).generic_string();

        FileEntry e;
        e.absolutePath = entry.path().generic_string();
        e.relativePath = std::filesystem::relative(entry.path(), mPath).generic_string();
        e.isDirectory = entry.is_directory();

        if (!SearchMatch(e.relativePath, search) || (showHidden == false && e.relativePath[0] == '.'))
            continue;

        entries.emplace_back(e);
    }

    Sort(entries, sortType);
}

void FileManager::CreateDirectory(std::string_view name)
{
    std::filesystem::create_directory(mPath + std::string(name));
}

void FileManager::CreateFile(std::string_view name)
{
    std::ofstream output(mPath + std::string(name));
}

const std::string &FileManager::GetCurrentPath() const
{
    return mPath;
}

void FileManager::WriteHistory(const std::string &path)
{
    if (path == "/")
        return;

    mHistory.push(path);
}

std::string FileManager::ReadRecentHistory(bool remove)
{
    if (mHistory.size() == 0)
    {
        return std::filesystem::current_path().generic_string();
    }
    std::string path = mHistory.top();
    if (mHistory.size() == 1)
    {
        return path;
    }

    if (remove)
    {
        mHistory.pop();
    }

    return std::filesystem::canonical(path).generic_string();
}

void FileManager::ClearHistory()
{
    while (!mHistory.empty())
    {
        mHistory.pop();
    }
}

bool FileManager::SearchMatch(std::string_view path, std::string_view search)
{
    std::string lPath = ToLower(path.data());
    std::string lSearch = ToLower(search.data());

    return lPath.find(lSearch) != std::string::npos;
}

std::string FileManager::ToLower(const std::string &str)
{
    std::string result;
    for (char ch : str)
    {
        if ('A' <= ch && ch <= 'Z')
        {
            ch = 'a' + (ch - 'A');
        }
        result += ch;
    }

    return result;
}

void FileManager::Sort(std::vector<FileEntry> &entries, SortType sortType)
{
    switch (sortType)
    {
    case SortType::None:
        break;
    case SortType::Alphabetical:
        SortByAlphabetical(entries);
        break;
    case SortType::Size:
        SortBySize(entries);
        break;
    case SortType::ModifiedTime:
        SortByModifiedTime(entries);
        break;
    case SortType::Type:
        SortByType(entries);
        break;
    }
}

bool compare(const FileEntry &first, const FileEntry &second)
{
    return strcmp(first.relativePath.c_str(), second.relativePath.c_str()) < 0;
}

void FileManager::SortByAlphabetical(std::vector<FileEntry> &entries)
{
    if (entries.size() == 0)
        return;
    std::sort(entries.begin(), entries.end(), compare);
}

void FileManager::SortBySize(std::vector<FileEntry> &entries)
{
}

void FileManager::SortByModifiedTime(std::vector<FileEntry> &entries)
{
}

void FileManager::SortByType(std::vector<FileEntry> &entries)
{
    std::vector<FileEntry> files;
    std::vector<FileEntry> directories;

    for (const FileEntry &entry : entries)
    {
        if (entry.isDirectory)
        {
            directories.push_back(entry);
        }
        else
        {
            files.push_back(entry);
        }
    }

    std::sort(files.begin(), files.end(), compare);
    std::sort(directories.begin(), directories.end(), compare);

    entries.clear();
    entries.insert(entries.end(), directories.begin(), directories.end());
    entries.insert(entries.end(), files.begin(), files.end());
}
