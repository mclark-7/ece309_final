// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.
#include <algorithm>
#include "skills/dep_graph.h"

bool DepGraph::add_node(const std::string& name) {
    if(requires_.count(name) > 0){
        return false;
    }
    requires_[name] = std::vector<std::string>();

    return true;
}

//Connect nodes to graph
bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    if(has_node(from) == false){
        return false;
    }

    for(const std::string& edge : requires_[from]){
        if(edge == to){
            return false;
        }
    }
    requires_[from].push_back(to);
    required_by_[to].push_back(from);

    return true;
}

bool DepGraph::has_node(const std::string& name) const{
    return requires_.count(name) > 0;
}

std::size_t DepGraph::node_count() const noexcept{
    return requires_.size();
}

//Returns the requirement
const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    static const std::vector<std::string> empty;

    if(has_node(name) == false){
        return empty;
    }
    return requires_.at(name);
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    out->clear();

    //Check if starting node exists
    if(has_node(root) == false){
        *error = "unknown: " + root;
        return false;
    }
    std::unordered_map<std::string, int> color;
    std::vector<std::string> path;

    return dfs(root, color, path, out, error);
}

//Visit nodes to check for cycles
bool DepGraph::dfs(const std::string& node, std::unordered_map<std::string, int>& status,
                  std::vector<std::string>& path, std::vector<std::string>* out,
                  std::string* error) const {
    status[node] = 1;
    path.push_back(node);
    const std::vector<std::string>& need = requirements(node);

    for(std::size_t i = 0; i < need.size(); i++){
        std::string skill = need[i];

        if(!has_node(skill)){
            *error = "missing: " + skill + " (required by " + node + ")";
            return false;
        }
        if(status[skill] == 1){
            *error = "cycle: ";
            std::size_t j = 0;

            while(path[j] != skill){
                j++;
            }
            while(j < path.size()){
                *error += path[j] + " -> ";
                j++;
            }
            *error += skill;
            return false;
        }
        if(status[skill] == 0){
            if(dfs(skill, status, path, out, error) == false){
                return false;
            }
        }
    }
    status[node] = 2;
    path.pop_back();
    out->push_back(node);

    return true;
}
//Find specific skills
std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    std::vector<std::string> result;
    std::vector<std::string> curr;
    std::unordered_map<std::string, bool> used;

    curr.push_back(name);
    used[name] = true;

    while(!curr.empty()){
        std::vector<std::string> next;

        std::size_t i = 0;

        while(i < curr.size()){
            if (required_by_.count(curr[i]) > 0){
                const std::vector<std::string>& skills = required_by_.at(curr[i]);
                std::size_t j = 0;

                while(j < skills.size()){

                    if (used[skills[j]] == false){
                        used[skills[j]] = true;
                        next.push_back(skills[j]);
                    }
                    j++;
                }
            }
            i++;
        }
        std::sort(next.begin(), next.end());

        for(std::size_t k = 0; k < next.size(); k++){
            result.push_back(next[k]);
        }
        curr = next;
    }
    return result;
}

