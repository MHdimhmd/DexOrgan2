#include "dexorgan/file_scanner.hpp"
#include "dexorgan/history_store.hpp"
#include "dexorgan/icon_catalog.hpp"
#include "dexorgan/organizer.hpp"
#include "dexorgan/rule_engine.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace dexorgan;

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error("CHECK failed: " #condition); } while (false)

static fs::path make_temp_dir() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = fs::temp_directory_path() / ("dexorgan-test-" + std::to_string(stamp));
    fs::create_directories(path);
    return path;
}
static void write_file(const fs::path& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary);
    out << content;
}

int main() {
    try {
        const auto root = make_temp_dir();
        const auto desktop = root / "Desktop";
        const auto destination = root / "Organized";
        fs::create_directories(desktop);
        write_file(desktop / "holiday.JPG", "photo-data");
        write_file(desktop / "lecture-notes.txt", "notes");
        write_file(desktop / "desktop.ini", "system");
        write_file(desktop / "mystery.xyz", "unknown");
        write_file(desktop / ".hidden.pdf", "hidden");
        std::error_code symlink_error;
        fs::create_symlink(desktop / "holiday.JPG", desktop / "linked.jpg", symlink_error);
        fs::create_directories(desktop / "nested");
        write_file(desktop / "nested" / "inside.pdf", "nested");

        FileScanner scanner;
        const auto report = scanner.scan(desktop);
        CHECK(report.files.size() == 4); // Hidden, symlinked and nested entries are excluded by default.

        RuleEngine engine;
        FileEntry photo; photo.path = desktop / "holiday.JPG"; photo.filename = "holiday.JPG"; photo.extension = "jpg";
        CHECK(engine.classify(photo).category == Category::Photos);
        FileEntry unknown; unknown.path = desktop / "mystery.xyz"; unknown.filename = "mystery.xyz"; unknown.extension = "xyz";
        CHECK(!engine.classify(unknown).matched);

        Rule custom{"custom-lecture", Category::University, {}, {"lecture"}, 200, true};
        RuleEngine custom_engine({custom});
        FileEntry lecture; lecture.path = desktop / "lecture-notes.txt"; lecture.filename = "lecture-notes.txt"; lecture.extension = "txt";
        CHECK(custom_engine.classify(lecture).category == Category::University);
        CHECK(custom_engine.classify(lecture).user_rule);
        CHECK(engine.classify(lecture).category == Category::University); // keyword priority beats .txt extension

        HistoryStore history(root / "state" / "history.sqlite3");
        CHECK(history.ready());
        Organizer organizer(&history);
        const auto proposals = organizer.preview(report.files, destination, engine);
        CHECK(proposals.size() == report.files.size());
        bool found_unknown = false;
        bool found_protected = false;
        for (const auto& p : proposals) {
            if (p.source.filename() == "mystery.xyz") { found_unknown = !p.safe && !p.selected; }
            if (p.source.filename() == "desktop.ini") { found_protected = !p.safe; }
        }
        CHECK(found_unknown);
        CHECK(found_protected);

        // Execute one explicitly selected proposal and verify it never overwrites.
        std::vector<MoveProposal> selected;
        for (auto p : proposals) if (p.source.filename() == "holiday.JPG") selected.push_back(p);
        CHECK(selected.size() == 1 && selected.front().safe);
        const auto result = organizer.execute(selected);
        CHECK(result.front().status == "Moved");
        CHECK(!fs::exists(desktop / "holiday.JPG"));
        CHECK(fs::exists(destination / "Photos" / "holiday.JPG"));
        const auto history_items = history.recent_operations();
        CHECK(!history_items.empty());
        CHECK(history_items.front().status == "completed");
        std::string undo_error;
        CHECK(organizer.undo(history_items.front(), undo_error));
        CHECK(fs::exists(desktop / "holiday.JPG"));
        CHECK(!fs::exists(destination / "Photos" / "holiday.JPG"));

        // Conflict handling must choose a new name rather than overwrite.
        fs::create_directories(destination / "Photos");
        write_file(destination / "Photos" / "holiday.JPG", "existing");
        const auto conflict_preview = organizer.preview({photo}, destination, engine);
        CHECK(conflict_preview.front().safe);
        CHECK(conflict_preview.front().destination.filename() == "holiday (1).JPG");
        auto conflict_result = organizer.execute(conflict_preview);
        CHECK(conflict_result.front().status == "Moved");
        CHECK(fs::exists(destination / "Photos" / "holiday.JPG"));
        CHECK(fs::exists(destination / "Photos" / "holiday (1).JPG"));
        CHECK(fs::file_size(destination / "Photos" / "holiday.JPG") == std::string("existing").size());

        // Undo must refuse to overwrite a newly-created file at the original path.
        write_file(desktop / "holiday.JPG", "user-created");
        const auto latest = history.recent_operations(1);
        CHECK(!latest.empty());
        CHECK(!organizer.undo(latest.front(), undo_error));
        CHECK(fs::exists(destination / "Photos" / "holiday (1).JPG"));
        fs::remove(desktop / "holiday.JPG");
        CHECK(organizer.undo(latest.front(), undo_error));
        CHECK(fs::exists(desktop / "holiday.JPG"));
        CHECK(IconCatalog{}.icon_for(Category::Media) == "image");

        fs::remove_all(root);
        std::cout << "All DexOrgan core tests passed.\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
