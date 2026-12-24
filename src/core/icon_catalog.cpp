#include "dexorgan/icon_catalog.hpp"
namespace dexorgan {
IconCatalog::IconCatalog() {
    icons_ = {
        {Category::Media, "image"}, {Category::Photos, "image"},
        {Category::Videos, "video"}, {Category::Music, "music"},
        {Category::Documents, "file-text"}, {Category::Pdf, "file-text"},
        {Category::Text, "file-text"}, {Category::Office, "briefcase-business"},
        {Category::Programming, "code-2"}, {Category::University, "graduation-cap"},
        {Category::Applications, "app-window"}, {Category::Archives, "archive"},
        {Category::Other, "folder"}, {Category::Unknown, "folder"}
    };
}
std::string IconCatalog::icon_for(Category category) const {
    const auto it = icons_.find(category);
    return it == icons_.end() ? "folder" : it->second;
}
}
