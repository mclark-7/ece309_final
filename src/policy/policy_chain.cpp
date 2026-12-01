// src/policy/policy_chain.cpp — YOU IMPLEMENT. Spec §5.3.

#include "policy/policy_chain.h"

#include <utility>

bool PolicyChain::add(std::unique_ptr<Policy> child) {
    if(child == nullptr){
        return false;
    }
    children_.push_back(std::move(child));

    return true;
}

std::size_t PolicyChain::size() const noexcept { return children_.size(); }

//Check the policys
Decision PolicyChain::evaluate(const CommandRequest& req) {
    if(children_.empty()){
        return Decision::deny("Empty chain", name());
    }
    Decision saved = Decision::allow("Allowed", name());

    for(const auto& child : children_){
        Decision result = child->evaluate(req);

        if(result.kind == Decision::Kind::Deny){
            return result;
        }

        if(result.kind == Decision::Kind::Ask &&
            saved.kind == Decision::Kind::Allow){
            saved = result;
        }
    }

    return saved;
}
