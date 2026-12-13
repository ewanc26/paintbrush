#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <fstream>
#include <iostream>
#include <ctime>
#include "support_notice.hpp"
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "assembler.h"
#include "canvas.h"
#include "compiler.h"
#include "image.h"
#include "opcodes.h"
#include "painter.h"
#include "compat.h"

namespace fs = std::filesystem;

namespace {

constexpr const char* kUsage =
    "usage:\n"
    "  paintbrush PROGRAM.png -o OUT.c          generate C\n"
    "  paintbrush PROGRAM.png --run [--cc CC]   compile and run\n"
    "                                           PROGRAM may also be .pbt text\n"
    "  paintbrush asm SOURCE.pbt -o OUT.png     paint a program\n"
    "      [--onto PICTURE.png] [--cells N] [--seed N]\n"
    "      [--layout NAME]                      see: paintbrush layouts\n"
    "  paintbrush dis PROGRAM.png [-o OUT.pbt]\n"
    "  paintbrush zoom IN.png FACTOR OUT.png    enlarged copy for viewing\n"
    "  paintbrush patterns                      list instruction patterns\n";

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error(path + ": cannot open file");
    return {std::istreambuf_iterator<char>(in), {}};
}

void write_text(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    out << text;
    out.close();
    if (!out) throw std::runtime_error(path + ": cannot write file");
}

uint64_t number(const std::string& option, const std::string& text) {
    if (text.empty() || text.size() > 18 || text.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error(option + " takes a whole number");
    return std::stoull(text);
}

// Runs argv directly (no shell) and returns its exit status, collecting stderr
// if asked to.
int spawn(const std::vector<std::string>& args, std::string* errors = nullptr,
          const std::string& directory = "") {
    std::vector<char*> argv;
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    int pipes[2] = {-1, -1};
    if (errors && pipe(pipes) != 0) throw std::runtime_error("cannot create a pipe");
    const pid_t pid = fork();
    if (pid < 0) throw std::runtime_error("cannot start " + args[0]);
    if (pid == 0) {
        // #embed searches the current directory, so the compiler runs from the canvas's.
        if (!directory.empty() && chdir(directory.c_str()) != 0) _exit(127);
        if (errors) {
            dup2(pipes[1], STDERR_FILENO);
            close(pipes[0]);
            close(pipes[1]);
        }
        execvp(argv[0], argv.data());
        std::cerr << "paintbrush: cannot execute " << args[0] << ": " << std::strerror(errno) << "\n";
        _exit(127);
    }
    if (errors) {
        close(pipes[1]);
        char buffer[4096];
        ssize_t got;
        while ((got = read(pipes[0], buffer, sizeof buffer)) > 0 || (got < 0 && errno == EINTR))
            if (got > 0) errors->append(buffer, size_t(got));
        close(pipes[0]);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) throw std::runtime_error("lost track of " + args[0]);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return WEXITSTATUS(status);
}

struct TempDir {
    TempDir() {
        std::string pattern = (fs::temp_directory_path() / "paintbrush-XXXXXX").string();
        if (!mkdtemp(pattern.data())) throw std::runtime_error("cannot create a temporary directory");
        path = pattern;
    }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    fs::path path;
};

pb::Image load_image(const std::string& path, const pb::PaintOptions& smallest, pb::SourceMap* map);

// Loads canvases named by import instructions. Each module is compiled once;
// importing one that is still loading is a cycle.
class Modules {
public:
    // The top-level canvas counts as loading, so a module importing it is a cycle.
    void enter(const std::string& path) { states_[key(path)] = 1; }

    pb::Loader loader() {
        return [this](const std::string& from, const std::string& target) { return load(from, target); };
    }

private:
    static std::string key(const fs::path& path) {
        std::error_code ignored;
        const fs::path absolute = fs::weakly_canonical(path, ignored);
        return ignored ? path.string() : absolute.string();
    }

    pb::Fragments load(const std::string& from, const std::string& target) {
        const fs::path directory = fs::path(from).parent_path();
        const fs::path file = (directory.empty() ? fs::path(".") : directory) / target;
        int& state = states_[key(file)];
        if (state == 2) return {};
        if (state == 1) throw std::runtime_error(from + ": import cycle through " + target);
        state = 1;
        pb::SourceMap map;
        pb::PaintOptions smallest;
        smallest.cells = 1;
        const pb::Image image = load_image(file.string(), smallest, &map);
        pb::Fragments parts = pb::compile_module(image, file.string(), file.extension() == ".pbt" ? &map : nullptr,
                                                 loader());
        // FFI sources are named relative to the module that declares them.
        const fs::path base = fs::absolute(file).parent_path();
        for (auto& link : parts.links) link = (base / link).string();
        states_[key(file)] = 2;
        return parts;
    }

    std::map<std::string, int> states_;
};

pb::Image load_image(const std::string& path, const pb::PaintOptions& smallest, pb::SourceMap* map) {
    if (fs::path(path).extension() == ".pbt") return pb::assemble(read_text(path), path, smallest, map);
    return pb::read_png(path);
}

int run_program(const pb::Program& program, const std::string& source, const std::string& cc,
                size_t cells_wide, const pb::SourceMap* map) {
    const TempDir temp;
    const std::string c_file = (temp.path / "program.c").string();
    const std::string binary = (temp.path / "program").string();
    write_text(c_file, program.c_source);
    // Mistakes C would merely warn about are errors here.
    // compat/threads.h is embedded in the binary and searched after the system
    // headers: it is used only where the system lacks <threads.h>.
    const fs::path compat = temp.path / "compat";
    fs::create_directories(compat);
    for (const auto& [name, text] : pb::compat_headers()) write_text((compat / name).string(), text);
    // #embed and quoted includes resolve beside the generated C, so the files
    // the canvas can reach are linked into the build directory.
    const fs::path parent = fs::path(source).parent_path();
    std::error_code ignored;
    const fs::path canvas_dir = fs::absolute(parent.empty() ? fs::path(".") : parent, ignored);
    for (const auto& entry : fs::directory_iterator(canvas_dir, ignored)) {
        const std::string name = entry.path().filename().string();
        if (entry.is_regular_file(ignored) && name != "program.c" && name != "program")
            fs::create_symlink(entry.path(), temp.path / name, ignored);
    }
    std::vector<std::string> build{cc, "-std=c2x", "-O1", "-ffp-contract=off", "-idirafter", compat.string(),
                                   "-Werror=implicit-function-declaration",
                                   "-Werror=incompatible-pointer-types", "-Werror=int-conversion",
                                   c_file};
    for (const auto& link : program.link_sources) build.push_back((canvas_dir / link).string());
    build.insert(build.end(), {"-lm", "-o", binary});
    std::string errors;
    if (spawn(build, &errors, temp.path.string()) != 0) {
        const std::string translated = pb::translate_diagnostics(errors, source, cells_wide, map);
        // Linker failures and the like have no location to translate.
        std::cerr << (translated.empty() ? errors : translated);
        throw std::runtime_error(source + ": the program does not compile");
    }
    return spawn({binary});
}

}  // namespace

int main(int argc, char** argv) {
    paintbrush::support::maybeShowSupportHint(std::cerr, isatty(STDOUT_FILENO) && isatty(STDERR_FILENO), paintbrush::support::defaultStatePath(), static_cast<long long>(std::time(nullptr)));
    try {
        std::vector<std::string> args(argv + 1, argv + argc);
        std::string output, cc = std::getenv("PAINTBRUSH_CC") ? std::getenv("PAINTBRUSH_CC") : "cc";
        bool run = false;
        pb::PaintOptions paint;
        std::string onto;
        std::vector<std::string> positional;
        for (size_t i = 0; i < args.size(); ++i) {
            const std::string& a = args[i];
            const auto value = [&]() {
                if (++i >= args.size()) throw std::runtime_error(a + " needs a value");
                return args[i];
            };
            if (a == "-o") output = value();
            else if (a == "--cc") cc = value();
            else if (a == "--run") run = true;
            else if (a == "--onto") onto = value();
            else if (a == "--layout") {
                const std::string name = value();
                const auto* found = std::find(std::begin(pb::kLayoutNames), std::end(pb::kLayoutNames), name);
                if (found == std::end(pb::kLayoutNames)) throw std::runtime_error("unknown layout " + name);
                paint.layout = int(found - std::begin(pb::kLayoutNames));
            }
            else if (a == "--seed") paint.seed = number(a, value());
            else if (a == "--cells") {
                const uint64_t cells = number(a, value());
                if (cells < 1 || cells > pb::kMaxCells) throw std::runtime_error("--cells takes 1 to 819");
                paint.cells = uint32_t(cells);
            }
            else if (a == "-h" || a == "--help") {
                std::cout << kUsage;
                return 0;
            } else if (a.size() > 1 && a[0] == '-') {
                throw std::runtime_error("unknown option " + a);
            } else {
                positional.push_back(a);
            }
        }
        const std::string command = positional.empty() ? "" : positional[0];
        if (command == "asm" && positional.size() == 2 && !output.empty()) {
            pb::Image picture;
            if (!onto.empty()) {
                picture = pb::read_png(onto);
                paint.picture = &picture;
            }
            pb::write_png(output, pb::assemble(read_text(positional[1]), positional[1], paint));
        } else if (command == "dis" && positional.size() == 2) {
            const std::string text = pb::disassemble(pb::read_png(positional[1]), positional[1]);
            if (output.empty()) std::cout << text;
            else write_text(output, text);
        } else if (command == "zoom" && positional.size() == 4) {
            const pb::Image in = pb::read_png(positional[1]);
            const unsigned long factor = std::stoul(positional[2]);
            if (factor < 1 || factor > 4096 / in.side)
                throw std::runtime_error("zoomed canvas must stay within 4096 pixels");
            pb::Image out;
            out.side = in.side * uint32_t(factor);
            for (uint32_t y = 0; y < out.side; ++y)
                for (uint32_t x = 0; x < out.side; ++x)
                    out.pixels.push_back(in.pixels[(y / factor) * in.side + x / factor]);
            pb::write_png(positional[3], out);
        } else if (command == "layouts" && positional.size() == 1) {
            for (const char* name : pb::kLayoutNames) std::puts(name);
        } else if (command == "patterns" && positional.size() == 1) {
            for (const auto& info : pb::kOps) std::printf("%s %06X\n", info.mnemonic, info.pattern);
        } else if (positional.size() == 1 && (run || !output.empty())) {
            // Text source is painted in memory, keeping its lines and names.
            const bool text = fs::path(command).extension() == ".pbt";
            pb::SourceMap map;
            pb::PaintOptions smallest;
            smallest.cells = 1;
            const pb::Image image = load_image(command, smallest, &map);
            const pb::SourceMap* source_map = text ? &map : nullptr;
            Modules modules;
            modules.enter(command);
            const pb::Program program = pb::compile(image, command, source_map, modules.loader());
            if (!output.empty()) write_text(output, program.c_source);
            if (run) return run_program(program, command, cc, image.side / pb::kCell, source_map);
        } else {
            std::cerr << kUsage;
            return 2;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "paintbrush: " << error.what() << "\n";
        return 1;
    }
}
