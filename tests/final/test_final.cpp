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

#include <algorithm>
#include <random>
#include <chrono>
#include <iostream>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <stdexcept>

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
    MemoryIndex r;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(r.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(r.remove(70));
    std::vector<std::uint64_t> ids;
    r.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(r.find(70) == nullptr);
    REQUIRE(r.find(80) != nullptr);
    CHECK_EQ(r.find(80)->text, std::string("m80"));
    CHECK_EQ(r.size(), std::size_t{4});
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
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // r = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // r = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // r = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // r = 110: 100 has left (110 - 100 = 10)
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

//Test 9 empty heap check
TEST(heap_empty){
    MinHeap<int> h;

    CHECK(h.empty());
    CHECK_EQ(h.size(), std::size_t{0});
    CHECK_THROWS(h.top(), std::out_of_range);
    CHECK_THROWS(h.pop(), std::out_of_range);
}

//Test 10 top k check 
TEST(heap_top_k){
    std::vector<int> nums = {3, 9, 5, 2, 7};

    CHECK_EQ(top_k(nums, 0), (std::vector<int>{}));
    CHECK_EQ(top_k(nums, 10), (std::vector<int>{9, 7, 5, 3, 2}));
    CHECK_EQ(top_k(nums, 2), (std::vector<int>{9, 7}));

    //Random nums
    std::vector<int> numbers;
    std::mt19937 random(1);

    for(int i = 0; i < 100000; i++){
        numbers.push_back(random() % 100000);
    }

    auto start = std::chrono::steady_clock::now();
    auto large = top_k(numbers, 10);
    auto finish = std::chrono::steady_clock::now();

    std::cout << "Heap time: " << std::chrono::duration<double>(finish - start).count() << std::endl;

    start = std::chrono::steady_clock::now();
    std::sort(numbers.rbegin(), numbers.rend());
    finish = std::chrono::steady_clock::now();

    std::cout << "Sort time: "<< std::chrono::duration<double>(finish - start).count() << std::endl;

    numbers.resize(10);
    CHECK_EQ(large, numbers);
}

//Test 11 LRU Capacity 
TEST(lru_capacity) {
    LruCache<std::string, int> c(0);

    c.put("a", 1);
    CHECK(!c.contains("a"));

    LruCache<std::string, int> c1(1);

    c1.put("a", 1);
    CHECK(c1.contains("a"));

    c1.put("b", 2);
    CHECK(!c1.contains("a"));
    CHECK(c1.contains("b"));
}
//Test 12 updating and removing
TEST(lru_changes){
    LruCache<int, int> c(4);

    c.put(1, 10);
    c.put(2, 20);
    c.put(3, 30);
    c.put(4, 40);

    c.put(4, 50);

    const int* value = c.get(4);
    REQUIRE(value != nullptr);
    CHECK_EQ(*value, 50);

    CHECK_EQ(c.size(), 4u);
    CHECK_EQ(c.stats().evictions, 0u);

    c.erase(4);
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{3, 2, 1}));

    c.erase(2);
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{3, 1}));

    c.erase(1);
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{3}));

    CHECK(c.get(1) == nullptr);

    CHECK_EQ(c.stats().hits, 1u);
    CHECK_EQ(c.stats().misses, 1u);
    CHECK_EQ(c.stats().evictions, 0u);
}

//Test 13 removing nodes
TEST(bst_remove){
    MemoryIndex r;

    r.insert(MemoryRecord{40, "a"});
    r.insert(MemoryRecord{20, "b"});
    r.insert(MemoryRecord{60, "c"});
    r.insert(MemoryRecord{80, "d"});

    CHECK(!r.insert(MemoryRecord{40, "e"}));

    //Remove leaf
    CHECK(r.remove(20));
    CHECK(r.find(20) == nullptr);

    //Remove one child 
    CHECK(r.remove(60));
    CHECK(r.find(60) == nullptr);
    CHECK(r.find(80) != nullptr);

    //remove root
    CHECK(r.remove(40));
    CHECK(r.find(40) == nullptr);
    CHECK(r.find(80) != nullptr);

    CHECK_EQ(r.size(), 1u);

    MemoryIndex r2;

    r2.insert(MemoryRecord{40, "a"});
    r2.insert(MemoryRecord{20, "b"});
    r2.insert(MemoryRecord{60, "c"});

    //Remove Two children
    CHECK(r2.remove(40));
    CHECK(r2.find(40) == nullptr);
    CHECK(r2.find(20) != nullptr);
    CHECK(r2.find(60) != nullptr);
}

//Test 14 check tree height
TEST(bst_height){
    MemoryIndex h;

    h.insert(MemoryRecord{25, "a"});
    h.insert(MemoryRecord{15, "b"});
    h.insert(MemoryRecord{35, "c"});
    h.insert(MemoryRecord{10, "d"});

    CHECK_EQ(h.height(), std::size_t{3});

    MemoryIndex h2;
    MemoryIndex h3;
    std::vector<uint64_t> ids;

    for(uint64_t i = 1; i <= 1000; i++) {
        h2.insert(MemoryRecord{i, "a"});
        ids.push_back(i);
    }

    std::mt19937 random(1);
    std::shuffle(ids.begin(), ids.end(), random);

    for (uint64_t id : ids){
        h3.insert(MemoryRecord{id, "a"});
    }

    std::cout << h2.height() << " ordered\n";
    std::cout << h3.height() << " shuffled\n";
}

//Test 15 check protected messages
TEST(ctx_protected){
    std::vector<ContextItem> items = {
        {Role::System, 5, false},
        {Role::User, 10, false},
        {Role::Tool, 15, true},
        {Role::Assistant, 5, false}
    };

    ContextPlan p = select_context(items, 20, 1);

    CHECK_EQ(p.total_tokens, std::size_t{25});
    CHECK(p.over_budget);
    CHECK_EQ(p.keep,(std::vector<std::size_t>{0, 2, 3}));
}

//Test 16 Policy decisions check
TEST(pol_decisions) {
    AllowlistPolicy allowed({"ls"});
    ArgumentPatternPolicy pattern({";"});
    ConfirmPolicy confirm({"git"});

    CommandRequest req;

    req.program = "ls";
    CHECK_EQ(allowed.evaluate(req).kind, Decision::Kind::Allow);

    req.program = "rm";
    CHECK_EQ(allowed.evaluate(req).kind, Decision::Kind::Deny);

    req.program = "ls";
    CHECK_EQ(pattern.evaluate(req).kind, Decision::Kind::Allow);

    req.args = {";"};
    CHECK_EQ(pattern.evaluate(req).kind, Decision::Kind::Deny);

    req.args.clear();

    req.program = "git";
    CHECK_EQ(confirm.evaluate(req).kind, Decision::Kind::Ask);

    req.program = "ls";
    CHECK_EQ(confirm.evaluate(req).kind, Decision::Kind::Allow);

    // Nested chain
    std::unique_ptr<PolicyChain> inner = std::make_unique<PolicyChain>();

    inner->add(std::make_unique<AllowlistPolicy>(
        std::vector<std::string>{"ls"}));

    PolicyChain outer;
    outer.add(std::move(inner));

    req.program = "rm";

    Decision result = outer.evaluate(req);

    CHECK_EQ(result.kind, Decision::Kind::Deny);
    CHECK_EQ(result.policy, std::string("allowlist"));
}

//Test 17 graph errors
TEST(graph_errors){
    std::vector<std::string> order;
    std::string error;

    DepGraph g;

    g.add_node("a");
    g.add_node("b");
    g.add_node("c");
    g.add_node("d");

    g.add_edge("a", "b");
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");

    CHECK(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    DepGraph g2;
    g2.add_node("a");
    g2.add_edge("a", "a");

    CHECK(!g2.order_from("a", &order, &error));
    CHECK_EQ(error, "cycle: a -> a");

    DepGraph g3;
    g3.add_node("a");
    g3.add_node("b");
    g3.add_node("c");

    g3.add_edge("a", "b");
    g3.add_edge("b", "c");
    g3.add_edge("c", "a");

    CHECK(!g3.order_from("a", &order, &error));
    CHECK_EQ(error, "cycle: a -> b -> c -> a");

    DepGraph g4;
    g4.add_node("a");
    g4.add_edge("a", "b");

    CHECK(!g4.order_from("a", &order, &error));
    CHECK_EQ(error, "missing: b (required by a)");
}

//Test 18 dependents
TEST(graph_dependents){
    DepGraph g;

    g.add_node("one");
    g.add_node("two");
    g.add_node("three");
    g.add_node("four");
    g.add_node("five");

    g.add_edge("two", "one");
    g.add_edge("three", "one");
    g.add_edge("five", "three");
    g.add_edge("four", "two");
    g.add_edge("one", "five");
    g.add_edge("one", "six");

    std::vector<std::string> result;

    result = g.dependents("one");

    CHECK_EQ(result,(std::vector<std::string>{"three", "two", "five", "four"}));
    CHECK_EQ(g.dependents("six"),(std::vector<std::string>{"one", "three", "two", "five", "four"}));
    CHECK(g.dependents("seven").empty());
}

//Test 19 empty searches check
TEST(index_empty){
    SkillIndex ix;

    CHECK(ix.search("one", 5).empty());

    ix.add(1, "one two");
    ix.add(2, "three four");

    CHECK(ix.search("five", 5).empty());
    CHECK(ix.search("one", 0).empty());
    CHECK(ix.search("", 5).empty());
}

//Test 20 word postings check
TEST(index_postings){
    SkillIndex ix;

    ix.add(1,"one one two");
    ix.add(2,"one three three");
    ix.add(3,"four");

    REQUIRE(ix.postings("one") != nullptr);
    REQUIRE(ix.postings("two") != nullptr);
    REQUIRE(ix.postings("three") != nullptr);

    CHECK_EQ(*ix.postings("one"),(std::vector<std::size_t>{1, 2}));
    CHECK_EQ(*ix.postings("two"),(std::vector<std::size_t>{1}));
    CHECK_EQ(*ix.postings("three"),(std::vector<std::size_t>{2}));
    CHECK_EQ(ix.word_count(), std::size_t{4});
    CHECK(ix.postings("five") == nullptr);


    //Compare index and linear times
    for(int n : {100, 1000, 5000}){
        SkillIndex index;
        std::vector<std::string> docs;

        for(int i = 0; i < n; i++){
            if(i % 10 == 0){
                docs.push_back("1");
            }
            else{
                docs.push_back("2");
            }
            index.add(i, docs.back());
        }
        auto start = std::chrono::steady_clock::now();

        for(int i = 0; i < 100; i++){
            index.search("1", 10);
        }
        auto middle = std::chrono::steady_clock::now();

        for(int i = 0; i < 100; i++){
            linear_search(docs, "1", 10);
        }
        auto end = std::chrono::steady_clock::now();
        std::cout << n << " documents\n";
        std::cout << "Index: " << std::chrono::duration<double, std::milli>(middle - start).count() / 100 << "\n";
        std::cout << "Linear: " << std::chrono::duration<double, std::milli>(end - middle).count() / 100 << "\n";
    }
}
int main(int argc, char** argv) { return mt::run_all(argc, argv); }
