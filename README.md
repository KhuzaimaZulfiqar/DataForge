# DataForge — Multi-Domain Data Science & Analytics Engine

**Department of Computer Science — NASTP Institute of Information Technology**  
**Subject:** DSA Lab (Semester III, Fall 2025–2029) | **Submitted To:** Sir Daniyal Qadri  
**Team:** Khuzaima Zulfiqar (`f2025cs038`), Zia Ul Mustafa (`f2025cs047`), Zaman Madni (`f2025cs037`), Somaan Khan (`f2025cs049`)

---

## Overview

**DataForge** is a standalone, interactive in-memory data science and analytics engine written in **Pure C++ (Zero-STL containers/algorithms)**. It loads real-world CSV datasets across multiple domains (**Stock Market Analytics**, **Lahore Weather & Air Quality / AQI Telemetry**, and **Cleaned Scanned Reports**), diagnoses & fixes data defects, evaluates custom mathematical formulas, dispatches critical alerts, discovers correlation clusters, and displays live **X-Ray Mode** complexity (`Big-O`) alongside exact `<chrono>` execution timings.

Every single one of the **12 DSA Lab syllabus modules** is implemented from scratch in its own clean, single-responsibility header file under `src/ds/`.

---

## Architecture & Complete 12-Lab Syllabus Mapping

| Lab | Data Structure / Algorithm | Header File | Role in DataForge | Complexity |
|---:|---|---|---|---|
| **1** | OOP Classes & Structs | [`src/ds/DataModels.h`](src/ds/DataModels.h) | `DataRow`, `Column`, `Dataset`, `Token`, `AnomalyAlert`, `HealthReport` | `O(1)` access |
| **2** | Dynamic Arrays (`new[]`/`delete[]`) | [`src/ds/DynamicArray.h`](src/ds/DynamicArray.h) | Stores CSV tables & numeric series; manual resizing, min/max/sum/mean/stdDev | `O(1)` amortized push |
| **3** | Bubble, Insertion & Selection Sort | [`src/ds/BasicSorts.h`](src/ds/BasicSorts.h) | Benchmarked in live Sorting Race with comparison & swap telemetry | `O(n²)` |
| **4** | Merge Sort, Quick Sort & Mid/Median | [`src/ds/AdvancedSorts.h`](src/ds/AdvancedSorts.h) | High-speed sorting, mid-element median, Q1/Q3 quartiles & IQR outlier fences | `O(n log n)` |
| **5** | Singly Linked List | [`src/ds/SinglyLinkedList.h`](src/ds/SinglyLinkedList.h) | Sequential `AutoFix` ETL cleaning pipeline (`DEDUP -> IMPUTE -> CLIP -> MASK`) | `O(1)` append / `O(n)` run |
| **6** | Doubly Linked List | [`src/ds/DoublyLinkedList.h`](src/ds/DoublyLinkedList.h) | Bidirectional dataset state history powering instant `UNDO` / `REDO` | `O(1)` undo/redo |
| **7** | Circular Linked List | [`src/ds/CircularLinkedList.h`](src/ds/CircularLinkedList.h) | Fixed-size sliding/rolling window buffer for moving averages & updates | `O(1)` overwrite / `O(k)` MA |
| **8** | Array & Linked Stacks + Expressions | [`src/ds/Stack.h`](src/ds/Stack.h), [`src/ds/ExpressionEngine.h`](src/ds/ExpressionEngine.h) | Infix → Postfix & Prefix conversion + evaluator + What-If shock simulations | `O(L)` per formula |
| **9** | Circular Queue & Priority Queue | [`src/ds/CircularQueue.h`](src/ds/CircularQueue.h), [`src/ds/PriorityQueue.h`](src/ds/PriorityQueue.h) | Streaming row ingestion ring buffer + highest-severity alert dispatcher | `O(1)` stream / `O(log n)` alert |
| **10** | Binary Tree & Traversals | [`src/ds/BinaryTree.h`](src/ds/BinaryTree.h) | Rule-based signal classifier (In-Order, Pre-Order, Post-Order + Min/Max risk) | `O(h)` classify |
| **11** | AVL Tree & Min/Max Heaps | [`src/ds/AVLTree.h`](src/ds/AVLTree.h), [`src/ds/BinaryHeap.h`](src/ds/BinaryHeap.h) | Self-balancing index (tracks LL/RR/RL/LR rotations) for range queries + Top-K heaps | `O(log n + k)` / `O(k log n)` |
| **12** | Hash Tables & Graphs (BFS/DFS) | [`src/ds/HashTable.h`](src/ds/HashTable.h), [`src/ds/Graph.h`](src/ds/Graph.h) | Separate Chaining vs Linear Probing (`GROUPBY` & dedup) + correlation clusters | `O(1)` avg / `O(V + E)` |

---

## Build, Test & Run

### Windows (PowerShell)
```powershell
.\build.ps1
```

### Manual `g++` (Windows / Linux / macOS)
```bash
# Build CLI
g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/main.cpp -o bin/dataforge

# Build & run comprehensive 12-Lab Unit & Integration Test Suite
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/test_dataforge.cpp -o bin/test_dataforge
./bin/test_dataforge

# Run Interactive Console Mode
./bin/dataforge

# Run One-Shot Viva Demo + Generate Dashboard JSON
./bin/dataforge --demo data/stocks_market.csv
./bin/dataforge --demo data/lahore_aqi.csv
```

---

## Optional Extensions (Included)

1. **Dark-Mode Web Dashboard (`dashboard/index.html`)**
   - Open `dashboard/index.html` in any browser (works 100% offline).
   - Click **"Load exports/report.json"** after running DataForge export (Option 9 or `--demo`), or click **"Load Sample Report"** to explore sorting races, What-If sliders, clickable correlation graphs, and X-Ray telemetry.
2. **Secure OCR Report Bridge (`tools/ocr_bridge.py`)**
   - Converts scanned images (via local offline Tesseract CLI) or raw OCR text files into clean CSVs for DataForge C++.
   - **Secret Hygiene**: Never hardcode API keys. Copy `.env.example` to `.env` (which is excluded via `.gitignore`) if configuring optional external OCR keys. Test config safely with:
     ```bash
     python tools/ocr_bridge.py --check-config
     ```

---

## Educational Disclaimer

All stock-related power, momentum, volatility, and risk metrics generated by DataForge are **strictly for educational and algorithmic demonstration purposes** and do not constitute financial advice.

