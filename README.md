## README Questions

### 1. Why is saving only keys not enough?
Keys are not enough to reconstruct the tree because we need to know which keys belong in the same node and which nodes are parents or children. Two unequal trees with different structure can contain the same keys.

### 2. How do you distinguish node types in serialization?
Each node is saved with a leaf flag (1 for leaf, 0 for internal).