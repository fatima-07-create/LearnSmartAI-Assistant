# LearnSmart: Member B (Quiz Analysis & Recommendations)

This folder holds Member B's part of the C++ engine, as set out in Technical Blueprint v4, Section 6. It covers the **BST, AVL Tree, Max Heap, and Graph**, plus the modules that use them: topic catalogue, quiz scoring, performance analysis, prerequisite checks, priority ranking, and recommendations.

## Folder layout

| Path | Contents |
|---|---|
| `src/bst.h/.cpp` | Binary Search Tree of quiz scores (duplicates allowed, range queries, deletion) |
| `src/avl_tree.h/.cpp` | AVL Tree topic catalogue (LL/RR/LR/RL rotations, logged for the Inspector) |
| `src/max_heap.h/.cpp` | Array max heap for revision priority (heapify up/down, build from array) |
| `src/graph.h/.cpp` | Directed prerequisite graph, adjacency list, BFS, DFS, prerequisite chain, cycle check |
| `src/performance.h/.cpp` | Attempt struct, quiz scoring, average, performance band, trend |
| `src/recommender.h/.cpp` | Prerequisite-aware recommendations that combine all of the above |
| `src/catalogue_loader.h/.cpp` | Reads `topics.csv` and `prerequisites.csv`, skipping bad rows with a warning |
| `src/demo_b.cpp` | Terminal demo of all of the above (no Streamlit needed) |
| `tests/` | One test file per structure, plus recommender end-to-end tests |
| `data/topics.csv`, `data/prerequisites.csv` | Sample catalogue: 9 topics, 9 prerequisite edges |
| `Makefile` | Builds the demo and all tests |

## Build and run

Run these from the project root, because the data paths are relative:

```
make test          # builds and runs all five test suites
./bin/demo_b       # terminal demo
```

Expected: BST 38, AVL 45, Heap 43, Graph 36, and Recommender 43 checks pass, with 0 failures. The build uses `-Wall -Wextra -pedantic` and produces no warnings.

## Where each requirement is met

| Blueprint requirement | Implementation |
|---|---|
| BST: index quiz scores, score-range queries | `BST::insert`, `BST::rangeQuery`, `BST::remove`, `findMin/Max`, `inorder`, `height`. Filled by `indexAttempts()`. |
| AVL Tree: balanced topic catalogue | `AVLTree::insert/remove/search`, `balanceFactor`, `lastRotations()` for the Inspector's LL/RR/LR/RL demo |
| Max Heap: rank topics by revision priority | `MaxHeap::insert`, `peekMax`, `extractMax`, `buildHeap`, `at()`, `isValidHeap()`. Priority = 100 − average. |
| Graph: prerequisites and what to study first | `Graph::addPrerequisite` (rejects cycles), `prerequisiteChain`, `bfs`, `dfs`, `adjacencyListText` |
| Recommendations use scores, progress, prerequisites | `Recommender::recommend()` |
| Performance bands and trends (Section 4) | `bandForAverage`, `summarizePerformance` (Strong/Good/Needs Improvement/Weak, Improving/Declining/Stable) |

Implementation rules from Section 2.2 are followed: all eight structures are hand-written with raw arrays and pointers (no STL container does a structure's job), `std::string` is used for text, and every class is non-copyable so ownership stays clear.

## How recommendations work

1. Compute each topic's average: total marks obtained ÷ total marks × 100, across all attempts.
2. Put every topic in the Max Heap with priority = 100 − average. Unattempted topics get a fixed priority of 50.
3. Take topics off the heap, highest priority first. Skip Strong topics.
4. For each topic, walk its full prerequisite chain in the Graph. Any prerequisite that is not Good or Strong (including unattempted ones) is recommended first, with a reason such as *"Your latest score is 35%, and this topic is a prerequisite for Stacks."*
5. Recommend the topic itself after its prerequisites. If it has no blockers, the reason comes from its own score and trend.
6. If there are no attempts at all, return an empty list so the UI can show the "take your first quiz" empty state.

## Decisions to agree with Member A before integration

- **Topic IDs are strings** (e.g. `avl_trees`), not integers. This keeps the CSVs readable and makes heap tie-breaking by ID simple. Update the blueprint's Section 8 if you agree.
- **Unattempted priority = 50.** The blueprint's formula needs an average, so I chose a middle value. This keeps unattempted topics below weak ones (priority 60+) but above strong ones (≤20).
- **Attempts must be passed in chronological order.** The trend uses the last two attempts for each topic.
- **Good counts as mastered** for prerequisite checks, as Section 4.3 describes.
- **Duplicate BST scores go to the right subtree.** `remove(score)` deletes one matching record.

## Interface for Member A and the Python bridge

These C++ functions are what `PROTOCOL.md` commands will call. The command names and response format still need to be agreed:

- `loadTopicsCsv`, `loadPrerequisitesCsv`: start-up loading (Section 8 files)
- `Recommender::recommend(attempts, limit)`: returns `Recommendation { topicId, topicName, reason, isPrerequisite }`
- `summarizePerformance(attempts, topicIds)`: powers the dashboard performance summary
- `scoreQuiz(answerKey, answers)`: returns score, total marks and percent for a submitted quiz
- Inspector support: `BST::inorder/rangeQuery/height`, `AVLTree::lastRotations/balanceFactor/height`, `MaxHeap::at/size/peekMax`, `Graph::adjacencyListText/bfs/dfs`

## Not yet done (Member B's remaining work)

- **Python UI:** the Quiz workflow page, the Learning Recommendations section, and the BST/AVL/Heap/Graph Inspector views in Streamlit. These depend on the engine bridge.
- **Learning support text:** loading `tutor_notes.csv` and `learning_resources.csv` into the recommendation output (summary, worked example, practice questions, resource links).
- **Question bank:** the share of `questions.csv` assigned to Member B (Blueprint Section 6.1).
- **PROTOCOL.md** entries for B's commands.
- **Test report** and **viva preparation** for the four structures.
