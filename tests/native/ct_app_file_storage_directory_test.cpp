#include <cassert>
#include <algorithm>
#include <stdint.h>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cerrno>

class String {
public:
    String() = default;
    String(const char* value) : value_(value ? value : "") {}
    const char* c_str() const { return value_.c_str(); }
private:
    std::string value_;
};

struct FakeEntry { std::string path; bool directory; size_t size; };
static int openHandles = 0;
static bool failRead = false;
static bool failRemove = false;
static int failAfterEntries = -1;

class File {
public:
    File() = default;
    File(bool directory, const std::vector<FakeEntry>& entries)
        : valid_(true), directory_(directory), entries_(entries) { ++openHandles; }
    File(bool directory, const FakeEntry& entry)
        : valid_(true), directory_(directory), size_(entry.size), path_(entry.path) { ++openHandles; }
    File(const File& other) = delete;
    File& operator=(const File& other) = delete;
    File(File&& other) noexcept { moveFrom(other); }
    File& operator=(File&& other) noexcept {
        if(this!=&other){close();moveFrom(other);} return *this;
    }
    ~File(){close();}
    explicit operator bool() const { return valid_; }
    bool isDirectory() const { return directory_; }
    String name() const {
        const size_t slash = path_.find_last_of('/');
        return String(path_.substr(slash == std::string::npos ? 0 : slash + 1).c_str());
    }
    size_t size() const { return size_; }
    int available() const { return directory_ && index_ < entries_.size() ? 1 : 0; }
    void close(){if(valid_){valid_=false;--openHandles;}}
    bool seek(uint32_t){return true;}
    size_t read(uint8_t*,size_t){return failRead?0:0;}
    size_t write(const uint8_t*,size_t){return 0;}
    File openNextFile(){
        if (failRead || failAfterEntries == 0) { errno = EIO; return File(); }
        if(!valid_||!directory_||index_>=entries_.size()) return File();
        if (failAfterEntries > 0) --failAfterEntries;
        const FakeEntry& item = entries_[index_++];
        return File(item.directory, item);
    }
private:
    void moveFrom(File& o){
        valid_=o.valid_; directory_=o.directory_; entries_=std::move(o.entries_);
        index_=o.index_; path_=std::move(o.path_); size_=o.size_; o.valid_=false;
    }
    bool valid_=false,directory_=false;
    std::vector<FakeEntry> entries_;
    size_t index_=0,size_=0;
    std::string path_;
};

class FakeLittleFS {
public:
    bool begin(bool formatOnFail){lastFormatFlag=formatOnFail;return mountOk;}
    bool exists(const char* path)const{return directories.count(path)||files.count(path);}
    bool mkdir(const char* path){directories.insert(path);return true;}
    File open(const char* path,const char*){
        if (failOpen) return File();
        if(directories.count(path)){
            std::vector<FakeEntry> children;
            const std::string prefix=std::strcmp(path,"/")==0?"/":std::string(path)+"/";
            for(const auto& dir:directories){
                if(dir != path && dir.compare(0,prefix.size(),prefix)==0 && dir.find('/',prefix.size())==std::string::npos)
                    children.push_back({dir,true,0});
            }
            for(const auto& item:files){
                if(item.first.compare(0,prefix.size(),prefix)==0 && item.first.find('/',prefix.size())==std::string::npos)
                    children.push_back({item.first,false,item.second});
            }
            if (reverseDirectoryOrder) std::reverse(children.begin(), children.end());
            return File(true,children);
        }
        auto it=files.find(path);
        if(it!=files.end()) return File(false,FakeEntry{path,false,it->second});
        return File();
    }
    bool remove(const char* path){if(failRemove)return false;return files.erase(path)>0;}
    bool rename(const char*,const char*){return true;}
    size_t totalBytes()const{return total;}
    size_t usedBytes()const{return used;}
    bool mountOk=true,lastFormatFlag=true,failOpen=false,failIteration=false,reverseDirectoryOrder=false;
    size_t total=4096,used=1024;
    std::set<std::string> directories{"/","/templates","/templates/nested"};
    std::map<std::string,size_t> files;
};
static FakeLittleFS LittleFS;

#include "../../projects/ct_transition_v0_1/ct_app_file_storage.h"

struct Scan { const char* extension; };
static bool matchByExtension(const char* path,bool isDirectory,void* context){
    const Scan* scan=static_cast<const Scan*>(context);
    return !isDirectory && std::strstr(path,scan->extension)!=nullptr;
}
static bool matchAll(const char*,bool,void*){return true;}
static bool matchAllMetadata(const char*,bool,size_t,void*){return true;}
static bool matchSecondFile(const char* path,bool isDirectory,size_t,void*){
    return !isDirectory && std::strstr(path,"b.bin")!=nullptr;
}
static bool matchNestedDirectory(const char* path,bool isDirectory,size_t,void*){
    return isDirectory && std::strstr(path,"nested")!=nullptr;
}
static bool matchTemplatesDirectory(const char* path,bool isDirectory,size_t,void*){
    return isDirectory && std::strcmp(path,"/templates")==0;
}

int main(){
    // Mount failure must never request formatting.
    LittleFS.mountOk=false;
    size_t freeBytes=99;
    assert(!commonAppFileFreeBytes(freeBytes));
    assert(freeBytes==0);
    assert(!LittleFS.lastFormatFlag);

    // The fake service models a fresh boot for the remaining checks.
    commonAppFileMountAttempted=false;
    commonAppFileMounted=false;
    LittleFS.mountOk=true;
    LittleFS.files["/templates/a.json"]=17;
    LittleFS.files["/templates/b.bin"]=23;

    CommonAppFileCapacity capacity={};
    assert(commonAppFileCapacity(capacity));
    assert(capacity.totalBytes==4096 && capacity.usedBytes==1024 && capacity.freeBytes==3072);
    freeBytes=0;
    assert(commonAppFileFreeBytes(freeBytes) && freeBytes==capacity.freeBytes);

    char found[64]={}; bool matched=false;
    Scan json={".json"};
    assert(commonAppFileFindDirectoryEntry("/templates",matchByExtension,&json,found,sizeof(found),matched));
    assert(matched && std::strcmp(found,"/templates/a.json")==0);
    assert(openHandles==0);

    assert(commonAppFileFindDirectoryEntry("/templates",matchAll,nullptr,found,sizeof(found),matched));
    assert(matched && openHandles==0);

    assert(commonAppFileDirectoryPathValid("/") && LittleFS.exists("/"));
    {
        File root = LittleFS.open("/", "r");
        assert(root && root.isDirectory());
        File first = root.openNextFile();
        assert(first && first.isDirectory());
        assert(std::strcmp(first.name().c_str(), "templates")==0);
        first.close();
        root.close();
    }
    char inventoryPath[64]={}; bool inventoryFound=false; bool inventoryDirectory=false;
    size_t inventorySize=0;
    assert(commonAppFileInventoryNext("/",nullptr,matchTemplatesDirectory,nullptr,inventoryPath,
                                      sizeof(inventoryPath),inventoryFound,
                                      inventoryDirectory,inventorySize));
    assert(inventoryFound && inventoryDirectory && inventorySize==0);
    assert(std::strcmp(inventoryPath,"/templates")==0 && openHandles==0);
    assert(commonAppFileInventoryNext("/templates",nullptr,matchSecondFile,nullptr,inventoryPath,
                                      sizeof(inventoryPath),inventoryFound,
                                      inventoryDirectory,inventorySize));
    assert(inventoryFound && !inventoryDirectory && inventorySize==23);
    assert(std::strcmp(inventoryPath,"/templates/b.bin")==0 && openHandles==0);

    assert(commonAppFileInventoryNext("/templates",nullptr,matchNestedDirectory,nullptr,inventoryPath,
                                      sizeof(inventoryPath),inventoryFound,
                                      inventoryDirectory,inventorySize));
    assert(inventoryFound && inventoryDirectory && inventorySize==0);
    assert(std::strcmp(inventoryPath,"/templates/nested")==0 && openHandles==0);

    assert(commonAppFileInventoryNext("/templates/nested",nullptr,matchAllMetadata,nullptr,inventoryPath,
                                      sizeof(inventoryPath),inventoryFound,
                                      inventoryDirectory,inventorySize));
    assert(!inventoryFound && !inventoryDirectory && inventorySize==0 && openHandles==0);
    assert(!commonAppFileInventoryNext("/missing",nullptr,matchAllMetadata,nullptr,inventoryPath,
                                       sizeof(inventoryPath),inventoryFound,
                                       inventoryDirectory,inventorySize));
    assert(!inventoryFound && inventoryPath[0]=='\0' &&
           !inventoryDirectory && inventorySize==0 && openHandles==0);

    // Inventory continuation is deterministic even when LittleFS returns
    // directory entries in reverse order.
    LittleFS.files["/templates/c.bin"]=31;
    LittleFS.files["/templates/z.bin"]=41;
    LittleFS.reverseDirectoryOrder=true;
    const char* expectedPaths[] = {
        "/templates/a.json", "/templates/b.bin", "/templates/c.bin",
        "/templates/nested", "/templates/z.bin"
    };
    char cursor[64] = {};
    for (const char* expected : expectedPaths) {
        assert(commonAppFileInventoryNext("/templates",
                                          cursor[0] == '\0' ? nullptr : cursor,
                                          matchAllMetadata, nullptr,
                                          inventoryPath, sizeof(inventoryPath),
                                          inventoryFound, inventoryDirectory,
                                          inventorySize));
        assert(inventoryFound && std::strcmp(inventoryPath, expected)==0);
        if (std::strcmp(expected, "/templates/nested")==0) {
            assert(inventoryDirectory && inventorySize==0);
        } else {
            assert(!inventoryDirectory && inventorySize>0);
        }
        std::strcpy(cursor, inventoryPath);
        assert(openHandles==0);
    }
    assert(commonAppFileInventoryNext("/templates",cursor,matchAllMetadata,nullptr,
                                      inventoryPath,sizeof(inventoryPath),
                                      inventoryFound,inventoryDirectory,inventorySize));
    assert(!inventoryFound && inventoryPath[0]=='\0' && openHandles==0);

    // The continuation cursor may be reused as the output buffer.
    char inPlacePath[64] = {};
    for (const char* expected : expectedPaths) {
        assert(commonAppFileInventoryNext("/templates",
                                          inPlacePath[0] == '\0' ? nullptr : inPlacePath,
                                          matchAllMetadata, nullptr,
                                          inPlacePath, sizeof(inPlacePath),
                                          inventoryFound, inventoryDirectory,
                                          inventorySize));
        assert(inventoryFound && std::strcmp(inPlacePath, expected)==0);
    }
    assert(commonAppFileInventoryNext("/templates",inPlacePath,matchAllMetadata,nullptr,
                                      inPlacePath,sizeof(inPlacePath),inventoryFound,
                                      inventoryDirectory,inventorySize));
    assert(!inventoryFound && inPlacePath[0]=='\0' && openHandles==0);
    std::strcpy(inPlacePath, "/templates/a.json");
    LittleFS.failOpen=true;
    assert(!commonAppFileInventoryNext("/templates",inPlacePath,matchAllMetadata,nullptr,
                                       inPlacePath,sizeof(inPlacePath),inventoryFound,
                                       inventoryDirectory,inventorySize));
    assert(inPlacePath[0]=='\0' && !inventoryFound && openHandles==0);
    LittleFS.failOpen=false;

    assert(!commonAppFileInventoryNext("/templates","/elsewhere/file",
                                       matchAllMetadata,nullptr,inventoryPath,
                                       sizeof(inventoryPath),inventoryFound,
                                       inventoryDirectory,inventorySize));
    assert(!commonAppFileInventoryNext("/templates/",nullptr,matchAllMetadata,nullptr,
                                       inventoryPath,sizeof(inventoryPath),
                                       inventoryFound,inventoryDirectory,inventorySize));
    assert(!commonAppFileInventoryNext("/templates//",nullptr,matchAllMetadata,nullptr,
                                       inventoryPath,sizeof(inventoryPath),
                                       inventoryFound,inventoryDirectory,inventorySize));
    // A read failure after a candidate was found must invalidate the scan.
    failAfterEntries=1;
    assert(!commonAppFileInventoryNext("/templates",nullptr,matchAllMetadata,nullptr,
                                       inventoryPath,sizeof(inventoryPath),
                                       inventoryFound,inventoryDirectory,inventorySize));
    assert(!inventoryFound && inventoryPath[0]=='\0' && openHandles==0);
    failAfterEntries=-1;
    LittleFS.reverseDirectoryOrder=false;

    // The lower-level lookup also exposes file size to the predicate.
    struct SizeContext{size_t size;};
    auto matchSized=[](const char* path,bool isDir,size_t size,void* p)->bool{
        if(isDir)return false;
        auto* ctx=static_cast<SizeContext*>(p);
        if(std::strstr(path,"b.bin")){ctx->size=size;return true;}
        return false;
    };
    SizeContext sizeContext={0};
    assert(commonAppFileFindDirectoryEntryWithMetadata("/templates",matchSized,&sizeContext,found,sizeof(found),matched));
    assert(matched && sizeContext.size==23);
    assert(openHandles==0);

    assert(!commonAppFileFindDirectoryEntry("/templates",nullptr,nullptr,found,sizeof(found),matched));
    assert(!matched && openHandles==0);
    assert(commonAppFileFindDirectoryEntry("/templates",matchAll,nullptr,found,8,matched)==false);
    assert(!matched && openHandles==0);
    assert(!commonAppFilePathValid("/templates/../bad"));
    assert(!commonAppFilePathValid("/") && commonAppFileDirectoryPathValid("/"));
    char longPath[66] = "/";
    std::memset(longPath + 1, 'x', 64);
    longPath[65] = '\0';
    assert(!commonAppFileDirectoryPathValid(longPath));
    assert(!commonAppFileInventoryNext("/templates",nullptr,matchSecondFile,nullptr,found,8,
                                       inventoryFound,inventoryDirectory,inventorySize));
    assert(!inventoryFound && !inventoryDirectory && inventorySize==0 && found[0]==0);
    LittleFS.used=5000;
    assert(!commonAppFileCapacity(capacity));
    assert(capacity.totalBytes==0 && capacity.usedBytes==0 && capacity.freeBytes==0);
    LittleFS.used=1024;
    LittleFS.total=0;
    assert(!commonAppFileCapacity(capacity));
    assert(capacity.totalBytes==0 && capacity.usedBytes==0 && capacity.freeBytes==0);
    LittleFS.total=4096;

    LittleFS.failOpen=true;
    assert(!commonAppFileFindDirectoryEntry("/templates",matchAll,nullptr,found,sizeof(found),matched));
    assert(openHandles==0);
    LittleFS.failOpen=false;
    failRead=true;
    assert(!commonAppFileFindDirectoryEntry("/templates",matchAll,nullptr,found,sizeof(found),matched));
    assert(openHandles==0);
    failRead=false;
    assert(!commonAppFileRemoveFile("/templates/nested"));
    assert(commonAppFileRemoveFile("/templates/a.json"));
    assert(!commonAppFileRemoveFile("/templates/a.json"));
    LittleFS.files["/templates/c.tmp"]=7;
    failRemove=true;
    assert(!commonAppFileRemoveFile("/templates/c.tmp"));
    failRemove=false;
    assert(LittleFS.files.count("/templates/c.tmp")==1);
    assert(openHandles==0);
    return 0;
}
