# Final Project Design Log
**Author:** <Ayoub Musa> · 
**P2 code used:** <instructor reference> · 
**P3 code used:** <instructor reference>
**Tools used:** <Used ChatGPT to draft a reference for this design log, help explain the code, and assist with my ubuntu terminal. It also assisted with grammatical errors in my design log, generating graphs, and debugging my code.>

## 1. LRU cache: why get and put are O(1)

     The cache uses a hash map to find the node for a key and a doubly linked list to track the node that was used most recently. The head is the most recently used node and the tail is the next node. 

     If the list is A, B, C with A at the head and C at the tail, then on get(B), unlink() sets A->next = C and C->prev = A. Then push_front() sets B->prev = nullptr, B->next = A, A->prev = B, and head_ = B, which changes the order to B, A, C. 

     If my cache is full and the order is A ↔ B ↔ C, adding D kicks out C because it’s at the tail. I remove C from the map, set B->next = nullptr, and make B the new tail with tail_ = B. Then I delete C, add D to the map, and move D to the front. That sets D->prev = nullptr, D->next = A, A->prev = D, and head_ = D. If the cache only holds one item, removing it sets both head_ and tail_ to nullptr. When I add the replacement, both point to the new node.

     The hash map lets me find a node in O(1) on average. Once I have the node, I only need to change a few pointers, no matter how many items are in the cache. That’s why get() and put() are O(1) on average. With just a linked list, I’d have to walk through it to find the key.

## 2. Heap and top_k
     I used a min-heap to keep track of the best k items seen so far. When the heap is full, the smallest item I’m keeping is at the root. I then compare each new item to the root. If it’s larger, I remove the root and add the new item. The heap never holds more than k items, so each push/pop takes up to O(log k). Going through all n items takes O(n log k) for k>=2. At the end, I pop the items out and reverse them so the larger one comes first. 

     I tested this with 100,000 integers and k = 10. My top_k() took 54.4 ms and the full sort took 198.5 ms. Both gave me the same values. The heap saved time because it only had to keep track of the ten values needed. 

## 3. BST height
     When I inserted IDs 1 through 1000 in order, the tree had a height of 1000. When I shuffled those same IDs first, the height dropped to 25. With the IDs in order, each new ID is larger than the ones already there, so it keeps going right until it reaches the end. That makes the tree into a long chain. If find() is looking for the last ID, it can go through all 1,000 nodes, which gives it a worst case of O(n). I could use an AVL tree to keep it balanced even when the IDs come in order. 

## 4. Three colors in DFS

I use white for a node I haven’t visited, gray for a node I’m still exploring, and black for a node I’ve finished. If I reach a gray node again, I’ve gone back to a node on my current path, so there’s a cycle.

For example, say A needs B and C, and both B and C need D. I can go through B first and finish D. When I go through C and reach D again, it’s already black, so I can skip it. If I only checked whether I’d seen D before and treated that as a cycle, I’d flag a graph that loads just fine.
                 A (gray)
                  ↙    ↘
         B (gray)        C (white)
                  ↘    ↙
                 D (black)
## 5. Inverted index vs. linear scan

| documents | index (ms/query) | linear (ms/query) |
|---        |---               |---                |
| 100       |   0.125953       |  	3.846573        |
| 1,000     |   0.131909       |   36.774539       |
| 5,000     | 	0.130576        |   189.605838      |

In my test, the linear scan got slower as I added more documents because it had to go through every document and split it into words again for each search. The index went straight to the lists of documents that contained the search words. Those lists stayed the same size in my test, so the index stayed around 0.13 ms per query. If I searched for words that showed up in more documents, the index would have more matches to go through and score.

## 6. Threat model

     what does it NOT? (Hint: python3 is on the allowlist.) -->
     The default policy chain defends against whether a program is on the allowlist and whether a command contains any blocked patterns. Some programs need confirmation, and the rate limiter controls how many requests get sent through in a set time. A program like python3 can do things beyond what those checks look for, even though it's on the allowlist. My program logs the decision and only simulates what would run. 

## 7. What I would design differently

If I could design something differently, I'd use an AVL tree for the memory index. My test showed that inserting 1000 IDs in order left me with a tree height of 1000. Since the program assigns IDs in order, that is a pattern it would actually see. This means looking up a recent memory could mean going through most or all of the nodes. An AVL tree would use rotations after inserts and help keep the tree shallow. The problem with that is that it’s more complicated, and I would have to write more code to handle rotations. Along with that, I feel I could have used AI better for some of my debugging. I ran into an issue where memory_index.cpp had helper functions that I didn't declare in the header. The compiler gave me a long list of errors that I read through, and I thought the problem was a lot bigger than it actually was. Looking back, I could have used AI to diagnose the problem.