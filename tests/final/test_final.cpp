// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <iostream>  // std::cout
#include <numeric>   // std::iota
#include <random>    // std::mt19937, std::uniform_int_distribution

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================

TEST(heap_empty_and_custom_order) {
    MinHeap<int, std::greater<int>> heap;
    CHECK_THROWS(heap.top(), std::out_of_range);
    for (int value : {2, 9, 4}) heap.push(value);
    CHECK_EQ(heap.pop(), 9);
    CHECK_EQ(heap.top(), 4);
    heap.clear();
    CHECK(heap.empty());
}
TEST(heap_top_k_boundaries) {
    const std::vector<int> values{3, 1, 2, 1};
    CHECK(top_k(values, 0).empty());
    CHECK(top_k(std::vector<int>{}, 10).empty());
    CHECK_EQ(top_k(values, 10), (std::vector<int>{3, 2, 1, 1}));
    const auto greater = [](int left, int right) { return left > right; };
    CHECK_EQ(top_k(values, 2, greater), (std::vector<int>{1, 1}));
}

TEST(heap_top_k_matches_full_sort) {
    using Clock = std::chrono::steady_clock;
    constexpr std::size_t k = 10;
    std::mt19937 rng(309);
    std::uniform_int_distribution<int> sample(-1'000'000, 1'000'000);
    std::vector<int> values(100'000);
    for (int& value : values) value = sample(rng);
    auto sorted = values;

    const auto heap_start = Clock::now();
    const auto best = top_k(values, k);
    const auto heap_end = Clock::now();
    std::sort(sorted.begin(), sorted.end(), std::greater<int>{});
    const auto sort_end = Clock::now();

    CHECK_EQ(best, std::vector<int>(sorted.begin(), sorted.begin() + k));
    using Milliseconds = std::chrono::duration<double, std::milli>;
    std::cout << std::fixed << std::setprecision(6)
              << "heap (100000 integers, k=10): top_k "
              << Milliseconds(heap_end - heap_start).count() << " ms, full sort "
              << Milliseconds(sort_end - heap_end).count() << " ms\n";
}
TEST(lru_capacity_zero_and_one) {
    LruCache<int, int> disabled(0);
    disabled.put(1, 100);
    CHECK_EQ(disabled.size(), std::size_t{0});
    CHECK(disabled.get(1) == nullptr);
    CHECK_EQ(disabled.stats().misses, std::size_t{1});
    CHECK_EQ(disabled.stats().evictions, std::size_t{0});

    LruCache<int, int> single(1);
    single.put(1, 100);
    single.put(1, 200);
    REQUIRE(single.get(1) != nullptr);
    CHECK_EQ(*single.get(1), 200);
    CHECK_EQ(single.stats().evictions, std::size_t{0});

    single.put(2, 300);
    CHECK(!single.contains(1));
    CHECK_EQ(single.keys_mru_to_lru(), (std::vector<int>{2}));
    CHECK_EQ(single.stats().evictions, std::size_t{1});
    single.clear();
    CHECK_EQ(single.size(), std::size_t{0});
    CHECK_EQ(single.stats().hits, std::size_t{2});
    CHECK_EQ(single.stats().evictions, std::size_t{1});
}

TEST(lru_erase_each_position_and_preserve_stats) {
    LruCache<int, int> cache(4);
    for (int key : {1, 2, 3, 4}) cache.put(key, key);
    CHECK(cache.contains(1));
    CHECK_EQ(cache.stats().hits, std::size_t{0});
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{4, 3, 2, 1}));
    CHECK(cache.erase(4));  // head
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{3, 2, 1}));
    CHECK(cache.erase(2));  // middle
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{3, 1}));
    CHECK(cache.erase(1));  // tail
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{3}));
    CHECK(cache.erase(3));  // final node
    CHECK(cache.keys_mru_to_lru().empty());
    CHECK(!cache.erase(3));
    CHECK(cache.get(3) == nullptr);
    CHECK_EQ(cache.stats().misses, std::size_t{1});
    CHECK_EQ(cache.stats().evictions, std::size_t{0});
    cache.put(5, 5);
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{5}));
}

TEST(lru_update_refreshes_recency) {
    LruCache<int, int> cache(2);
    cache.put(1, 10);
    cache.put(2, 20);
    cache.put(1, 11);
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<int>{1, 2}));
    CHECK_EQ(cache.stats().hits, std::size_t{0});
    CHECK_EQ(cache.stats().misses, std::size_t{0});
    CHECK_EQ(cache.stats().evictions, std::size_t{0});
    cache.put(3, 30);
    REQUIRE(cache.get(1) != nullptr);
    CHECK_EQ(*cache.get(1), 11);
    CHECK(!cache.contains(2));
}
TEST(bst_root_and_successor_right_child) {
    MemoryIndex tree;
    // 10's children are 5 and 30. The leftmost child of 30 is 20,
    // whose right child is 25. The longest path is 10, 30, 20, 25.
    for (std::uint64_t id : {10, 5, 30, 20, 25, 35}) {
        REQUIRE(tree.insert({id, std::to_string(id)}));
    }
    CHECK_EQ(tree.height(), std::size_t{4});
    CHECK(!tree.insert({25, "overwrite"}));
    REQUIRE(tree.remove(10));  // root with two children
    REQUIRE(tree.find(25) != nullptr);
    CHECK_EQ(tree.find(25)->text, std::string("25"));
    REQUIRE(tree.remove(35));  // leaf
    REQUIRE(tree.remove(30));  // one child
    CHECK(!tree.remove(10));
    CHECK_EQ(tree.size(), std::size_t{3});

    std::vector<std::uint64_t> ids;
    tree.for_each_in_order([&](const MemoryRecord& record) { ids.push_back(record.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{5, 20, 25}));

    tree.clear();
    CHECK_EQ(tree.height(), std::size_t{0});
    CHECK_EQ(tree.size(), std::size_t{0});
    CHECK(tree.find(20) == nullptr);
    REQUIRE(tree.insert({40, "reused"}));
    CHECK(tree.remove(40));
    CHECK_EQ(tree.height(), std::size_t{0});
}

TEST(bst_height_insertion_order) {
    constexpr std::size_t count = 1'000;
    std::vector<std::uint64_t> ids(count);
    std::iota(ids.begin(), ids.end(), std::uint64_t{1});
    MemoryIndex sequential;
    for (std::uint64_t id : ids) REQUIRE(sequential.insert({id, {}}));

    std::mt19937 rng(309);
    std::shuffle(ids.begin(), ids.end(), rng);
    MemoryIndex shuffled;
    for (std::uint64_t id : ids) REQUIRE(shuffled.insert({id, {}}));

    const std::size_t sequential_height = sequential.height();
    const std::size_t shuffled_height = shuffled.height();
    CHECK_EQ(sequential_height, count);
    CHECK(shuffled_height < sequential_height);
    std::cout << "bst (1000 IDs): sequential height " << sequential_height
              << ", shuffled height " << shuffled_height << '\n';
}
TEST(bst_handles_5000_sequential_ids) {
    MemoryIndex tree;
    for (std::uint64_t id = 1; id <= 5'000; ++id) {
        REQUIRE(tree.insert({id, "text"}));
    }
    CHECK_EQ(tree.height(), std::size_t{5'000});
    REQUIRE(tree.remove(1));  // root with one child
    CHECK(tree.find(5'000) != nullptr);
    CHECK_EQ(tree.size(), std::size_t{4'999});
}

TEST(ctx_protected_items_can_exceed_budget) {
    const std::vector<ContextItem> items{
        {Role::Tool, 8, false}, {Role::System, 10, false},
        {Role::Tool, 9, true}, {Role::User, 3, false},
        {Role::Assistant, 7, false}};
    const ContextPlan trimmed = select_context(items, 20, 1);
    CHECK_EQ(trimmed.keep, (std::vector<std::size_t>{1, 2, 4}));
    CHECK_EQ(trimmed.total_tokens, std::size_t{26});
    CHECK(trimmed.over_budget);

    const ContextPlan all_recent = select_context(items, 0, 99);
    CHECK_EQ(all_recent.keep, (std::vector<std::size_t>{0, 1, 2, 3, 4}));
    CHECK_EQ(all_recent.total_tokens, std::size_t{37});
    CHECK(all_recent.over_budget);

    const ContextPlan at_budget = select_context(items, 37, 0);
    CHECK_EQ(at_budget.keep, all_recent.keep);
    CHECK(!at_budget.over_budget);
}
TEST(pol_exact_allowlist_patterns_and_confirmation) {
    using Kind = Decision::Kind;
    AllowlistPolicy allowlist({"git", "echo"});
    ArgumentPatternPolicy patterns({"", "bad token", ";"});
    ConfirmPolicy confirmation({"git"});
    CHECK(allowlist.evaluate({"git", {"status"}, ""}).kind == Kind::Allow);
    CHECK(allowlist.evaluate({"/bin/git", {}, ""}).kind == Kind::Deny);
    CHECK(patterns.evaluate({"echo", {"hello"}, ""}).kind == Kind::Allow);
    CHECK(patterns.evaluate({"bad", {"token"}, ""}).kind == Kind::Deny);
    CHECK(patterns.evaluate({"echo", {"a;b"}, ""}).kind == Kind::Deny);
    CHECK(confirmation.evaluate({"git", {}, ""}).kind == Kind::Ask);
    CHECK(confirmation.evaluate({"echo", {}, ""}).kind == Kind::Allow);

    ManualClock clock;
    RateLimitPolicy zero(0, 10, clock);
    CHECK(zero.evaluate({"echo", {}, ""}).kind == Kind::Deny);
    CHECK_EQ(zero.tracked(), std::size_t{0});
}

TEST(pol_nested_chain_preserves_leaf_decision) {
    using Kind = Decision::Kind;
    PolicyChain outer;
    CHECK(!outer.add(nullptr));
    CHECK_EQ(outer.size(), std::size_t{0});
    CHECK(outer.evaluate({"git", {}, ""}).kind == Kind::Deny);

    auto inner = std::make_unique<PolicyChain>();
    REQUIRE(inner->add(std::make_unique<ConfirmPolicy>(std::vector<std::string>{"git"})));
    REQUIRE(inner->add(std::make_unique<AllowlistPolicy>(std::vector<std::string>{"git", "echo"})));
    REQUIRE(outer.add(std::move(inner)));
    const Decision ask = outer.evaluate({"git", {}, ""});
    CHECK(ask.kind == Kind::Ask);
    CHECK_EQ(ask.policy, std::string("confirm"));
    const Decision deny = outer.evaluate({"make", {}, ""});
    CHECK(deny.kind == Kind::Deny);
    CHECK_EQ(deny.policy, std::string("allowlist"));
    CHECK(!deny.reason.empty());
    const Decision allow = outer.evaluate({"echo", {}, ""});
    CHECK(allow.kind == Kind::Allow);
    CHECK_EQ(allow.policy, std::string("chain"));
}
TEST(graph_chain_missing_and_unknown) {
    DepGraph graph;
    for (const char* node : {"a", "b", "c"}) REQUIRE(graph.add_node(node));
    CHECK(!graph.add_node("a"));
    CHECK_EQ(graph.node_count(), std::size_t{3});
    CHECK(!graph.add_edge("unknown", "a"));
    REQUIRE(graph.add_edge("a", "b"));
    REQUIRE(graph.add_edge("b", "c"));
    CHECK(!graph.add_edge("a", "b"));
    CHECK_EQ(graph.requirements("a"), (std::vector<std::string>{"b"}));

    std::vector<std::string> order;
    std::string error = "unchanged";
    REQUIRE(graph.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"c", "b", "a"}));
    CHECK_EQ(error, std::string("unchanged"));
    CHECK(!graph.order_from("unknown", &order, &error));
    CHECK_EQ(error, std::string("unknown: unknown"));

    REQUIRE(graph.add_edge("b", "gone"));
    CHECK(!graph.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("missing: gone (required by b)"));
    CHECK_EQ(graph.dependents("gone"), (std::vector<std::string>{"b", "a"}));
}

TEST(graph_self_loop_and_three_node_cycle) {
    DepGraph graph;
    for (const char* node : {"a", "b", "c", "self"}) REQUIRE(graph.add_node(node));
    REQUIRE(graph.add_edge("self", "self"));
    REQUIRE(graph.add_edge("a", "b"));
    REQUIRE(graph.add_edge("b", "c"));
    REQUIRE(graph.add_edge("c", "a"));

    std::vector<std::string> order;
    std::string error;
    CHECK(!graph.order_from("self", &order, &error));
    CHECK_EQ(error, std::string("cycle: self -> self"));
    CHECK(graph.dependents("self").empty());
    CHECK(!graph.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> b -> c -> a"));
    CHECK_EQ(graph.dependents("a"), (std::vector<std::string>{"c", "b"}));
}
TEST(graph_dependents_order_by_distance_then_name) {
    DepGraph graph;
    for (const char* node : {"root", "z", "b", "a", "c"}) REQUIRE(graph.add_node(node));
    REQUIRE(graph.add_edge("z", "root"));
    REQUIRE(graph.add_edge("b", "root"));
    REQUIRE(graph.add_edge("a", "z"));
    REQUIRE(graph.add_edge("a", "b"));
    REQUIRE(graph.add_edge("c", "b"));
    REQUIRE(graph.add_edge("root", "a"));
    CHECK_EQ(graph.dependents("root"), (std::vector<std::string>{"b", "z", "a", "c"}));
}

TEST(index_postings_and_query_use_distinct_words) {
    SkillIndex index;
    index.add(0, "WORD word other");
    index.add(1, "word, WORD");
    index.add(2, "other");
    REQUIRE(index.postings("word") != nullptr);
    CHECK_EQ(*index.postings("word"), (std::vector<std::size_t>{0, 1}));
    CHECK_EQ(index.word_count(), std::size_t{2});
    CHECK(index.postings("WORD") == nullptr);
    CHECK(index.postings("missing") == nullptr);
    CHECK_EQ(index.search("word WORD other", 10), (std::vector<std::size_t>{0, 1, 2}));
    CHECK(index.search("!!!", 1).empty());
    CHECK(index.search("missing", 1).empty());
    CHECK(index.search("word", 0).empty());
}

TEST(index_queries_match_linear_search_and_benchmark) {
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::duration<double, std::milli>;
    constexpr int repetitions = 40;
    constexpr std::size_t k = 5;
    constexpr std::string_view query = "optics fiber";

    for (const std::size_t count : {100, 1'000, 5'000}) {
        std::vector<std::string> docs;
        docs.reserve(count);
        SkillIndex index;
        for (std::size_t id = 0; id < count; ++id) {
            docs.push_back("report hardware test entry" + std::to_string(id));
            // Hold the query posting lengths fixed while the collection grows.
            if (id < 30 && id % 2 == 0) docs.back() += " optics";
            if (id < 30 && id % 3 == 0) docs.back() += " fiber";
            index.add(id, docs.back());
        }
        const auto expected = linear_search(docs, query, k);
        REQUIRE(expected.size() == k);
        CHECK_EQ(index.search(query, k), expected);

        const auto start_index = Clock::now();
        std::size_t indexed_hits = 0;
        for (int run = 0; run < repetitions; ++run) indexed_hits += index.search(query, k).size();
        const auto start_linear = Clock::now();
        std::size_t linear_hits = 0;
        for (int run = 0; run < repetitions; ++run) linear_hits += linear_search(docs, query, k).size();
        const auto finish = Clock::now();
        CHECK_EQ(indexed_hits, repetitions * k);
        CHECK_EQ(indexed_hits, linear_hits);

        std::cout << std::fixed << std::setprecision(6) << "index (" << count
                  << " documents): index " << Milliseconds(start_linear - start_index).count() / repetitions
                  << " ms/query, linear " << Milliseconds(finish - start_linear).count() / repetitions
                  << " ms/query\n";
    }
}

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
