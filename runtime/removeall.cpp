// PS4: borrar carpetas completas sin unlinkat (la consola no lo tiene). Autor: MXV9
#include <cstdio>
#include <filesystem>
#include <vector>
#include <cerrno>
#include <system_error>
#include <sys/stat.h>
namespace fs = std::filesystem;
static uintmax_t borrar(const fs::path& p, std::error_code& ec)
{
    uintmax_t n = 0;
    struct stat s;
    if (stat(p.c_str(), &s)) { if (errno != ENOENT) ec.assign(errno, std::generic_category()); return 0; }
    if (S_ISDIR(s.st_mode)) {
        std::vector<fs::path> dentro;
        for (fs::directory_iterator it(p, ec), fin; !ec && it != fin; it.increment(ec)) dentro.push_back(it->path());
        for (const auto& x : dentro) { if (ec) return n; n += borrar(x, ec); }
        if (ec) return n;
    }
    if (std::remove(p.c_str()) == 0) return n + 1;
    ec.assign(errno, std::generic_category());
    return n;
}
extern "C" uintmax_t __wrap__ZNSt3__14__fs10filesystem12__remove_allERKNS1_4pathEPNS_10error_codeE(const fs::path& p, std::error_code* out)
{
    std::error_code ec;
    const uintmax_t n = borrar(p, ec);
    if (out) *out = ec; else if (ec) throw fs::filesystem_error("remove_all", p, ec);
    return ec ? static_cast<uintmax_t>(-1) : n;
}
