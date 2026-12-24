#pragma once
#include "dexorgan/types.hpp"

namespace dexorgan {

class RuleEngine {
public:
    RuleEngine();
    explicit RuleEngine(std::vector<Rule> user_rules);

    void set_user_rules(std::vector<Rule> rules);
    [[nodiscard]] Classification classify(const FileEntry& file) const;
    [[nodiscard]] const std::vector<Rule>& user_rules() const noexcept { return user_rules_; }
    [[nodiscard]] static std::vector<Rule> default_rules();

private:
    std::vector<Rule> user_rules_;
};

} // namespace dexorgan
