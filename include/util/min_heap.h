// include/util/min_heap.h
//
// YOU IMPLEMENT (this whole file; it is a template, so the code lives in the
// header). Spec §4.1.
//
// A binary MIN-heap stored in an array (a std::vector), plus top_k(), which
// uses a size-k min-heap to pick the k largest items in O(n log k).
//
// Rules for this file:
//   * Write sift-up and sift-down yourself.
//   * Do NOT use std::priority_queue, std::make_heap / push_heap / pop_heap /
//     sort_heap, std::sort / stable_sort / partial_sort / nth_element, or
//     std::set / multiset / map / multimap (full list: spec §7.3).
//   * std::vector is fine as the storage array; std::swap, std::reverse and
//     std::pair are fine too.
//
// `Less` is a "less-than" function object, exactly like the one std::sort
// takes: less(a, b) is true when a should come before b. The heap keeps the
// SMALLEST element (by less) at the top.

#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T, typename Less = std::less<T>>
class MinHeap {
public:
    explicit MinHeap(Less less = Less()) : less_(std::move(less)) {}

    //Add value
    void push(T value){
        data_.push_back(value);
        std::size_t i = data_.size() - 1;

        //Move value in the heap
        while (i > 0){
            std::size_t parent = (i - 1) / 2;

            if(less_(data_[i], data_[parent])){
                std::swap(data_[i], data_[parent]);
                i = parent;
            }
            else{
                break;
            }
        }
    }

    //Find smallest element
    const T& top() const{
        if (data_.size() > 0){
            return data_[0];
        }
        else{
            throw std::out_of_range("Heap is empty");
        }
    }

    //Remove smallest element
    T pop() {
        if (empty()){
            throw std::out_of_range("Heap is empty");
        }
        T result = data_[0];

        //Move last value to front
        data_[0] = data_.back();
        data_.pop_back();
        std::size_t i = 0;

        while(i < data_.size()){
            std::size_t left = 2 * i + 1;
            std::size_t right = 2 * i + 2;
            std::size_t small = i;

            if(left < data_.size() && less_(data_[left], data_[small])){
                small = left;
            }
            if(right < data_.size() && less_(data_[right], data_[small])){
                small = right;
            }
            if(small == i){
                break;
            }
            std::swap(data_[i], data_[small]);
            i = small;
        }
        return result;
    }

    std::size_t size() const noexcept { return data_.size(); }
    bool        empty() const noexcept { return data_.empty(); }
    void        clear() noexcept { data_.clear(); }

private:
    std::vector<T> data_;
    Less           less_;
};

template <typename T, typename Less = std::less<T>>
std::vector<T> top_k(const std::vector<T>& items, std::size_t k, Less less = Less()) {

    if (k == 0 || items.empty()){
        return {};
    }

    MinHeap<T, Less> heap(less);
    std::vector<T> out;

    //Keep largest value
    for(std::size_t i = 0; i < items.size(); i++){
        if(heap.size() < k) {
            heap.push(items[i]);
        }
        else if(less(heap.top(), items[i])){
            heap.pop();
            heap.push(items[i]);
        }
    }

    //Put values into result
    while(!heap.empty()){
        out.push_back(heap.pop());
    }
    std::reverse(out.begin(), out.end());

    return out;
}