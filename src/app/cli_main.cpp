#include "dexorgan/desktop_paths.hpp"
#include "dexorgan/file_scanner.hpp"
#include "dexorgan/organizer.hpp"
#include <iostream>

namespace {
int run_cli(const dexorgan::fs::path& desktop) {
    using namespace dexorgan;
    if (desktop.empty()) {
        std::cerr << "Unable to determine the Desktop directory. Pass a directory path explicitly.\n";
        return 2;
    }
    FileScanner scanner;
    const auto report = scanner.scan(desktop);
    RuleEngine rules;
    Organizer organizer;
    const auto preview = organizer.preview(report.files, desktop / "DexOrgan Preview", rules);

    std::cout << "DexOrgan " << DEXORGAN_VERSION << " - scan preview\n";
    std::cout << "Desktop: " << path_to_utf8(desktop) << "\nFiles: " << report.files.size() << "\n\n";
    for (const auto& warning : report.warnings) std::cout << "Warning: " << warning << '\n';
    for (const auto& item : preview) {
        std::cout << (item.safe ? "[READY] " : "[SKIP]  ") << path_to_utf8(item.source.filename())
                  << " -> " << (item.destination.empty() ? item.status : path_to_utf8(item.destination)) << '\n';
    }
    std::cout << "\nPreview only. The CLI never moves files. Use the DexOrgan desktop UI to review and confirm operations.\n";
    return 0;
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    const auto desktop = argc > 1 ? dexorgan::fs::path(argv[1]) : dexorgan::desktop_directory();
    return run_cli(desktop);
}
#else
int main(int argc, char** argv) {
    const auto desktop = argc > 1 ? dexorgan::fs::path(argv[1]) : dexorgan::desktop_directory();
    return run_cli(desktop);
}
#endif
