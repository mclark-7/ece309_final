# Final Project Design Log
**Author:** <Matt Clark> · **P2 code used:** <instructor reference> · **P3 code used:** <instructor reference>
**Tools used:** ChatGPT for debugging code, and explaining compiler errors.

## 1. LRU cache: why get and put are O(1)
To implement the LRU cache, an unordered map and a doubly linked list are used. The unordered map keeps track of the nodes with pointers. The head points to the most recently used, and the tail points to the least recently used. For get(), if the node we access is in the middle, we make its prev and next link with each other and set its prev and next to null. Then we make its next point to head and its next's prev point to it, and finally set it to be head. For put(), if cache size reaches capacity, the node at tail should be removed, so the prev of the tail becomes the tail and next is set to null, if there was only one node, set head and tail to null as well. Also set the removed node's prev and next to null, erase its key from unordered_map and delete the node. Then insert the node to map and add it to the head as what we did in get(). If there is no node in list, just set the new node to both head and tail. Average time complexity for both operations is O(1) since the unordered_map provides instant node searching and the only operation required is the reassignment of a handful of pointers.

## 2. Heap and top_k
The top_k function uses a min heap to keep track of the biggest k values. The heap only needs to store k elements. When a larger value is found, it replaces the smallest value in the heap. The heap updates take O(log k) time, then we go through all n values, which makes the time complexity O(n log k). When i tested the 100,000 random numbers with k being 10, top_k took 0.005859 seconds, while a full sort took 0.2557 secounds. This shows that using a heap is a lot more efficient when we only need a small amount of the largest values.

## 3. BST height
When I inserted the numbers 1 to 1000 in order, the BST had a height of 1000. When I shuffled the numbers before inserting them, the height was only 22. When inserting the numbers in order, the next number is always going to go to the right of the number; therefore, the height will be whatever the total number of numbers is. The tree no longer serves its purpose because it's acting as a linked list. This causes find() to have a worst-case time complexity of O(n). If it was a balanced tree, it could have been O(log n). Using an AVL tree would keep the tree balanced.

## 4. Three colors in DFS
The three colors white, gray, and black are different in DFS depending on the state they are in. White means the node has not been visited, gray means the node is currently being visited, and black means the node has previously been visited. The differences help determine whether there is a current cycle or not. If we get to the gray node that means there is a cycle, but if we are at a black node there is not a cycle. For example, If A connects to B and C, and B and C connect to D, there is no cycle. In a DFS traversal when we reach C, D will already be black, so if we didn't track this we could incorrectly say there is a cycle.
                              A
                           /     \ 
                          v       v
                          B       C
                           \     /
                            > D <

## 5. Inverted index vs. linear scan
| documents | index (ms/query) | linear (ms/query) |
|-----------|----------------- |-------------------|
| 100       |     0.066418     |      0.542413     |
| 1,000     |     0.368595     |      4.81118      |
| 5,000     |     1.03554      |      24.8527      |

The inverted index was faster than the linear search for all document sizes because it only looks at the documents that contain the word being searched for. As the number of documents increased, the linear search time increased a lot faster than the index search. Therefore, the index search is a lot more efficient through all three document sizes.

## 6. Threat model
The default policy chain helps stop the execution of commands that contain dangerous patterns or are not allowed. It also asks for permission before running certain programs while limiting the number of requests. Programs like Python 3 could still potentially run dangerous code if executed. The policy chain is meant for safety, although it doesn't protect against everything.

## 7. What I would design differently
If I were to do this project again, I would probably write more tests during the process of writing the code instead of doing a lot of them at the end. Instead of finding the errors way after I wrote the code I could have tested for them while I was writing the code. I should have focused on one data structure at a time. I could also have used more uncommon inputs to see how the code would react which could help me find bugs. By doing these things, I could have most likely saved a lot of time.