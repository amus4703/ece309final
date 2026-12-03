# Final Project Design Log
**Author:** <Ayoub Musa> · 
**P2 code used:** <instructor reference> · 
**P3 code used:** <instructor reference>
**Tools used:** <Used ChatGPT to draft a reference for this design log, help explain the code, and assist with my ubuntu terminal.It also assisted with grammattical errors in my design log and debugging my code.>

<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). -->
     The cache uses a hash map to find the node for a key and a doubly linked list to trach the node that was used most recently. The head is the most recently used node and the tail is the next node. 

     If the list is A,B,C with A at the head and C at the tail. ON get(b), unlink() sets A->next = C and C->prev = A. Then push_front() sets B->prev = nullptr, B->next = A, A->prev = B, and head_ = B which brings the order to be B, A, C. 

     If my cache is full and the order is A ↔ B ↔ C, adding D kicks out C because it’s at the tail. I remove C from the map, set B->next = nullptr, and make B the new tail with tail_ = B. Then I delete C, add D to the map, and move D to the front. That sets D->prev = nullptr, D->next = A, A->prev = D, and head_ = D. If the cache only holds one item, removing it sets both head_ and tail_ to nullptr. When I add the replacement, both point to the new node.

     The hash map lets me find a node in O(1) on average. Once I have the node, I only need to change a few pointers, no matter how many items are in the cache. That’s why get() and put() are O(1) on average. With just a linked list, I’d have to walk through it to find the key.

## 2. Heap and top_k
<!-- Why is top_k O(n log k)? One measurement against a full sort. -->

## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? -->

## 4. Three colors in DFS
<!-- Why gray and black must be different. Give a small graph where a
     visited/not-visited DFS would report a cycle that is not there. -->

## 5. Inverted index vs. linear scan
<!-- Your timing table at 100 / 1,000 / 5,000 documents, and what the trend
     shows. -->

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | | |
| 1,000 | | |
| 5,000 | | |

## 6. Threat model
<!-- 3–5 sentences: what does the default policy chain defend against, and
     what does it NOT? (Hint: python3 is on the allowlist.) -->

## 7. What I would design differently
