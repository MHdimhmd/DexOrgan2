#pragma once
#include "dexorgan/types.hpp"

namespace dexorgan {

class FileScanner {
public:
    struct Options {
        bool include_hidden{false};
        bool include_symlinks{false};
    };

    [[nodiscard]] ScanReport scan(const fs::path& directory) const;
    [[nodiscard]] ScanReport scan(const fs::path& directory, const Options& options) const;
};

} // namespace dexorgan
