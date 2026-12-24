#pragma once
#include "dexorgan/types.hpp"
#include <map>

namespace dexorgan {
class IconCatalog {
public:
    IconCatalog();
    [[nodiscard]] const std::map<Category, std::string>& defaults() const noexcept { return icons_; }
    [[nodiscard]] std::string icon_for(Category category) const;
private:
    std::map<Category, std::string> icons_;
};
}
