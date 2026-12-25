// Country-Box launcher: the files of a player's copy, by their manifest path ("exefs/main", "romfs/..."). A copy is a
// folder with exefs/ and romfs/, or the player's own packages (XCI or NSP, and the update's), read where they are with
// the player's own key file.
//
// A game added from packages gets a small folder of its own in the library (packages/<game>): exefs/ with the program
// files, which building and starting the game need as files, romfs/packages.txt with the packages' paths for the game
// (core/runtime/rom_files.h), and romfs/files.tsv with the list of files for the build (core/tools/romfs_index.py).
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct PackagePaths {
    std::string game, update, keys;   // absolute; update may be empty
    bool empty() const { return game.empty(); }
};

class GameFiles {
public:
    virtual ~GameFiles() = default;
    virtual bool size(const std::string &path, uint64_t &bytes) const = 0;
    // SHA-256 as sha256_file gives it: 0 on success, -1 when the file cannot be read or it was cancelled.
    virtual int hash(const std::string &path, char hex[65], volatile int64_t *progress, volatile int *cancel) const = 0;
    virtual bool read(const std::string &path, std::string &bytes) const = 0;   // a whole small file
    // Every file of a top folder ("exefs", "romfs"), as manifest paths with their sizes.
    virtual std::vector<std::pair<std::string, uint64_t>> list(const std::string &top) const = 0;
};

std::unique_ptr<GameFiles> open_folder(const std::string &root);
// null with a sentence for the player in why.
std::unique_ptr<GameFiles> open_packages(const PackagePaths &paths, uint64_t application, std::string &why);

bool is_package_file(const std::filesystem::path &p);   // by its name: .nsp or .xci
// The games in the packages of path (one file, whose update may lie beside it, or a folder and the folders in it):
// the game's package alone and with each update found. Empty with a sentence for the player in why.
std::vector<PackagePaths> find_packages(const std::string &path, uint64_t application, std::string &why);

// The packages that the library folder root reads, empty for an extracted copy.
PackagePaths library_packages(const std::string &root);
// Those of them that are not there now, else "".
std::string missing_package(const PackagePaths &paths);
// Makes the library folder root for a game read from paths; an existing one is replaced as a whole.
bool write_library_folder(const std::string &root, const PackagePaths &paths, const GameFiles &files, std::string *err);
