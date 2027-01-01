#pragma once
// The European disc installed on the PC (START screen > INSTALL, pc/sor_disco.cpp): its three archives IMAGE0/1/2.IMG
// copied as they are, and sor-eu.index, the disc's first 292 sectors (volume descriptors and directories, what
// sor_hle.cpp reads to find the files). The game reads the archives by disc sector: this class turns a disc sector
// into a place in one of the three files. Only the verified layout of SLES-52950 (the installer checks the disc
// before copying). One reader per thread (the EE and the IOP read at the same time).
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace sor
{
class InstalledEU
{
public:
    static constexpr uint32_t kIndexSectors = 292;               // sor-eu.index: the disc's sectors 0..291
    static constexpr uint32_t kEdge[] = {22892, 637451, 1354889, 2285929}; // IMAGE0 from 22892, IMAGE1, IMAGE2, the end
    static constexpr uint32_t kSectors = kEdge[3];               // the last sector the game reads, +1

    bool open(const std::filesystem::path &folder)
    {
        ready = false;
        index = std::ifstream{};
        for (auto &f : files)
            f = std::ifstream{};
        index.open(folder / "sor-eu.index", std::ios::binary | std::ios::ate);
        if (!index || index.tellg() != std::streamoff(kIndexSectors) * 2048)
            return false;
        for (int i = 0; i < 3; i++)
        {
            auto &f = files[i];
            f.open(folder / ("IMAGE" + std::to_string(i) + ".IMG"), std::ios::binary | std::ios::ate);
            if (!f || f.tellg() != std::streamoff(kEdge[i + 1] - kEdge[i]) * 2048)
                return false;
        }
        ready = true;
        return true;
    }

    // Sectors [at, at + count) into out (count * 2048 bytes). False when any of them is not in the installed files
    // (the sectors between the index and IMAGE0 hold the game's other files, read from the folder, not by sector).
    bool read(uint32_t at, uint32_t count, char *out)
    {
        if (!ready || !out || !count)
            return false;
        if (at < kIndexSectors)
        {
            if (count > kIndexSectors - at)
                return false;
            index.clear();
            index.seekg(std::streamoff(at) * 2048);
            return static_cast<bool>(index.read(out, std::streamsize(count) * 2048));
        }
        if (at < kEdge[0] || at >= kEdge[3] || count > kEdge[3] - at)
            return false;
        while (count)
        {
            const int i = at < kEdge[1] ? 0 : at < kEdge[2] ? 1 : 2;
            const uint32_t n = std::min(count, kEdge[i + 1] - at);
            auto &f = files[i];
            f.clear();
            f.seekg(std::streamoff(at - kEdge[i]) * 2048);
            if (!f.read(out, std::streamsize(n) * 2048))
                return false;
            at += n;
            count -= n;
            out += size_t(n) * 2048;
        }
        return true;
    }

private:
    std::ifstream index, files[3];
    bool ready = false;
};
}
