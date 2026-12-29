// =============================================================================
// DataForge Comprehensive Unit & Integration Test Suite (Pure C++ Zero-STL)
// Covers all 12 DSA Lab modules + End-to-End Multi-Domain Engine Verification
// =============================================================================

#include <iostream>
#include <cmath>
#include <string>

#include "../src/engine/DataForgeEngine.h"

using namespace dataforge;

static int gPassed = 0;
static int gFailed = 0;

#define ASSERT_TRUE(cond, msg)                                                     \
    do {                                                                           \
        if (cond) {                                                                \
            ++gPassed;                                                             \
        } else {                                                                   \
            ++gFailed;                                                             \
            std::cerr << "  [FAIL] " << msg << " (line " << __LINE__ << ")\n";     \
        }                                                                          \
    } while (0)

#define ASSERT_NEAR(a, b, eps, msg)                                                \
    ASSERT_TRUE(std::fabs((a) - (b)) <= (eps), msg)

static void testLab1And2_ModelsAndDynamicArray() {
    std::cout << "[TEST] Lab 1 & 2: DataModels & DynamicArray...\n";
    DynamicArray<double> arr;
    for (int i = 1; i <= 20; ++i) {
        arr.pushBack(static_cast<double>(i * 10));
    }
    ASSERT_TRUE(arr.size() == 20, "DynamicArray growth to 20 elements");
    ASSERT_NEAR(arr[0], 10.0, 1e-6, "First element is 10");
    ASSERT_NEAR(arr[19], 200.0, 1e-6, "Last element is 200");

    // Deep copy test
    DynamicArray<double> copy = arr;
    copy[0] = 999.0;
    ASSERT_NEAR(arr[0], 10.0, 1e-6, "Deep copy preserves original array");

    // Remove at index
    copy.removeAt(0);
    ASSERT_TRUE(copy.size() == 19, "removeAt reduces size by 1");
    ASSERT_NEAR(copy[0], 20.0, 1e-6, "removeAt shifts elements left");

    NumericStats st = computeNumericStats(arr);
    ASSERT_NEAR(st.sum, 2100.0, 1e-6, "Sum is 2100");
    ASSERT_NEAR(st.mean, 105.0, 1e-6, "Mean is 105");
    ASSERT_NEAR(st.minVal, 10.0, 1e-6, "Min is 10");
    ASSERT_NEAR(st.maxVal, 200.0, 1e-6, "Max is 200");
}

static void testLab3And4_AllSortingAndQuartiles() {
    std::cout << "[TEST] Lab 3 & 4: Bubble, Insertion, Selection, Merge, Quick Sort & IQR...\n";
    double raw[] = {42.5, 11.0, 99.1, 3.2, 18.7, 77.4, 3.2, 55.0, 29.9, 64.1};
    DynamicArray<double> base;
    for (size_t i = 0; i < 10; ++i) base.pushBack(raw[i]);

    DynamicArray<double> a1 = base; bubbleSort(a1);
    DynamicArray<double> a2 = base; insertionSort(a2);
    DynamicArray<double> a3 = base; selectionSort(a3);
    DynamicArray<double> a4 = base; mergeSort(a4);
    DynamicArray<double> a5 = base; quickSort(a5);

    ASSERT_TRUE(isSortedAscending(a1), "Bubble sort ascending");
    ASSERT_TRUE(isSortedAscending(a2), "Insertion sort ascending");
    ASSERT_TRUE(isSortedAscending(a3), "Selection sort ascending");
    ASSERT_TRUE(isSortedAscending(a4), "Merge sort ascending");
    ASSERT_TRUE(isSortedAscending(a5), "Quick sort ascending");

    for (size_t i = 0; i < 10; ++i) {
        ASSERT_NEAR(a1[i], a4[i], 1e-9, "Bubble matches Merge");
        ASSERT_NEAR(a4[i], a5[i], 1e-9, "Merge matches Quick");
    }

    // Median & Outlier detection
    DynamicArray<double> withSpike;
    double vals[] = {10, 12, 11, 13, 12, 14, 15, 11, 9999};
    for (size_t i = 0; i < 9; ++i) withSpike.pushBack(vals[i]);
    QuartileBounds qb = computeQuartileBounds(withSpike, 2.5);
    ASSERT_NEAR(qb.median, 12.0, 1e-6, "Median is 12.0");
    ASSERT_TRUE(9999.0 > qb.upperFence, "Extreme spike 9999 exceeds IQR upper fence");
}

static void testLab5_SinglyLinkedList() {
    std::cout << "[TEST] Lab 5: SinglyLinkedList ETL Pipeline...\n";
    SinglyLinkedList<std::string> list;
    list.pushBack("DEDUP");
    list.pushBack("IMPUTE");
    list.pushBack("CLIP");
    list.pushFront("VALIDATE");
    ASSERT_TRUE(list.size() == 4, "SinglyLinkedList size == 4");
    ASSERT_TRUE(list.removeValue("IMPUTE"), "Remove middle element succeeds");
    ASSERT_TRUE(list.size() == 3, "Size after removeValue == 3");
    ASSERT_TRUE(list.popFront(), "popFront succeeds");
    ASSERT_TRUE(list.size() == 2, "Size after popFront == 2");
}

static void testLab6_DoublyLinkedListUndoRedo() {
    std::cout << "[TEST] Lab 6: DoublyLinkedList Undo/Redo History...\n";
    DoublyLinkedListHistory<int> hist(10);
    hist.pushState("v1", 100);
    hist.pushState("v2", 200);
    hist.pushState("v3", 300);

    int val = 0;
    std::string lbl;
    ASSERT_TRUE(hist.canUndo(), "Can undo from v3");
    ASSERT_TRUE(hist.undo(val, lbl) && val == 200 && lbl == "v2", "Undo v3 -> v2");
    ASSERT_TRUE(hist.undo(val, lbl) && val == 100 && lbl == "v1", "Undo v2 -> v1");
    ASSERT_TRUE(!hist.canUndo(), "Cannot undo past v1");
    ASSERT_TRUE(hist.redo(val, lbl) && val == 200 && lbl == "v2", "Redo v1 -> v2");

    // Branching: new push prunes v3
    hist.pushState("v2_branch", 250);
    ASSERT_TRUE(!hist.canRedo(), "Push after undo prunes redo branch");
}

static void testLab7_CircularLinkedListWindow() {
    std::cout << "[TEST] Lab 7: CircularWindowList Rolling Moving Average...\n";
    CircularWindowList win(3);
    win.push("D1", 10.0);
    win.push("D2", 20.0);
    win.push("D3", 30.0);
    ASSERT_NEAR(win.movingAverage(), 20.0, 1e-6, "MA(3) of [10,20,30] == 20");

    // Overwrite oldest (D1 -> D4=40)
    win.push("D4", 40.0);
    ASSERT_TRUE(win.size() == 3, "Fixed window stays size 3");
    ASSERT_NEAR(win.movingAverage(), 30.0, 1e-6, "MA(3) of [20,30,40] == 30");

    double found = 0.0;
    ASSERT_TRUE(!win.searchByLabel("D1", found), "Evicted D1 no longer in window");
    ASSERT_TRUE(win.searchByLabel("D3", found) && std::fabs(found - 30.0) < 1e-6, "D3 found");
    ASSERT_TRUE(win.updateByLabel("D3", 60.0), "Update D3 -> 60");
    ASSERT_NEAR(win.movingAverage(), 40.0, 1e-6, "Updated MA(3) of [20,60,40] == 40");
}

static void testLab8_StacksAndExpressionEngine() {
    std::cout << "[TEST] Lab 8: ArrayStack, LinkedStack, Infix->Postfix/Prefix & Eval...\n";
    DynamicArray<VariableBinding> vars;
    vars.pushBack(VariableBinding("Price", 200.0));
    vars.pushBack(VariableBinding("ChangePct", 5.0));
    vars.pushBack(VariableBinding("Volatility", 19.0));

    std::string expr = "(Price * ChangePct) / (Volatility + 1)";
    auto tokens = ExpressionEngine::tokenize(expr);
    auto postfix = ExpressionEngine::infixToPostfix(tokens);
    auto prefix = ExpressionEngine::infixToPrefix(tokens);

    double postVal = ExpressionEngine::evaluatePostfix(postfix, vars);
    double preVal = ExpressionEngine::evaluatePrefix(prefix, vars);
    ASSERT_NEAR(postVal, 50.0, 1e-6, "Postfix evaluates (200 * 5) / (19 + 1) == 50");
    ASSERT_NEAR(preVal, 50.0, 1e-6, "Prefix evaluates identically to Postfix (50)");

    // Precedence & exponentiation test: 2 + 3 * 2 ^ 3 = 2 + 3 * 8 = 26
    auto t2 = ExpressionEngine::tokenize("2 + 3 * 2 ^ 3");
    double v2 = ExpressionEngine::evaluatePostfix(ExpressionEngine::infixToPostfix(t2), vars);
    ASSERT_NEAR(v2, 26.0, 1e-6, "Operator precedence & power 2 + 3 * 2 ^ 3 == 26");
}

static void testLab9_CircularAndPriorityQueues() {
    std::cout << "[TEST] Lab 9: CircularQueue & PriorityQueue...\n";
    CircularQueue<int> cq(3);
    cq.enqueueOverwrite(1);
    cq.enqueueOverwrite(2);
    cq.enqueueOverwrite(3);
    cq.enqueueOverwrite(4); // Overwrites 1
    int out = 0;
    ASSERT_TRUE(cq.dequeue(out) && out == 2, "CircularQueue oldest after wrap is 2");
    ASSERT_TRUE(cq.dequeue(out) && out == 3, "CircularQueue next is 3");
    ASSERT_TRUE(cq.dequeue(out) && out == 4, "CircularQueue last is 4");

    PriorityQueue<AnomalyAlert> pq;
    pq.enqueue(AnomalyAlert(0, "LOW", "S", "ok", 15.0, 10.0));
    pq.enqueue(AnomalyAlert(1, "CRIT", "S", "spike", 95.0, 500.0));
    pq.enqueue(AnomalyAlert(2, "MED", "S", "warn", 55.0, 100.0));

    AnomalyAlert a;
    ASSERT_TRUE(pq.dequeue(a) && a.label == "CRIT", "PriorityQueue dispatches CRIT first");
    ASSERT_TRUE(pq.dequeue(a) && a.label == "MED", "PriorityQueue dispatches MED second");
    ASSERT_TRUE(pq.dequeue(a) && a.label == "LOW", "PriorityQueue dispatches LOW third");
}

static void testLab10_BinaryTreeClassifier() {
    std::cout << "[TEST] Lab 10: BinaryTree Signal Classifier & Traversals...\n";
    SignalClassifierTree tree;
    tree.insertRule(50.0, "ELEVATED", "Watch");
    tree.insertRule(20.0, "LOW", "Safe");
    tree.insertRule(80.0, "CRITICAL", "Act");
    tree.insertRule(35.0, "MODERATE", "Normal");

    auto inOrd = tree.inOrder();
    ASSERT_TRUE(inOrd.size() == 4, "In-order traversal has 4 nodes");
    ASSERT_NEAR(inOrd[0].threshold, 20.0, 1e-6, "In-order sorted [0] == 20");
    ASSERT_NEAR(inOrd[3].threshold, 80.0, 1e-6, "In-order sorted [3] == 80");
    ASSERT_TRUE(tree.preOrder().size() == 4, "Pre-order traversal has 4 nodes");
    ASSERT_TRUE(tree.postOrder().size() == 4, "Post-order traversal has 4 nodes");
    ASSERT_TRUE(tree.findMinRiskRule().signalLabel == "LOW", "Min risk node is LOW");
    ASSERT_TRUE(tree.findMaxRiskRule().signalLabel == "CRITICAL", "Max risk node is CRITICAL");
    ASSERT_TRUE(tree.classify(65.0).signalLabel == "ELEVATED", "Classify 65 -> ELEVATED");
    ASSERT_TRUE(tree.classify(92.0).signalLabel == "CRITICAL", "Classify 92 -> CRITICAL");
}

static void testLab11_AVLTreeAndHeaps() {
    std::cout << "[TEST] Lab 11: AVLTree (LL/RR/LR/RL Rotations) & Min/Max Heaps...\n";
    AVLTree<double, int> avl;
    // Trigger RR, LL, LR, RL rotations
    double keys[] = {10, 20, 30, 5, 2, 15, 12, 25, 22, 40, 35, 18, 17};
    for (size_t i = 0; i < 13; ++i) {
        avl.insert(keys[i], static_cast<int>(i));
    }
    ASSERT_TRUE(avl.isBalanced(), "AVL tree remains strictly height-balanced");
    AVLRotationStats rot = avl.getRotationStats();
    ASSERT_TRUE(rot.total() > 0, "AVL performed self-balancing rotations");

    auto hits = avl.rangeQuery(12.0, 25.0);
    ASSERT_TRUE(hits.size() == 7, "AVL rangeQuery [12, 25] returns exact 7 keys");

    MaxHeap<double> maxH;
    MinHeap<double> minH;
    for (size_t i = 0; i < 13; ++i) {
        maxH.push(keys[i]);
        minH.push(keys[i]);
    }
    double topVal = 0.0;
    ASSERT_TRUE(maxH.pop(topVal) && std::fabs(topVal - 40.0) < 1e-6, "MaxHeap pops 40");
    ASSERT_TRUE(minH.pop(topVal) && std::fabs(topVal - 2.0) < 1e-6, "MinHeap pops 2");
}

static void testLab12_HashTablesAndGraph() {
    std::cout << "[TEST] Lab 12: HashTables (Chaining vs Linear Probing) & Graph (BFS/DFS)...\n";
    ChainingHashTable<int> chain(7);
    LinearProbingHashTable<int> probe(7);
    for (int i = 0; i < 20; ++i) {
        std::string k = "sector_" + std::to_string(i);
        chain.put(k, i * 10);
        probe.put(k, i * 10);
    }
    ASSERT_TRUE(chain.size() == 20 && probe.size() == 20, "Both hash tables store 20 items");
    ASSERT_TRUE(chain.get("sector_15") != nullptr && *chain.get("sector_15") == 150, "Chaining lookup");
    ASSERT_TRUE(probe.get("sector_15") != nullptr && *probe.get("sector_15") == 150, "Linear probing lookup");

    CorrelationGraph g;
    int a = g.addVertex("SYS", "Tech");
    int b = g.addVertex("TRG", "Tech");
    int c = g.addVertex("OGDC", "Energy");
    int d = g.addVertex("PPL", "Energy");
    g.addUndirectedEdge(a, b, 0.92);
    g.addUndirectedEdge(c, d, 0.95);

    auto bfsOrder = g.bfs(a);
    auto dfsOrder = g.dfs(c);
    auto clusters = g.findConnectedClusters();
    ASSERT_TRUE(bfsOrder.size() == 2, "BFS from SYS visits 2 nodes");
    ASSERT_TRUE(dfsOrder.size() == 2, "DFS from OGDC visits 2 nodes");
    ASSERT_TRUE(clusters.size() == 2, "Graph finds 2 distinct clusters");
}

static void testEndToEndIntegration() {
    std::cout << "[TEST] Integration: Multi-Domain CSV Load, AutoFix, Undo/Redo & Export...\n";
    DataForgeEngine engine;
    engine.profiler().setEnabled(false);

    std::string err;
    ASSERT_TRUE(engine.loadDataset("data/stocks_market.csv", err, false), "Load stocks_market.csv");
    ASSERT_TRUE(engine.dataset().domain == DomainType::STOCKS, "Auto-detect STOCKS domain");

    HealthReport before = engine.runDataDoctor(false);
    ASSERT_TRUE(before.duplicateRows >= 2, "Detects intentional duplicate stock rows");
    ASSERT_TRUE(before.missingCells >= 2, "Detects intentional null stock cells");
    ASSERT_TRUE(before.extremeSpikes >= 1, "Detects intentional extreme stock spike");

    size_t fixes = engine.runAutoFixPipeline(false);
    ASSERT_TRUE(fixes >= 5, "AutoFix applies deduplication, imputation, clipping, masking");

    HealthReport after = engine.runDataDoctor(false);
    ASSERT_TRUE(after.healthScore > before.healthScore, "Health score improves after AutoFix");
    ASSERT_TRUE(after.duplicateRows == 0 && after.missingCells == 0, "Zero duplicates & nulls after AutoFix");

    // Verify PII masking on BrokerAccountID
    int brkCol = engine.dataset().findColumnIndex("BrokerAccountID");
    ASSERT_TRUE(brkCol != -1 && engine.dataset().rows[0].getCell(brkCol).find("****") != std::string::npos,
                "Sensitive BrokerAccountID column is masked");

    // Verify Undo/Redo restores original row count
    size_t cleanedRows = engine.dataset().rowCount();
    std::string lbl;
    ASSERT_TRUE(engine.undo(lbl, false), "Undo AutoFix succeeds");
    ASSERT_TRUE(engine.dataset().rowCount() > cleanedRows, "Undo restores removed duplicate rows");
    ASSERT_TRUE(engine.redo(lbl, false), "Redo AutoFix succeeds");
    ASSERT_TRUE(engine.dataset().rowCount() == cleanedRows, "Redo reapplies cleaned dataset");

    // Verify Lahore AQI dataset loads & runs cleanly
    ASSERT_TRUE(engine.loadDataset("data/lahore_aqi.csv", err, false), "Load lahore_aqi.csv");
    ASSERT_TRUE(engine.dataset().domain == DomainType::WEATHER_AQI, "Auto-detect WEATHER_AQI domain");
    engine.runAutoFixPipeline(false);
    ASSERT_TRUE(engine.exportReports("exports/test_report.json", "exports/test_summary.txt", err),
                "Export report.json and summary.txt succeeds");
}

int main() {
    std::cout << "==============================================================\n";
    std::cout << "   DataForge Pure C++ (Zero-STL) Unit & Integration Tests\n";
    std::cout << "==============================================================\n";

    testLab1And2_ModelsAndDynamicArray();
    testLab3And4_AllSortingAndQuartiles();
    testLab5_SinglyLinkedList();
    testLab6_DoublyLinkedListUndoRedo();
    testLab7_CircularLinkedListWindow();
    testLab8_StacksAndExpressionEngine();
    testLab9_CircularAndPriorityQueues();
    testLab10_BinaryTreeClassifier();
    testLab11_AVLTreeAndHeaps();
    testLab12_HashTablesAndGraph();
    testEndToEndIntegration();

    std::cout << "==============================================================\n";
    std::cout << "   RESULTS: " << gPassed << " PASSED | " << gFailed << " FAILED\n";
    std::cout << "==============================================================\n";
    return (gFailed == 0) ? 0 : 1;
}

