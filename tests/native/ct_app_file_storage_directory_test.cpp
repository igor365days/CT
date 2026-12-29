#include <cassert>
#include <stdint.h>
#include <cstring>
#include <string>
#include <vector>

class String {
public:
    String() = default;
    String(const char* value) : value_(value ? value : "") {}
    const char* c_str() const { return value_.c_str(); }
private:
    std::string value_;
};

struct FakeEntry { std::string path; bool directory; };
class File {
public:
    File() = default;
    explicit File(bool directory) : valid_(true), directory_(directory) {}
    explicit operator bool() const { return valid_; }
    bool isDirectory() const { return directory_; }
    String name() const { return String(path_.c_str()); }
    void close() {}
    size_t size() const { return 0; }
    bool seek(uint32_t) { return true; }
    size_t read(uint8_t*, size_t) { return 0; }
    size_t write(const uint8_t*, size_t) { return 0; }
    File openNextFile() {
        if (!directory_ || index_ >= entries_.size()) return File();
        const FakeEntry& item = entries_[index_++];
        File result(item.directory);
        result.path_ = item.path;
        return result;
    }
    std::vector<FakeEntry> entries_;
    size_t index_ = 0;
    std::string path_;
private:
    bool valid_ = false;
    bool directory_ = false;
};

class FakeLittleFS {
public:
    bool begin(bool) { return true; }
    bool exists(const char* path) const { return std::strcmp(path, "/templates") == 0; }
    bool mkdir(const char*) { return true; }
    File open(const char* path, const char*) {
        if (std::strcmp(path, "/templates") != 0) return File();
        File directory(true);
        directory.entries_ = entries;
        return directory;
    }
    bool remove(const char*) { return true; }
    bool rename(const char*, const char*) { return true; }
    size_t totalBytes() const { return 4096; }
    size_t usedBytes() const { return 1024; }
    std::vector<FakeEntry> entries;
};
static FakeLittleFS LittleFS;

#include "../../projects/ct_transition_v0_1/ct_app_file_storage.h"

static bool matchJson(const char* path, bool isDirectory, void*) {
    return !isDirectory && std::strstr(path, ".json") != nullptr;
}
static bool matchAnything(const char*, bool, void*) { return true; }

int main() {
    LittleFS.entries = {
        {"/templates/subdir", true},
        {"/templates/tpl00001.zpl", false},
        {"/templates/tpl00001.json", false}
    };
    char found[64] = {};
    bool matched = false;
    assert(commonAppFileFindDirectoryEntry("/templates", matchJson, nullptr,
                                           found, sizeof(found), matched));
    assert(matched);
    assert(std::strcmp(found, "/templates/tpl00001.json") == 0);

    assert(commonAppFileFindDirectoryEntry("/templates", matchAnything, nullptr,
                                           found, sizeof(found), matched));
    assert(matched);
    assert(std::strcmp(found, "/templates/subdir") == 0);

    assert(commonAppFileFindDirectoryEntry("/templates", matchJson, nullptr,
                                           found, 8, matched) == false);
    assert(!matched);

    assert(commonAppFileFindDirectoryEntry("/templates", nullptr, nullptr,
                                           found, sizeof(found), matched) == false);
    assert(!matched);

    assert(commonAppFileFindDirectoryEntry("/missing", matchAnything, nullptr,
                                           found, sizeof(found), matched));
    assert(!matched);
    return 0;
}
