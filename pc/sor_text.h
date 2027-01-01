// MSG1 overrides, included once by sor_hle.cpp. UTF-8 lines like msg1_dump.py.
#pragma once
#include <charconv>
#include <set>
#include <sstream>
#include <string_view>
#include <stdexcept>

std::string sorCartellaGioco();
// Avoid windows.h (the runtime also uses raylib).
extern "C" __declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned, unsigned long, const char *, int, wchar_t *, int);
extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(unsigned, unsigned long, const wchar_t *, int, char *, int, const char *, int *);

namespace sorText {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;
using Rec = const uint8_t *;
static fs::path folder;
static bool dump;
static std::set<std::string> files;
static std::map<std::string, std::string> reported;
static PS2Runtime::RecompiledFunction original;

static void report(const char *id, const std::string &status)
{
    auto &last = reported[id];
    if (last == status) return; // identical blocks are repeated in the archives
    last = status;
    std::fprintf(stderr, "[sor] text mod: %s %s\n", id, status.c_str());
}

static unsigned word(Rec p) { return p[0] | (p[1] << 8); }
static std::string glyph(Rec p, bool sjis)
{
    wchar_t w[2] = {static_cast<wchar_t>(word(p)), 0};
    int count = 1;
    if (sjis && p[5] == 0)
        count = MultiByteToWideChar(932, 8, reinterpret_cast<const char *>(p), 2, w, 2);
    char utf[8];
    int n = WideCharToMultiByte(65001, 0x80, w, count, utf, sizeof utf, nullptr, nullptr);
    if (!n) throw std::runtime_error("invalid character in MSG1");
    return std::string(utf, n);
}

static std::string control(Rec p, Rec end)
{
    static const std::map<int, std::string> labels = {
        {4,"PAGE"},{5,"WAIT"},{11,"CHOICE_START"},{13,"CHOICE_END"},{14,"POS"},
        {17,"COLOR"},{18,"SCALE"},{36,"IF_RANGE"},{37,"ENDIF_RANGE"},{44,"VOICE"},
        {45,"JUMP"},{50,"BTN"},{59,"CHOICE"},{60,"CHOICE_ALT"},{64,"CHOICE_ITEM_END"}};
    if (*p == 3) return "\\n";
    char hex[4];
    std::snprintf(hex, sizeof hex, "{%02X", unsigned(*p));
    auto it = labels.find(*p);
    std::string s = it == labels.end() ? hex : "[" + it->second;
    for (Rec a = p + 6; a < end; a += 6)
        s += (a == p + 6 ? ":" : ",") + std::to_string(word(a + 2));
    return s + (it == labels.end() ? "}" : "]");
}

struct Token { std::string text; Rec first, end; };
struct Message {
    Rec first, end;
    std::string text;
    std::vector<Token> controls;
};
struct Block {
    std::vector<Message> messages;
    // Use this atlas's actual type-2 character -> (code, advance) records. This also
    // handles alternate grids, dynamic slots and the two meanings of code 82.
    std::map<std::string, Rec> alphabet;
    Block(Rec data, uint32_t size)
    {
        uint32_t lengths[2];
        std::memcpy(lengths, data + 4, 8);
        if (size < 70 || lengths[0] != 64 || lengths[1] != size || (size-64)%6 ||
            (word(data+12) != 256 && word(data+12) != 257))
            throw std::runtime_error("invalid MSG1 header");
        Rec end = data + size, p = data + 64;
        Message m{p, nullptr, {}, {}};
        while (p < end) {
            Rec start = p;
            p += 6;
            if (start[5] == 4 && !start[1]) {
                while (p < end && p[5] == 4 && *p == *start && p[1]) p += 6;
                if (*start == 1) {
                    if (p != start + 6) throw std::runtime_error("invalid terminator");
                    m.end = start;
                    messages.push_back(std::move(m));
                    m = Message{p, nullptr, {}, {}};
                } else {
                    m.controls.push_back({control(start, p), start, p});
                    m.text += m.controls.back().text;
                }
            } else if (start[5] == 0 || start[5] == 2) {
                auto ch = glyph(start, data[12] == 1);
                m.text += ch;
                if (start[5] == 2) alphabet.emplace(ch, start);
                else m.controls.push_back({ch, start, p}); // preserve full-width records verbatim
            } else throw std::runtime_error("unknown record");
        }
        if (m.first != end) throw std::runtime_error("missing terminator");
    }

    void save(const fs::path &path) const
    {
        fs::create_directories(path.parent_path());
        std::ofstream out(path, std::ios::binary);
        out << "# MSG1 UTF-8 | Keep control tags unchanged.\n";
        for (size_t i = 0; i < messages.size(); ++i) {
            if (messages[i].text.empty()) continue;
            char number[24];
            std::snprintf(number, sizeof number, "%04zu: ", i);
            out << number << messages[i].text << '\n';
        }
        out.close();
        if (!out) throw std::runtime_error("cannot write dump");
    }

    // Only the words are editable. A translation must never inject jumps or
    // change the game's argument counts. Copy each original command as a unit.
    std::string encode(const Message &m, std::string_view s, Bytes &out) const
    {
        size_t k = 0;
        while (!s.empty()) {
            if (k < m.controls.size() && s.starts_with(m.controls[k].text)) {
                const auto &t = m.controls[k++];
                out.insert(out.end(), t.first, t.end);
                s.remove_prefix(t.text.size());
                continue;
            }
            size_t len = 1;
            while (len < s.size() && (s[len] & 0xc0) == 0x80) ++len;
            auto it = alphabet.find(std::string(s.substr(0, len)));
            if (it == alphabet.end()) {
                std::string reason = "missing glyph (UTF-8";
                for (unsigned char byte : s.substr(0, std::min(len, size_t(4)))) {
                    char hex[4];
                    std::snprintf(hex, sizeof hex, " %02X", unsigned(byte));
                    reason += hex;
                }
                return reason + ") or modified control";
            }
            out.insert(out.end(), it->second, it->second + 6);
            s.remove_prefix(len);
        }
        return k == m.controls.size() ? "" : "modified control";
    }

    std::string apply(const fs::path &path, uint8_t *data, uint32_t capacity) const
    {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        const auto size = std::streamoff(f.tellg());
        if (size <= 0 || size > 4194304) throw std::runtime_error("missing, empty or oversized file");
        std::string text(size, '\0');
        if (!f.seekg(0).read(text.data(), size)) throw std::runtime_error("read failed");
        if (text.starts_with("\xef\xbb\xbf")) text.erase(0, 3);
        std::istringstream input(text);
        std::map<size_t, std::string> lines;
        for (std::string line; std::getline(input, line); ) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            size_t id = 0;
            auto [ptr, err] = std::from_chars(line.data(), line.data()+line.size(), id);
            if (err != std::errc{} || id >= messages.size() || !std::string_view(line).substr(ptr-line.data()).starts_with(": ") ||
                !lines.emplace(id, line.substr(ptr-line.data()+2)).second)
                throw std::runtime_error("invalid or duplicate message number");
        }
        if (lines.empty()) throw std::runtime_error("no messages");
        Bytes result(data, data + 64);
        std::string skipped;
        unsigned changed = 0;
        for (size_t i = 0; i < messages.size(); ++i) {
            const auto &m = messages[i];
            auto it = lines.find(i);
            bool keep = it == lines.end() || it->second == m.text;
            if (!keep) {
                size_t before = result.size();
                auto reason = encode(m, it->second, result);
                if (!reason.empty()) {
                    result.resize(before);
                    keep = true;
                    if (skipped.size() < 256) skipped += " #" + std::to_string(i) + ": " + reason;
                } else ++changed;
            }
            result.insert(result.end(), keep ? m.first : m.end, m.end + 6);
            if (result.size() > capacity) throw std::runtime_error("exceeds original block capacity");
        }
        if (!skipped.empty()) skipped = " (original kept:" + skipped + ")";
        std::string status = (!changed && !skipped.empty() ? "refused" : "loaded") + skipped;
        // CPK0 writes to its caller's memory. Never extend that allocation or
        // change its end register. MSG1 has its own logical length at +8.
        uint32_t used = static_cast<uint32_t>(result.size());
        std::memcpy(result.data()+8, &used, 4);
        std::memcpy(data, result.data(), used);
        std::memset(data+used, 0, capacity-used);
        return status;
    }
};

static void decode(uint8_t *mem, R5900Context *ctx, PS2Runtime *rt)
{
    // classRESOURCE::resource_set (both discs): 13b5d8 writes at s0+s7,
    // 13b5e8 adds the decoded length to s7. Only at CPK_close_partial_decode
    // (jal 13b6d0) is the WHOLE resource ready, before the game consumes it.
    const uint32_t dest = GPR_U32(ctx, 16), n = GPR_U32(ctx, 23);
    original(mem, ctx, rt);
    if (dest >= 0x2000000u || n < 64 || n > 0x2000000u - dest) return;
    auto p = mem + dest;
    if (std::memcmp(p, "MSG1", 4)) return;
    uint64_t hash = 14695981039346656037ULL;
    for (uint32_t i = 0; i < n; ++i) hash = (hash ^ p[i]) * 1099511628211ULL;
    char id[17];
    std::snprintf(id, sizeof id, "%016llx", static_cast<unsigned long long>(hash));
    try {
        const char *mods = std::getenv("SORGS_MODS");
        bool replace = files.count(id) && (!mods || *mods != '0');
        if (!dump && !replace) return;
        Block block(p, n);
        std::string file = std::string(id) + ".txt";
        if (dump) block.save(folder / "_dump" / file);
        if (replace) report(id, block.apply(folder / file, p, n));
    } catch (const std::exception &e) {
        report(id, std::string("refused (") + e.what() + ")");
    }
}

static void install(PS2Runtime &rt, uint32_t address)
{
    const char *flag = std::getenv("SOR_TEXT_DUMP");
    dump = flag && !std::strcmp(flag, "1");
    auto game = sorCartellaGioco();
    folder = fs::path(std::u8string(game.begin(), game.end())) / "mods" / "text";
    files.clear();
    reported.clear();
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        auto name = it->path().filename().u8string();
        if (name.size() == 20 && name.ends_with(u8".txt") && name.find_first_not_of(u8"0123456789abcdef") == 16 && it->is_regular_file(ec))
            files.emplace(name.begin(), name.begin()+16);
    }
    if (!dump && files.empty()) return;
    original = rt.lookupFunction(address);
    if (original) rt.registerFunction(address, decode);
}
}
