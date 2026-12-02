#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace nib {

inline std::size_t longest_common_prefix(const std::vector<int32_t> & a,
                                         const std::vector<int32_t> & b) {
    const std::size_t n = std::min(a.size(), b.size());
    std::size_t i = 0;
    while (i < n && a[i] == b[i]) ++i;
    return i;
}

struct PrefixReusePlan {
    std::size_t cached_tokens = 0;
    bool restore_checkpoint = false;
};

inline PrefixReusePlan plan_text_prefix_reuse(const std::vector<int32_t> & cached,
                                               const std::vector<int32_t> & prompt,
                                               std::size_t checkpoint_pos,
                                               bool checkpoint_valid,
                                               std::size_t min_checkpoint_tokens) {
    if (cached.empty() || prompt.empty()) return {};

    const std::size_t common = longest_common_prefix(cached, prompt);
    if (common == cached.size() && prompt.size() > common) {
        return {common, false};
    }
    if (prompt.size() <= common) return {};

    if (checkpoint_valid && checkpoint_pos >= min_checkpoint_tokens &&
        checkpoint_pos < cached.size() && common >= checkpoint_pos &&
        prompt.size() > checkpoint_pos) {
        return {checkpoint_pos, true};
    }

    return {};
}

} // namespace nib
