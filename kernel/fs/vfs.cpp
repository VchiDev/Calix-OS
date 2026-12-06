#include "calix/vfs.hpp"
#include "calix/log.hpp"

namespace calix::vfs {
namespace {
static constexpr calix_u32 MaxNodes = 128;
static constexpr calix_u32 StorageBytes = 512U * 1024U;
static constexpr calix_u32 NameBytes = 48;
static constexpr calix_u32 MaxPathBytes = 192;
static constexpr calix_i16 NoNode = -1;

struct Node {
    bool used;
    NodeType type;
    char name[NameBytes];
    calix_i16 parent;
    calix_i16 first_child;
    calix_i16 next_sibling;
    calix_u32 data_offset;
    calix_u32 size;
    calix_u32 capacity;
};
static Node g_nodes[MaxNodes];
static calix_u8 g_storage[StorageBytes];
static calix_u32 g_storage_used = 0;
static bool g_ready = false;

static calix_u32 string_length(const char* text) {
    calix_u32 n = 0;
    if (text) while (text[n]) ++n;
    return n;
}
static bool copy_name(char* destination, const char* source, calix_u32 length) {
    if (!destination || !source || !length || length >= NameBytes) return false;
    for (calix_u32 i = 0; i < length; ++i) destination[i] = source[i];
    destination[length] = 0;
    return true;
}
static calix_i16 find_child(calix_i16 parent, const char* name, calix_u32 length) {
    if (parent < 0 || parent >= (calix_i16)MaxNodes) return NoNode;
    calix_i16 child = g_nodes[parent].first_child;
    while (child != NoNode) {
        Node& n = g_nodes[child];
        calix_u32 nlen = string_length(n.name);
        if (nlen == length) {
            bool same = true;
            for (calix_u32 i = 0; i < length; ++i) if (n.name[i] != name[i]) { same = false; break; }
            if (same) return child;
        }
        child = n.next_sibling;
    }
    return NoNode;
}
static calix_i16 allocate_node() {
    for (calix_u32 i = 1; i < MaxNodes; ++i) {
        if (!g_nodes[i].used) {
            g_nodes[i] = {};
            g_nodes[i].used = true;
            g_nodes[i].parent = NoNode;
            g_nodes[i].first_child = NoNode;
            g_nodes[i].next_sibling = NoNode;
            return (calix_i16)i;
        }
    }
    return NoNode;
}
static calix_i16 create_child(calix_i16 parent, const char* name, calix_u32 length,
                              NodeType type, calix_u32 capacity) {
    if (parent < 0 || parent >= (calix_i16)MaxNodes || g_nodes[parent].type != NodeType::Directory)
        return NoNode;
    if (!length || length >= NameBytes || find_child(parent, name, length) != NoNode)
        return NoNode;
    if (type == NodeType::Regular && (capacity > StorageBytes - g_storage_used)) return NoNode;
    calix_i16 index = allocate_node();
    if (index == NoNode) return NoNode;
    Node& node = g_nodes[index];
    if (!copy_name(node.name, name, length)) { node.used = false; return NoNode; }
    node.type = type;
    node.parent = parent;
    if (type == NodeType::Regular) {
        node.data_offset = g_storage_used;
        node.capacity = capacity;
        node.size = 0;
        g_storage_used += capacity;
    }
    node.next_sibling = g_nodes[parent].first_child;
    g_nodes[parent].first_child = index;
    return index;
}
static calix_i16 resolve(const char* path) {
    if (!g_ready || !path || path[0] != '/') return NoNode;
    if (string_length(path) >= MaxPathBytes) return NoNode;
    calix_u32 position = 0;
    calix_i16 current = 0;
    for (;;) {
        while (path[position] == '/') ++position;
        if (!path[position]) return current;
        calix_u32 start = position;
        while (path[position] && path[position] != '/') ++position;
        calix_u32 length = position - start;
        if (!length || length >= NameBytes) return NoNode;
        char name[NameBytes];
        for (calix_u32 i = 0; i < length; ++i) name[i] = path[start + i];
        name[length] = 0;
        if (length == 1 && name[0] == '.') continue;
        if (length == 2 && name[0] == '.' && name[1] == '.') {
            current = g_nodes[current].parent == NoNode ? 0 : g_nodes[current].parent;
            continue;
        }
        current = find_child(current, name, length);
        if (current == NoNode) return NoNode;
        if (path[position] == '/' && g_nodes[current].type != NodeType::Directory) return NoNode;
    }
}
static bool split_parent(const char* path, calix_i16& parent, char* leaf, calix_u32& leaf_len) {
    if (!path || path[0] != '/') return false;
    calix_u32 length = string_length(path);
    if (!length || length >= MaxPathBytes) return false;
    calix_u32 end = length;
    while (end > 1 && path[end - 1] == '/') --end;
    calix_u32 slash = end;
    while (slash > 0 && path[slash - 1] != '/') --slash;
    if (slash >= end) return false;
    leaf_len = end - slash;
    if (!leaf_len || leaf_len >= NameBytes) return false;
    for (calix_u32 i = 0; i < leaf_len; ++i) leaf[i] = path[slash + i];
    leaf[leaf_len] = 0;
    if (slash <= 1) parent = 0;
    else {
        char parent_path[MaxPathBytes];
        calix_u32 copy_len = slash - 1;
        for (calix_u32 i = 0; i < copy_len; ++i) parent_path[i] = path[i];
        parent_path[copy_len] = 0;
        parent = resolve(parent_path);
    }
    return parent != NoNode && g_nodes[parent].type == NodeType::Directory;
}
static bool write_path(const char* path, const char* text) {
    File f{};
    if (!open(path, WriteOnly, &f)) return false;
    calix_u32 n = string_length(text);
    bool ok = write(&f, text, n) == n;
    close(&f);
    return ok;
}
}

bool initialize() {
    for (calix_u32 i = 0; i < MaxNodes; ++i) g_nodes[i] = {};
    g_storage_used = 0;
    g_nodes[0].used = true;
    g_nodes[0].type = NodeType::Directory;
    g_nodes[0].name[0] = '/'; g_nodes[0].name[1] = 0;
    g_nodes[0].parent = NoNode;
    g_nodes[0].first_child = NoNode;
    g_nodes[0].next_sibling = NoNode;
    g_ready = true;

    if (!mkdir("/dev") || !mkdir("/etc") || !mkdir("/home") ||
        !mkdir("/tmp") || !mkdir("/var") || !mkdir("/system") ||
        !mkdir("/usr") || !mkdir("/usr/bin") || !mkdir("/usr/share")) {
        g_ready = false;
        return false;
    }
    if (!create("/etc/os-release", 1024) ||
        !create("/etc/motd", 1024) ||
        !create("/home/README", 2048) ||
        !create("/system/desktop.conf", 1024)) {
        g_ready = false;
        return false;
    }
    if (!write_path("/etc/os-release",
                    "NAME=Calix\nID=calix\nPRETTY_NAME=Calix Kernel Development System\nVERSION=0.5.0-dev\n") ||
        !write_path("/etc/motd", "Welcome to Calix 0.5.0-dev. The root filesystem is memory-backed.\n") ||
        !write_path("/home/README", "This is the root user's home directory.\n") ||
        !write_path("/system/desktop.conf", "graphics=console\nautoload_graphics=false\noptional_graphics=multitask\nwindow_style=rounded-glass\ntheme=midnight-blue\n")) {
        g_ready = false;
        return false;
    }
    log::line("[vfs] mounted RAMFS as root filesystem");
    log::decimal("[vfs] node table capacity: ", MaxNodes);
    return true;
}

bool mkdir(const char* path) {
    if (!g_ready) return false;
    if (resolve(path) != NoNode) return false;
    calix_i16 parent; char leaf[NameBytes]; calix_u32 leaf_len;
    if (!split_parent(path, parent, leaf, leaf_len)) return false;
    if ((leaf_len == 1 && leaf[0] == '.') || (leaf_len == 2 && leaf[0] == '.' && leaf[1] == '.')) return false;
    return create_child(parent, leaf, leaf_len, NodeType::Directory, 0) != NoNode;
}

bool create(const char* path, calix_u32 capacity) {
    if (!g_ready || resolve(path) != NoNode || capacity > StorageBytes) return false;
    calix_i16 parent; char leaf[NameBytes]; calix_u32 leaf_len;
    if (!split_parent(path, parent, leaf, leaf_len)) return false;
    if ((leaf_len == 1 && leaf[0] == '.') || (leaf_len == 2 && leaf[0] == '.' && leaf[1] == '.')) return false;
    return create_child(parent, leaf, leaf_len, NodeType::Regular, capacity) != NoNode;
}

bool open(const char* path, OpenMode mode, File* file) {
    if (!file || !g_ready) return false;
    calix_i16 node = resolve(path);
    if (node == NoNode && mode == Create) {
        if (!create(path, 4096)) return false;
        node = resolve(path);
    }
    if (node == NoNode || g_nodes[node].type != NodeType::Regular) return false;
    if (mode == WriteOnly || mode == ReadWrite || mode == Create || mode == ReadOnly) {
        file->node = (calix_u16)node;
        file->mode = (calix_u8)mode;
        file->offset = 0;
        file->open = 1;
        if (mode == Create) file->mode = WriteOnly;
        return true;
    }
    return false;
}

calix_u32 read(File* file, void* destination, calix_u32 bytes) {
    if (!file || !file->open || !destination || !(file->mode & ReadOnly) || file->node >= MaxNodes)
        return 0;
    Node& node = g_nodes[file->node];
    if (!node.used || node.type != NodeType::Regular || file->offset >= node.size) return 0;
    calix_u32 available = node.size - file->offset;
    calix_u32 count = bytes < available ? bytes : available;
    calix_u8* out = (calix_u8*)destination;
    for (calix_u32 i = 0; i < count; ++i) out[i] = g_storage[node.data_offset + file->offset + i];
    file->offset += count;
    return count;
}

calix_u32 write(File* file, const void* source, calix_u32 bytes) {
    if (!file || !file->open || !source || !(file->mode & WriteOnly) || file->node >= MaxNodes)
        return 0;
    Node& node = g_nodes[file->node];
    if (!node.used || node.type != NodeType::Regular || file->offset >= node.capacity) return 0;
    calix_u32 available = node.capacity - file->offset;
    calix_u32 count = bytes < available ? bytes : available;
    const calix_u8* in = (const calix_u8*)source;
    for (calix_u32 i = 0; i < count; ++i) g_storage[node.data_offset + file->offset + i] = in[i];
    file->offset += count;
    if (file->offset > node.size) node.size = file->offset;
    return count;
}

bool seek(File* file, calix_u32 offset) {
    if (!file || !file->open || file->node >= MaxNodes) return false;
    Node& node = g_nodes[file->node];
    if (!node.used || offset > node.capacity) return false;
    file->offset = offset;
    return true;
}

void close(File* file) { if (file) { file->open = 0; file->node = 0; file->offset = 0; } }

bool stat(const char* path, NodeInfo* info) {
    if (!info) return false;
    calix_i16 index = resolve(path);
    if (index == NoNode) return false;
    Node& node = g_nodes[index];
    info->type = node.type; info->size = node.size; info->capacity = node.capacity;
    return true;
}

bool list(const char* path, DirectoryEntry callback, void* context) {
    if (!callback) return false;
    calix_i16 index = resolve(path);
    if (index == NoNode || g_nodes[index].type != NodeType::Directory) return false;
    calix_i16 child = g_nodes[index].first_child;
    while (child != NoNode) {
        Node& node = g_nodes[child];
        if (!callback(node.name, node.type, node.size, context)) return false;
        child = node.next_sibling;
    }
    return true;
}

bool exists(const char* path) { return resolve(path) != NoNode; }
}
