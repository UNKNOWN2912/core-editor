#pragma once
#include <stack>
#include <string>
#include <vector>

struct FileEntry
{
    std::string absolutePath;
    std::string relativePath;
    bool isDirectory = false;

    FileEntry() = default;
    FileEntry(std::string_view absolutePath, std::string_view relativePath, bool directory) : absolutePath(absolutePath), isDirectory(directory) {}
};

enum class SortType
{
    None = 0,
    Alphabetical,
    Size,
    ModifiedTime,
    Type,
};

class FileManager
{
public:
    FileManager();
    FileManager(std::string_view path);
    FileManager(const FileManager &manager);
    FileManager(FileManager &&manager);
    FileManager &operator=(const FileManager &manager);
    FileManager &operator=(FileManager &&manager);

    void ChangeDirectory(const std::string &path, bool writeHistory = true);
    void NavigateBack();
    void NavigateForward();
    void GetEntryList(std::vector<FileEntry> &entries, std::string_view search = "", SortType sortType = SortType::None, bool showHidden = false);
    void CreateDirectory(std::string_view name);
    void CreateFile(std::string_view name);

    [[nodiscard]]
    const std::string &GetCurrentPath() const;

private:
    void WriteHistory(const std::string &path);
    std::string ReadRecentHistory(bool remove = false);
    void ClearHistory();

    bool SearchMatch(std::string_view path, std::string_view search);
    std::string ToLower(const std::string &str);

    void Sort(std::vector<FileEntry> &entries, SortType sortType);

    void SortByAlphabetical(std::vector<FileEntry> &entries);
    void SortBySize(std::vector<FileEntry> &entries);
    void SortByModifiedTime(std::vector<FileEntry> &entries);
    void SortByType(std::vector<FileEntry> &entries);

    std::string mPath;
    std::stack<std::string> mHistory;
};