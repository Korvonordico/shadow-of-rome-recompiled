// Included by sor_disco.cpp. Both launchers use this implementation, before any game thread starts.
namespace {
#ifdef SOR_REGION_USA
constexpr int kBuildDisc = 1;
#else
constexpr int kBuildDisc = 0;
#endif
void decision(const std::string &text) {
    std::printf("[sor] install: %s\n", text.c_str()); std::fflush(stdout);
}
struct ImportError { int code; std::string message; };
void requireData(bool ok, const std::string &why, int code = 4) {
    if (!ok) throw ImportError{code, why};
}
void remember(const std::string &key, const std::string &value) {
    writeIni(key.c_str(), &value);
    requireData(readIni(key.c_str()) == value, "CANNOT SAVE SETTINGS - CHECK THE GAME FOLDER");
}
std::string saved(const std::string &key) { return readIni(key.c_str()); }
std::string sourceImage() {
    auto t = std::getenv("SOR_DISC_TEST_ISO");
    return t ? t : readIni("iso");
}
int region(const std::string &tag) { return tag == "USA" ? 1 : 0; }
bool validTag(const std::string &s) { return s == "EU" || s == "USA" || s == "RU"; }
fs::path location(const std::string &tag) { return fs::path(wide(saved("data_" + tag))); }
std::string activeTag() {
    auto tag = readIni("data_active");
    return validTag(tag) && readIni("serial") == kDiscs[region(tag)].serial ? tag : "";
}
struct Hash256 {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    ~Hash256() { if (hash) BCryptDestroyHash(hash); if (alg) BCryptCloseAlgorithmProvider(alg,0); }
    void add(void *buf, ULONG n) {
        if (!hash) requireData(!BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0) &&
            !BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0), "CANNOT START FILE CHECK");
        requireData(!BCryptHashData(hash,static_cast<PUCHAR>(buf),n,0), "FILE CHECK FAILED");
    }
    std::string finish() {
        unsigned char bytes[32];
        requireData(hash && !BCryptFinishHash(hash,bytes,sizeof bytes,0), "FILE CHECK FAILED");
        std::string s; const char *hex = "0123456789abcdef";
        for (auto v : bytes) { s += hex[v >> 4]; s += hex[v & 15]; }
        return s;
    }
};
std::string fingerprint(std::string text) {
    Hash256 h; h.add(text.data(),static_cast<ULONG>(text.size())); return h.finish();
}
struct DataFile { uint64_t offset, size; std::string sha; };
using Inventory = std::map<std::string, DataFile>;
bool allowedName(const std::string &name, int d) {
    const std::string boot = kDiscs[d].boot;
    if (name == boot || name == boot + ".pc" || name == "SYSTEM.CNF" || name == "DUMMY.BIN" || name == "sor.index" ||
        name == "IMAGE0.IMG" || name == "IMAGE1.IMG" || name == "IMAGE2.IMG") return true;
    if (name.rfind("MODULES/",0) != 0) return false;
    auto leaf = name.substr(8);
    return leaf.size() > 4 && leaf.size() < 64 && leaf.substr(0,leaf.size()-4).find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == std::string::npos &&
           (leaf.substr(leaf.size()-4) == ".IRX" || leaf == "IOPRP300.IMG");
}
void checkList(const Inventory &files, int d) {
    for (auto key : {"sor.index","SYSTEM.CNF","MODULES/CMS_IOP.IRX","IMAGE0.IMG","IMAGE1.IMG","IMAGE2.IMG",kDiscs[d].boot})
        requireData(files.count(key),std::string("MISSING FILE: ") + key, 3);
    requireData(files.count(std::string(kDiscs[d].boot)+".pc"),"MISSING GAME FILE",3);
}
struct DiscSource {
    Iso iso;
    Inventory files;
    std::vector<uint8_t> pc;
    std::string tag;
    void open(const std::string &path) {
        int d = -1;
        requireData(!path.empty() && iso.open(path).empty() && iso.files.count("/SYSTEM.CNF") && iso.files.at("/SYSTEM.CNF").second < 65536 && discOf(iso,d).empty() && d >= 0, "CHOOSE YOUR SHADOW OF ROME ISO",3);
        auto error = prepareElf(iso,d,pc);
        requireData(error.empty(),error,3);
        const std::string boot = kDiscs[d].boot;
        auto id = sha1(iso.file("/"+boot));
        tag = d ? "USA" : id == kRussianSha1 ? "RU" : "EU";
        uint64_t prefix = UINT64_MAX, length = fs::file_size(fs::path(wide(path)));
        for (const auto &item : iso.files) {
            auto name = item.first.substr(1);
            uint64_t offset = item.second.first * 2048, size = item.second.second;
            requireData(allowedName(name,d) && size && offset + size <= length,"CHECK YOUR ISO: " + name,3);
            files[name] = {offset,size,{}};
            prefix = std::min(prefix,offset);
        }
        requireData(prefix >= iso.directoryEnd && prefix <= 16777216, "CHECK YOUR ISO INDEX",3);
        files["sor.index"] = {0,prefix,{}};
        files[boot+".pc"] = {UINT64_MAX,pc.size(),{}};
        checkList(files,d);

    }
};
bool linked(const fs::path &path) {
    auto a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT);
}
void publish(const fs::path &tmp, const fs::path &to) {
    requireData(MoveFileExW(tmp.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH),"CLOSE PROGRAMS USING " + to.filename().string());
}
struct Transfer {
    InstallWindows ui;
    uint64_t done = 0, total = 0;
    std::vector<char> buffer = std::vector<char>(4u << 20);
    void begin() {
        if (!std::getenv("SOR_INSTALL_TEST_FOLDER") && !std::getenv("SOR_DISC_TEST_ISO"))
            requireData(ui.showProgress(),"CANNOT SHOW PROGRESS - PLEASE RETRY");
    }
    std::string stream(std::istream &in, uint64_t left, std::ostream *out = nullptr, uint8_t *memory = nullptr) {
        Hash256 h;
        while (left) {
            requireData(!ui.cancelled(),"CANCELLED",2);
            auto n = static_cast<ULONG>(std::min<uint64_t>(left,buffer.size()));
            if (memory) { std::memcpy(buffer.data(),memory,n); memory += n; }
            else if (!in.read(buffer.data(),n)) return {};
            h.add(buffer.data(),n);
            if (out) requireData(bool(out->write(buffer.data(),n)),"CHECK FREE SPACE AND FOLDER PERMISSIONS",10);
            left -= n; done += n; ui.step(done,total);
        }
        return h.finish();
    }
    std::string digest(const fs::path &p, uint64_t size) {
        std::ifstream in(p,std::ios::binary);
        auto sha = stream(in,size);
        requireData(!sha.empty(),"CLOSE PROGRAMS USING " + p.filename().string() + " AND RETRY",9);
        return sha;
    }
    void copy(DiscSource &source, const fs::path &dir, const std::string &name, DataFile &file) {
        auto dest = dir/name, tmp = dir/"sor-copy.part";
        requireData(!linked(tmp) && !linked(dest) && !linked(dir/"MODULES"),"CHOOSE A REGULAR FOLDER");
        if (fs::exists(tmp)) fs::remove(tmp);
        struct Clean { fs::path p; ~Clean(){std::error_code ec; fs::remove(p,ec);} } clean{tmp};
        auto &in = source.iso.f;
        auto &part = source.files.at(name);
        requireData(file.size == part.size,name + " - CHOOSE THE SAME ISO",3);
        in.clear(); if (part.offset != UINT64_MAX) in.seekg(part.offset);
        ui.line(dataText(L"SOR_DATA_COPY",L"Copying your disc...").c_str());
        std::ofstream out(tmp,std::ios::binary);
        auto sha = stream(in,file.size,&out,part.offset == UINT64_MAX ? source.pc.data() : nullptr);
        out.close();
        requireData(bool(out),"CHECK FREE SPACE AND FOLDER PERMISSIONS",10);
        requireData(!sha.empty(),"CANNOT READ ISO - CHECK DISC OR USB DRIVE: " + name,8);
        requireData(file.sha.empty() || sha == file.sha,name + " - CHOOSE THE SAME ISO",3);
        ui.line(dataText(L"SOR_DATA_CHECK",L"Checking the copy...").c_str());
        requireData(digest(tmp,file.size) == sha,"COPY CHECK FAILED: " + name);
        file.sha = sha;
        publish(tmp,dest);
    }
};
std::string manifest(const Inventory &files) {
    std::ostringstream s;
    for (auto &item : files) s << item.first << ' ' << item.second.size << ' ' << item.second.sha << '\n';
    return s.str();
}
Inventory loadList(const fs::path &dir, const std::string &tag) {
    const auto p = dir/"sor.manifest";
    std::error_code ec;
    requireData(dir.is_absolute() && !linked(dir) && !linked(dir/"MODULES") && !linked(p) && fs::file_size(p,ec) < 65536 && !ec, "sor.manifest - REIMPORT FROM YOUR ISO",5);
    std::ifstream input(p,std::ios::binary);
    requireData(bool(input),"CLOSE PROGRAMS USING sor.manifest AND RETRY",9);
    std::string text((std::istreambuf_iterator<char>(input)),{});
    requireData(fingerprint(text) == saved("list_"+tag),"sor.manifest - REIMPORT FROM YOUR ISO",5);
    std::istringstream lines(text); Inventory files;
    std::string name, sha; uint64_t size;
    while (lines >> name >> size >> sha) {
        requireData(allowedName(name,region(tag)) && size && sha.size()==64,"INVALID MANIFEST",5);
        files[name] = {0,size,sha};
    }
    checkList(files,region(tag));
    requireData(manifest(files) == text,"INVALID MANIFEST",5);
    return files;
}
bool correctSize(const fs::path &p, uint64_t size) {
    std::error_code ec;
    return !linked(p) && fs::is_regular_file(p,ec) && fs::file_size(p,ec) == size && !ec;
}
std::string mismatch(const fs::path &dir, const Inventory &files, const std::string &tag) {
    for (const auto &item : files) {
        auto p = dir/item.first;
        if (!correctSize(p,item.second.size)) return item.first;
        std::ifstream in(p,std::ios::binary);
        requireData(bool(in),"CLOSE PROGRAMS USING " + item.first + " AND RETRY",9);
        // Never feed a damaged directory tree to the sector reader, even if its length is unchanged.
        if (item.first == "sor.index") {
            if (item.second.size > 16777216) return item.first;
            std::string index(item.second.size,'\0');
            requireData(bool(in.read(index.data(),index.size())),"CLOSE PROGRAMS USING sor.index AND RETRY",9);
            if (fingerprint(index) != item.second.sha) return item.first;
        }
    }
    return saved("bad_"+tag);
}
bool usableImport(const std::string &tag) {
    try {
        auto dir = location(tag);
        return !dir.empty() && mismatch(dir,loadList(dir,tag),tag).empty();
    } catch (...) { return false; }
}
void importData(const std::string &path) {
    DiscSource source; source.open(path);
    auto tag = source.tag;
    Transfer work;
    const char *test = std::getenv("SOR_INSTALL_TEST_FOLDER");
    auto parent = test ? fs::path(wide(test)) : work.ui.chooseFolder();
    requireData(!parent.empty(),"INSTALLATION CANCELLED",2);
    requireData(parent.is_absolute(),"CHOOSE A DIFFERENT FOLDER",6);
    auto ini = iniPath();
    if (fs::exists(ini)) {
        auto h = CreateFileW(ini.c_str(),GENERIC_READ | DELETE,FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        requireData(h != INVALID_HANDLE_VALUE,"CANNOT SAVE SETTINGS - CHECK THE GAME FOLDER");
        CloseHandle(h);
        requireData(!(GetFileAttributesW(ini.c_str()) & FILE_ATTRIBUTE_READONLY),"CANNOT SAVE SETTINGS - CHECK THE GAME FOLDER");
    }
    // Keep the previous copy (and any unrelated files) intact until the new selection is committed.
    auto base = "Shadow of Rome Data " + tag;
    auto dir = parent/base;
    for (unsigned n=2; fs::exists(dir) || linked(dir); ++n) {
        requireData(n <= 100 && !linked(dir) && (dir == location(tag) || fs::exists(dir/"sor.pending") ||
                    fs::exists(dir/"sor.manifest")),"CHOOSE A DIFFERENT FOLDER",6);
        dir = parent/(base + " (" + std::to_string(n) + ")");
    }
    auto stage = dir; stage += L".partial";
    requireData(!linked(stage) && !linked(stage/"MODULES") && !linked(stage/"sor.manifest") &&
                !linked(stage/"sor.pending"),"CHOOSE A REGULAR FOLDER",6);
    auto mark = stage/"sor.pending";
    if (fs::exists(stage)) {
        std::ifstream marker(mark); std::string id; marker >> id;
        requireData(id == "SOR-v1-"+tag,"CHOOSE ANOTHER FOLDER",6);
        decision("restarting interrupted import " + tag);
        for (const auto &item : source.files) {
            auto p = stage/item.first;
            if (!linked(p) && fs::is_regular_file(p)) fs::remove(p);
        }
        auto tmp = stage/"sor-copy.part";
        if (!linked(tmp) && fs::is_regular_file(tmp)) fs::remove(tmp);
    }
    requireData(fs::space(parent).available >= 4800000000ULL,"CHOOSE A FOLDER WITH 4.8 GB FREE",7);
    if (fs::create_directory(stage)) {
        std::ofstream marker(mark); marker << "SOR-v1-" << tag; marker.close();
        requireData(bool(marker),"CANNOT WRITE IN THIS FOLDER");
    }
    fs::create_directories(stage/"MODULES");
    for (auto &item : source.files) work.total += 2*item.second.size;
    decision("import " + tag); work.begin();
    for (auto &item : source.files) {
        work.copy(source,stage,item.first,item.second);
    }
    auto text = manifest(source.files);
    auto file = stage/"sor.manifest";
    requireData(!linked(file),"CHOOSE A REGULAR FOLDER",6);
    if (fs::exists(file)) fs::remove(file);
    std::ofstream out(file,std::ios::binary); out << text; out.close();
    requireData(bool(out),"CANNOT SAVE THE FILE LIST");
    fs::rename(stage,dir);
    requireData(saveSettings({{"data_"+tag,utf8(dir.wstring())},{"list_"+tag,fingerprint(text)},
        {"bad_"+tag,""},{"serial",kDiscs[region(tag)].serial},{"iso",path},{"data_active",tag}}),
        "CANNOT SAVE SETTINGS - CHECK THE GAME FOLDER");
    std::error_code ec;
    fs::remove(dir/"sor.pending",ec);
    decision("import verified " + tag);
}
void checkData(const std::string &tag, bool full, const std::string &repairIso) {
    requireData(validTag(tag),"IMPORT YOUR ISO FIRST",1);
    auto dir = location(tag);
    auto files = loadList(dir,tag);
    auto bad = mismatch(dir,files,tag);
    if (!full && bad.empty()) { decision("fast check ok " + tag); return; }
    if (!bad.empty()) decision("mismatch " + bad);
    decision("full check " + tag);
    Transfer work;
    for (auto &item : files) work.total += item.second.size;
    work.begin(); work.ui.line(dataText(L"SOR_DATA_CHECK",L"Checking your game files...").c_str());
    std::vector<std::string> repair;
    for (auto &item : files) {
        auto file = dir/item.first;
        if (!correctSize(file,item.second.size) || work.digest(file,item.second.size) != item.second.sha) {
            if (repair.empty()) remember("bad_"+tag,item.first);
            repair.push_back(item.first);
        }
    }
    if (!repair.empty()) {
        decision("repair needed " + repair.front());
        auto path = repairIso.empty() ? sourceImage() : repairIso;
        DiscSource source;
        try { source.open(path); }
        catch (...) { throw ImportError{3,repair.front()+" - SELECT YOUR ORIGINAL ISO TO REPAIR"}; }
        requireData(source.tag == tag,repair.front()+" - SELECT THE SAME ISO TO REPAIR",3);
        for (auto &name : repair) work.total += 2*files.at(name).size;
        fs::create_directories(dir/"MODULES");
        for (auto &name : repair) {
            requireData(source.files.count(name),name+" - SELECT THE SAME ISO TO REPAIR",3);
            work.copy(source,dir,name,files.at(name)); decision("repaired " + name);
        }
    }
    if (!saved("bad_"+tag).empty()) remember("bad_"+tag,"");
    decision("full check ok " + tag);
}
int runData(const std::string &action, std::string &msg, const std::string &chosen = {}) {
    msg.clear();
    try {
        if (action == "--data-import") importData(chosen.empty() ? sourceImage() : chosen);
        else if (action == "--data-check" || action == "--data-verify") checkData(activeTag(),action == "--data-verify",chosen);
        else return 1;
        return 0;
    } catch (const ImportError &e) { msg=e.message; decision(msg); return e.code; }
    catch (...) { msg="CHECK FREE SPACE, YOUR ISO AND FOLDER PERMISSIONS"; decision(msg); return 4; }
}
int playData(const std::string &tag, std::string &msg) {
    int error = runData("--data-check",msg);
    if (error) {
        if (error == 5) msg = "sor.manifest - CHANGE DISC: CHOOSE ISO AND REIMPORT";
        if (error == 3) msg = msg.substr(0,msg.find(" - ")) + " - CHANGE DISC: CHOOSE ORIGINAL ISO";
        if (error == 5 || error == 3) decision(msg);
        return -1;
    }
    int d = region(tag); auto dir = location(tag);
    msg = programProblem(kDiscs[d]); if (!msg.empty()) return -1;
    return startDisc(d,dir/(std::string(kDiscs[d].boot)+".pc"),utf8((dir/"sor.index").wstring()),tag=="RU"?"ru":"");
}
}
bool sorDiscoVerificabile() { return !activeTag().empty(); }
int sorDiscoVerifica(std::string &msg) {
    int code = runData("--data-verify",msg);
    if (code == 3) {
        const auto file = msg.substr(0,msg.find(" - "));
        decision("repair source needed: " + file);
        const char *test = std::getenv("SOR_VERIFY_TEST_PICK");
        const auto title = wide("Repair " + file + " - Choose your original Shadow of Rome ISO");
        const auto iso = test ? std::string(test) : utf8(chooseIso(title.c_str()).wstring());
        if (iso.empty() || iso == "CANCEL") {
            msg = file + " - REPAIR CANCELLED";
            return -1;
        }
        code = runData("--data-verify",msg,iso);
        if (code == 3) msg = file + " - VERIFY AGAIN WITH THE ORIGINAL ISO";
    }
    if (code == 5) msg = "CHANGE DISC: CHOOSE ISO AND REIMPORT";
    if (!code) msg = "FILES VERIFIED - PRESS START";
    return code ? -1 : 0;
}
int sorImportCommand(const std::string &action) {
    if (action == "--data-menu-verify" && std::getenv("SOR_VERIFY_TEST_PICK")) {
        std::string note;
        int result = sorDiscoVerifica(note);
        decision(note);
        return result ? 1 : 0;
    }
    std::string msg; return runData(action,msg);
}
int sorDiscoInstalla(std::string &msg) { return runData("--data-import",msg) ? -1 : 0; }
