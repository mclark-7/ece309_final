// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {

    ContextPlan plan;
    std::size_t total = 0;
    std::size_t i = 0;
    
    //Total tokens
    while(i < items.size()){
        total = total + items[i].tokens;
        i++;
    }

    plan.total_tokens = total;

    std::size_t recent = 0;

    if(keep_recent < items.size()){
        recent = items.size() - keep_recent;
    }
    MinHeap<std::pair<int, std::size_t>> heap;
    std::vector<bool> keep(items.size(), true);

    //Find what can be removed
    for(std::size_t i = 0; i < items.size(); i++){
        if(items[i].role != Role::System && items[i].pinned == false && i < recent){
            heap.push({drop_rank(items[i].role), i});
        }
    }

    //Remove till in budget
    while(!heap.empty()){
        if(total <= budget){
            break;
        }
        std::size_t i = heap.top().second;
        heap.pop();

        keep[i] = false;
        total = total - items[i].tokens;
    }
    plan.total_tokens = total;

//Save messages 
for(std::size_t i = 0; i < items.size(); i++){
    if (keep[i] == true){
        plan.keep.push_back(i);
    }
}
if(total > budget){
    plan.over_budget = true;
}
else{
    plan.over_budget = false;
}
return plan;
}
