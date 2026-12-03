// src/policy/policy_chain.cpp — YOU IMPLEMENT. Spec §5.3.

#include "policy/policy_chain.h"

#include <utility>

bool PolicyChain::add(std::unique_ptr<Policy> child) {
    if (!child) return false;
    children_.push_back(std::move(child));
    return true;
}

std::size_t PolicyChain::size() const noexcept { return children_.size(); }

Decision PolicyChain::evaluate(const CommandRequest& req) {
    using Kind = Decision::Kind;
    if (children_.empty()) return Decision::deny("no policies configured", name());

    Decision result = Decision::allow("all policies allow the command", name());
    for (const auto& child : children_) {
        Decision decision = child->evaluate(req);
        if (decision.kind == Kind::Deny) return decision;
        if (decision.kind == Kind::Ask && result.kind == Kind::Allow) {
            result = std::move(decision);
        }
    }
    return result;
}