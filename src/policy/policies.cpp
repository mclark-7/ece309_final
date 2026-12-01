// src/policy/policies.cpp — YOU IMPLEMENT. Spec §5.2.

#include "policy/policies.h"

#include <utility>

//Store allowed programs
AllowlistPolicy::AllowlistPolicy(const std::vector<std::string>& programs) {
    for(std::size_t i = 0; i < programs.size(); i++){
        programs_.insert(programs[i]);
    }
}

//Check if allowed
Decision AllowlistPolicy::evaluate(const CommandRequest& req) {
    if(programs_.count(req.program) > 0){
        return Decision::allow("Program allowed", name());
    }
    else{
        return Decision::deny("Program not allowed", name());
    }
}


ArgumentPatternPolicy::ArgumentPatternPolicy(std::vector<std::string> patterns)
    : patterns_(std::move(patterns)) {}

//Check for blocked
Decision ArgumentPatternPolicy::evaluate(const CommandRequest& req) {
    std::string line = req.command_line();

    for(std::size_t i = 0; i < patterns_.size(); i++){
        if(!patterns_[i].empty() &&
            line.find(patterns_[i]) != std::string::npos){

            return Decision::deny("Blocked", name());
        }
    }

    return Decision::allow("Allowed", name());
}

//Store the needed programs
ConfirmPolicy::ConfirmPolicy(const std::vector<std::string>& programs) {
    for(std::size_t i = 0; i < programs.size(); i++){
        programs_.insert(programs[i]);
    }
}

//Check if confirmation is needed
Decision ConfirmPolicy::evaluate(const CommandRequest& req) {
    if(programs_.count(req.program) == 0){
        return Decision::allow("Allowed", name());
    }
    return Decision::ask("Confirmation needed", name());
}

RateLimitPolicy::RateLimitPolicy(std::size_t max_commands, double window_seconds, const Clock& clock)
    : max_(max_commands), window_(window_seconds), clock_(clock) {}

//Check if command limit hit
Decision RateLimitPolicy::evaluate(const CommandRequest& req) {
    (void)req;
    double curr = clock_.now_seconds();

    //Remove old times
    while(!times_.empty()){
        if(curr - times_.front() >= window_){
            times_.pop();
        }
        else{
            break;
        }
    }

    //Check the command limit
    if(times_.size() >= max_){
        return Decision::deny("Limit reached", name());
    }
    times_.push(curr);

    return Decision::allow("Allowed", name());
}

std::size_t RateLimitPolicy::tracked() const noexcept { return times_.size(); }
