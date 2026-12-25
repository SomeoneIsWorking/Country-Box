// Country-Box launcher: extracted copies and packages behind one interface (packages.h).
#include "packages.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "sha256.h"
#include "switch_package.h"

namespace fs = std::filesystem;

// ---- an extracted copy

namespace {
class FolderFiles : public GameFiles {
public:
    explicit FolderFiles(fs::path root) : root_(std::move(root)) {}

    bool size(const std::string &path, uint64_t &bytes) const override {
        std::error_code ec;
        bytes = fs::file_size(root_ / path, ec);
        return !ec;
    }
    int hash(const std::string &path, char hex[65], volatile int64_t *progress, volatile int *cancel) const override {
        return sha256_file((root_ / path).c_str(), hex, progress, cancel);
    }
    bool read(const std::string &path, std::string &bytes) const override {
        std::ifstream f(root_ / path, std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        return f.good() || f.eof();
    }
    std::vector<std::pair<std::string, uint64_t>> list(const std::string &top) const override {
        std::vector<std::pair<std::string, uint64_t>> found;
        std::error_code ec, e2;
        for (auto it = fs::recursive_directory_iterator(root_ / top, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
            if (it->is_regular_file(e2)) found.push_back({fs::relative(it->path(), root_, e2).generic_string(), it->file_size(e2)});
        return found;
    }

private:
    fs::path root_;
};

// ---- packages

class PackageFiles : public GameFiles {
public:
    explicit PackageFiles(SwitchPackage *p) : p_(p) {}
    ~PackageFiles() override { switch_package_close(p_); }
    PackageFiles(const PackageFiles &) = delete;
    PackageFiles &operator=(const PackageFiles &) = delete;

    bool size(const std::string &path, uint64_t &bytes) const override {
        File f;
        if (!find(path, f)) return false;
        bytes = f.entry.size;
        return true;
    }
    int hash(const std::string &path, char hex[65], volatile int64_t *progress, volatile int *cancel) const override {
        File f;
        Sha256 *s = find(path, f) ? sha256_new() : nullptr;
        if (!s) return -1;
        std::vector<char> buffer(4 << 20);
        bool ok = true;
        for (uint64_t done = 0; ok && done < f.entry.size;) {
            size_t n = (size_t)std::min<uint64_t>(buffer.size(), f.entry.size - done);
            ok = !(cancel && __atomic_load_n(cancel, __ATOMIC_RELAXED)) && read_at(f, buffer.data(), n, done);
            if (!ok) break;
            sha256_update(s, buffer.data(), n);
            done += n;
            if (progress) __atomic_fetch_add(progress, (int64_t)n, __ATOMIC_RELAXED);
        }
        uint8_t digest[32];
        sha256_final(s, digest);
        for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
        return ok ? 0 : -1;
    }
    bool read(const std::string &path, std::string &bytes) const override {
        File f;
        if (!find(path, f)) return false;
        bytes.resize(f.entry.size);
        return read_at(f, bytes.data(), bytes.size(), 0);
    }
    std::vector<std::pair<std::string, uint64_t>> list(const std::string &top) const override {
        std::vector<std::pair<std::string, uint64_t>> found;
        SwitchPackageEntry e;
        if (top == "exefs")
            for (uint32_t i = 0; switch_package_program_file(p_, i, &e); i++) {
                if (name(e).find_first_of("/\\") == std::string::npos) found.push_back({"exefs/" + name(e), e.size});
            }
        else list_folder(SWITCH_PACKAGE_ROOT, "romfs/", found);
        return found;
    }

private:
    struct File {
        SwitchPackageEntry entry{};
        bool program = false;
    };

    static std::string name(const SwitchPackageEntry &e) { return std::string(e.name, e.name_length); }

    bool find(const std::string &path, File &f) const {
        if (path.rfind("romfs/", 0) == 0) return switch_package_find(p_, path.c_str() + 6, &f.entry) && !f.entry.is_folder;
        f.program = true;
        for (uint32_t i = 0; switch_package_program_file(p_, i, &f.entry); i++)
            if ("exefs/" + name(f.entry) == path) return true;
        return false;
    }
    bool read_at(const File &f, void *to, size_t n, uint64_t at) const {
        return f.program ? switch_package_program_read(p_, to, n, f.entry.offset + at) != 0
                         : switch_package_read(p_, to, n, f.entry.offset + at) == (int64_t)n;
    }
    void list_folder(uint32_t id, const std::string &prefix, std::vector<std::pair<std::string, uint64_t>> &found) const {
        SwitchPackageCursor c{};
        SwitchPackageEntry e;
        while (switch_package_list(p_, id, &c, &e)) {
            if (e.is_folder) list_folder(e.id, prefix + name(e) + "/", found);
            else found.push_back({prefix + name(e), e.size});
        }
    }

    SwitchPackage *p_;
};
}   // namespace

std::unique_ptr<GameFiles> open_folder(const std::string &root) { return std::make_unique<FolderFiles>(root); }

std::unique_ptr<GameFiles> open_packages(const PackagePaths &paths, uint64_t application, std::string &why) {
    SwitchPackagePaths p{};
    p.game = paths.game.c_str();
    p.update = paths.update.c_str();
    p.keys = paths.keys.c_str();
    p.application = application;
    char error[512] = "";
    SwitchPackage *package = switch_package_open(&p, error, sizeof error);
    why = error;
    if (!package) return nullptr;
    return std::make_unique<PackageFiles>(package);
}

// ---- finding them

bool is_package_file(const fs::path &p) {
    std::string e = p.extension().string();
    std::transform(e.begin(), e.end(), e.begin(), ::tolower);
    return e == ".nsp" || e == ".xci";
}

// Where a player's prod.keys may be: the --keys file, beside the packages, and where the usual programs keep it.
static std::vector<std::string> key_files(const fs::path &near) {
    std::vector<fs::path> found;
    if (const char *e = getenv("CB_KEYS"); e && *e) found.push_back(e);
    for (fs::path d = near; found.size() < 4; d = d.parent_path()) {
        found.push_back(d / "prod.keys");
        if (d == d.parent_path()) break;
    }
    auto from = [](const char *name) { const char *e = getenv(name); return e && *e ? fs::path(e) : fs::path(); };
    fs::path home = from("HOME"), data = from("XDG_DATA_HOME"), config = from("XDG_CONFIG_HOME");
#ifdef _WIN32
    home = from("USERPROFILE"), data = config = from("APPDATA");
#endif
    if (data.empty()) data = home / ".local/share";
    if (config.empty()) config = home / ".config";
    found.push_back(home / ".switch/prod.keys");
    for (const char *name : {"eden", "citron", "suyu", "sudachi", "torzu", "yuzu"}) found.push_back(data / name / "keys/prod.keys");
    found.push_back(config / "Ryujinx/system/prod.keys");
    std::vector<std::string> there;
    std::error_code ec;
    for (auto &p : found)
        if (fs::is_regular_file(p, ec)) there.push_back(fs::absolute(p, ec).string());
    return there;
}

static void add_packages(const fs::path &dir, std::vector<std::string> &files, std::vector<fs::path> *folders) {
    std::error_code ec, e2;
    for (auto it = fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
        if (it->is_regular_file(e2) && is_package_file(it->path())) files.push_back(it->path().string());
        else if (folders && it->is_directory(e2)) folders->push_back(it->path());
    }
}

std::vector<PackagePaths> find_packages(const std::string &path, uint64_t application, std::string &why) {
    std::error_code ec;
    fs::path at = fs::absolute(path, ec);
    bool one = fs::is_regular_file(at, ec);
    fs::path dir = one ? at.parent_path() : at;
    std::vector<std::string> files;
    std::vector<fs::path> folders;
    add_packages(dir, files, one ? nullptr : &folders);
    for (auto &f : folders) add_packages(f, files, nullptr);
    std::sort(files.begin(), files.end());
    std::vector<std::string> keys = key_files(dir);
    if (keys.empty()) {
        why = "Your key file (prod.keys, dumped from your own console) was not found. Put it beside the package or in the "
              "folder .switch of your home folder.";
        return {};
    }
    std::vector<PackagePaths> found;
    std::string first_problem;
    for (auto &k : keys) {
        for (auto &game : one ? std::vector<std::string>{at.string()} : files) {
            std::string problem;
            if (!open_packages({game, "", k}, application, problem)) {
                if (first_problem.empty()) first_problem = problem;
                continue;
            }
            found.push_back({game, "", k});
            for (auto &update : files)
                if (update != game && open_packages({game, update, k}, application, problem)) found.push_back({game, update, k});
            return found;
        }
    }
    why = first_problem;
    return {};
}

// ---- the library's folder of a game read from packages

static const char kList[] = "romfs/packages.txt";

PackagePaths library_packages(const std::string &root) {
    PackagePaths p;
    std::ifstream f(fs::path(root) / kList);
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        (k == "game" ? p.game : k == "update" ? p.update : k == "keys" ? p.keys : k) = v;
    }
    return p;
}

std::string missing_package(const PackagePaths &p) {
    std::error_code ec;
    for (auto *f : {&p.game, &p.update, &p.keys})
        if (!f->empty() && !fs::is_regular_file(*f, ec)) return *f;
    return "";
}

static bool write_file(const fs::path &p, const std::string &bytes) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(bytes.data(), (std::streamsize)bytes.size());
    return f.flush().good();
}

bool write_library_folder(const std::string &root, const PackagePaths &paths, const GameFiles &files, std::string *err) {
    std::error_code ec;
    fs::path part = root + ".new", old = root + ".old";
    fs::remove_all(part, ec);
    fs::create_directories(part / "exefs", ec);
    fs::create_directories(part / "romfs", ec);
    bool ok = !ec;
    for (auto &[path, size] : files.list("exefs")) {
        std::string bytes;
        ok = ok && files.read(path, bytes) && write_file(part / path, bytes);
    }
    std::ostringstream list;
    for (auto &[path, size] : files.list("romfs")) list << size << '\t' << path.substr(6) << '\n';
    ok = ok && write_file(part / "romfs/files.tsv", list.str()) &&
         write_file(part / kList, "game=" + paths.game + "\nupdate=" + paths.update + "\nkeys=" + paths.keys + "\n");
    if (ok) {
        fs::remove_all(old, ec);
        if (fs::exists(root, ec)) fs::rename(root, old, ec);
        if (!ec) fs::rename(part, root, ec);
        ok = !ec;
        if (!ok && !fs::exists(root)) fs::rename(old, root, ec);
        fs::remove_all(old, ec);
    }
    if (!ok) {
        fs::remove_all(part, ec);
        if (err) *err = "The library folder " + root + " could not be written.";
    }
    return ok;
}
