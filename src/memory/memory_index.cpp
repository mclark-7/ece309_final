// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

//Deletes all nodes in tree
void MemoryIndex::deleteTree(Node* n){
    if (n != nullptr){
        deleteTree(n->left);
        deleteTree(n->right);
        delete n;
    }
}

//Finds height of tree
std::size_t MemoryIndex::height(const Node* n){
    if(n == nullptr){
        return 0;
    }
    std::size_t left =height(n->left);
    std::size_t right =height(n->right);

    if(left > right){
        return left + 1;
    }
    else{
        return right + 1;
    }
}

//Visits nodes in ascending order
void MemoryIndex::inOrder(const Node* n,const std::function<void(const MemoryRecord&)>& fn){
    if (n != nullptr){
        inOrder(n->left, fn);
        fn(n->rec);
        inOrder(n->right, fn);
    }
}

//Remove different types of nodes
MemoryIndex::Node* MemoryIndex::removeNode(
    Node* n, std::uint64_t id, bool* removed){

    if(n == nullptr){
        return nullptr;
    }

    if(id == n->rec.id){
        *removed = true;

        //No children
        if(n->left == nullptr && n->right == nullptr){
            delete n;
            return nullptr;
        }
        //Only right child
        if(n->left == nullptr){
            Node* child = n->right;
            delete n;
            return child;
        }
        //Only left child
        if(n->right == nullptr){
            Node* child = n->left;
            delete n;
            return child;
        }
        //Both sides
        Node* next = n->right;

        while(next->left != nullptr){
            next = next->left;
        }
        n->rec = next->rec;
        n->right = removeNode(n->right, next->rec.id, removed);
    }
    else if(id < n->rec.id){
        n->left = removeNode(n->left, id, removed);
    }
    else{
        n->right = removeNode(n->right, id, removed);
    }
    return n;
}

bool MemoryIndex::insert(MemoryRecord rec) {
    Node* curr = root_;
    Node* parent = nullptr;

    //Find correct node location
    while (curr != nullptr){
        parent = curr;

        if(rec.id == curr->rec.id){
            return false;
        }
        else if(rec.id < curr->rec.id){
            curr = curr->left;
        }
        else{
            curr = curr->right;
        }
    }
    Node* n = new Node{rec, nullptr, nullptr};

    //Add node
    if(parent == nullptr){
        root_ = n;
    }
    else if (rec.id < parent->rec.id){
        parent->left = n;
    }
    else{
        parent->right = n;
    }
    count_++;
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    Node* curr = root_;

    //Search for id
    while(curr != nullptr){

        if(id == curr->rec.id){
            return &curr->rec;
        }
        else if(id < curr->rec.id){
            curr = curr->left;
        }
        else{
            curr = curr->right;
        }
    }
    return nullptr;
}

MemoryIndex::~MemoryIndex(){
    clear();
}

bool MemoryIndex::remove(std::uint64_t id) {
    bool removed = false;
    root_ = removeNode(root_, id, &removed);

    if (removed == true){
        count_--;
    }
    return removed;
}

std::size_t MemoryIndex::size() const noexcept {return count_;}

std::size_t MemoryIndex::height() const{
    return height(root_);
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const{
    inOrder(root_, fn);
}

void MemoryIndex::clear(){
    deleteTree(root_);
    root_ = nullptr;
    count_ = 0;
}
