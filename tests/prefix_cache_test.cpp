#include "prefix_cache.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

namespace {

int failures = 0;

void expect_prefix(const char * name,
                   const std::vector<int32_t> & cached,
                   const std::vector<int32_t> & prompt,
                   std::size_t expected) {
    const std::size_t actual = nib::longest_common_prefix(cached, prompt);
    if (actual == expected) return;
    std::cerr << name << ": expected " << expected << ", got " << actual << '\n';
    ++failures;
}

void expect_plan(const char * name,
                 const nib::PrefixReusePlan & actual,
                 std::size_t expected_tokens,
                 bool expected_restore) {
    if (actual.cached_tokens == expected_tokens &&
        actual.restore_checkpoint == expected_restore) {
        return;
    }
    std::cerr << name << ": expected {" << expected_tokens << ", "
              << expected_restore << "}, got {" << actual.cached_tokens
              << ", " << actual.restore_checkpoint << "}\n";
    ++failures;
}

} // namespace

int main() {
    expect_prefix("identical vectors", {1, 2, 3}, {1, 2, 3}, 3);
    expect_prefix("strict append", {1, 2, 3}, {1, 2, 3, 4}, 3);
    expect_prefix("changed last token", {1, 2, 3}, {1, 2, 4}, 2);
    expect_prefix("changed middle token", {1, 2, 3, 4}, {1, 2, 9, 4}, 2);
    expect_prefix("shorter prompt", {1, 2, 3, 4}, {1, 2}, 2);
    expect_prefix("empty input", {}, {}, 0);
    expect_prefix("empty cached input", {}, {1, 2}, 0);

    const std::vector<int32_t> cached{1, 2, 3, 4, 5};

    expect_plan("checkpoint below minimum",
                nib::plan_text_prefix_reuse(cached, {1, 2, 3, 9, 5}, 2, true, 3),
                0, false);
    expect_plan("checkpoint exactly at minimum",
                nib::plan_text_prefix_reuse(cached, {1, 2, 3, 9, 5}, 3, true, 3),
                3, true);
    expect_plan("divergence before checkpoint",
                nib::plan_text_prefix_reuse(cached, {1, 9, 3, 4, 5}, 2, true, 1),
                0, false);
    expect_plan("divergence after checkpoint",
                nib::plan_text_prefix_reuse(cached, {1, 2, 3, 9, 5}, 2, true, 1),
                2, true);
    expect_plan("exact full-prefix hit",
                nib::plan_text_prefix_reuse(cached, {1, 2, 3, 4, 5, 6}, 2, true, 1),
                5, false);
    expect_plan("identical vectors",
                nib::plan_text_prefix_reuse(cached, cached, 2, true, 1),
                0, false);

    if (failures != 0) return 1;
    std::cout << "prefix cache tests passed\n";
    return 0;
}
