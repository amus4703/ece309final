// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    ContextPlan plan;
    for (const ContextItem& item : items) plan.total_tokens += item.tokens;

    std::vector<bool> dropped(items.size(), false);
    if (plan.total_tokens > budget) {
        const std::size_t recent_start = items.size() - std::min(keep_recent, items.size());
        MinHeap<std::pair<int, std::size_t>> candidates;
        for (std::size_t index = 0; index < recent_start; ++index) {
            const ContextItem& item = items[index];
            if (!item.pinned && item.role != Role::System) {
                candidates.push({drop_rank(item.role), index});
            }
        }

        while (plan.total_tokens > budget && !candidates.empty()) {
            const std::size_t index = candidates.pop().second;
            dropped[index] = true;
            plan.total_tokens -= items[index].tokens;
        }
    }

    plan.keep.reserve(items.size());
    for (std::size_t index = 0; index < items.size(); ++index) {
        if (!dropped[index]) plan.keep.push_back(index);
    }
    plan.over_budget = plan.total_tokens > budget;
    return plan;
}
