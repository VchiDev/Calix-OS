#ifndef CALIX_VFS_HPP
#define CALIX_VFS_HPP

#include "calix/types.h"

namespace calix::vfs {
enum class NodeType : calix_u8 { Regular = 1, Directory = 2 };
enum OpenMode : calix_u8 { ReadOnly = 1, WriteOnly = 2, ReadWrite = 3, Create = 4 };

struct File {
    calix_u16 node;
    calix_u8 mode;
    calix_u8 open;
    calix_u32 offset;
};
struct NodeInfo {
    NodeType type;
    calix_u32 size;
    calix_u32 capacity;
};
using DirectoryEntry = bool (*)(const char* name, NodeType type, calix_u32 size, void* context);

// VFS API shared by all Calix/CLIX distributions.
bool initialize();
bool mkdir(const char* path);
bool create(const char* path, calix_u32 capacity = 4096);
bool open(const char* path, OpenMode mode, File* file);
calix_u32 read(File* file, void* destination, calix_u32 bytes);
calix_u32 write(File* file, const void* source, calix_u32 bytes);
bool seek(File* file, calix_u32 offset);
void close(File* file);
bool stat(const char* path, NodeInfo* info);
bool list(const char* path, DirectoryEntry callback, void* context);
bool exists(const char* path);
}

#endif
