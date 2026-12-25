# Live Event Targeting Optimization (Solution 3) Scale Test Plan

This test plan provides a **streamlined, practical, and production-aligned validation strategy** to benchmark the **Legacy Baseline (OFF State via `v2.py`)** against the **Solution 3 Optimization (ON State via `v3.py`)**.

---

## 1. Scope Streamlining Rationale

Older reports (`performancereport.md`) contained 15+ permutations across single identifiers, lower-priority vendors, and arbitrary log-commented builds. For our current verification, we eliminate redundant micro-variations and focus on **5 core scenarios** that directly validate the architecture in `optimisation.md`:

| # | Scenario | Deals | Mode | Multi-Vendor | High Card Size | Purpose |
|---|---|---|---|---|---|---|
| **1** | **Primary Release Candidate (Mode 33)** | **100 & 500** | `select_few` (33) | `false` (MV=0) | 10,000 | **Core Production Path**: Vendor in MVFT + Bitmaps for 5 identifiers. |
| **2** | **Select All Fast Path (Mode 17)** | **500** | `select_all` (17) | `false` (MV=0) | 10,000 | **Early Filtering Path**: Verifies deals filter cleanly at MVFT before HC evaluation. |
| **3** | **Production Mixed Inventory (Combined)** | **500** | `combined` (17+33) | `false` (MV=0) | 10,000 | **Realistic Production Load**: 50% broad deals + 50% granular deals. |
| **4** | **High Cardinality Stress Test** | **500** | `select_few` (33) | `false` (MV=0) | **100,000** | **Extreme Scale**: Proves Bitmap O(1) lookup beats legacy O(N) loop scan. |
| **5** | **Multi-Vendor Verification** | **100** | `select_few` (33) | `true` (MV=1) | 10,000 | **Multi-Vendor Scalability**: Validates dual vendor lookup. |

---

## 2. Standard Execution Protocol

For **every scenario**, execution follows a strict 2-phase lifecycle:
1. **Setup Phase (`dealv2` / `dealv3`):** Teardown old deals, update control parameter (`LIVE_EVENT_OPTIMIZATION`), create deals, and **sync datastores (`DS_REFRESH=true`)** so AdServer memory loads DS `[300, 29, 93, 107]`.
2. **Traffic Execution Phase (`adsv2` / `adsv3`):** Fire 500 HTTP requests across parallel threads to record timing.

> **Common Variables Used:**
> * Workspace: `/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST`
> * Script Path: `testcase/video/content/content_obj_exclude_targeting/scale_testing`

---

## 3. Step-by-Step Test Scenarios

---

### Scenario 1: Primary Release Candidate — Select Few (Mode 33, MV=0)
* **Objective:** Benchmark the primary production flow where deals require both a vendor match and an identifier match (Category, League, Team1, Team2, PMCID).
* **Why it is relevant:** As noted in Section 2 of `performancereport.md`, Mode 33 MV=0 is our release candidate. Under Solution 3, vendor matching is offloaded to MVFT and identifiers are resolved through the Bitmap reverse index.
* **Execution Scale:** Run at **100 deals** (baseline) and **500 deals** (peak scale).

#### A. Run at 100 Deals

##### Feature OFF (v2 - Legacy Baseline)
```bash
# 1. Setup 100 deals & sync DS
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=100 LIVE_EVENT_RUN_TYPE=select_few ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s

# 2. Fire 500 requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s
```

##### Feature ON (v3 - Solution 3 Optimized)
```bash
# 1. Setup 100 deals & sync DS
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=100 LIVE_EVENT_RUN_TYPE=select_few ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s

# 2. Fire 500 requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s
```

---

#### B. Run at 500 Deals

##### Feature OFF (v2 - Legacy Baseline)
```bash
# 1. Setup 500 deals & sync DS
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=select_few ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s

# 2. Fire 500 requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s
```

##### Feature ON (v3 - Solution 3 Optimized)
```bash
# 1. Setup 500 deals & sync DS
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=select_few ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s

# 2. Fire 500 requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s
```

---

### Scenario 2: Select All Fast Path (Mode 17, 500 Deals, MV=0)
* **Objective:** Validate that deals configured with Select All semantics (Mode 17) filter early at the Fast Targeting (MVFT) gate when vendors do not match, without entering the high-cardinality loop.
* **Why it is relevant:** Proves the primary CPU reduction hypothesis: non-matching vendor deals never reach high-cardinality scanning in Solution 3.

#### Feature OFF (v2)
```bash
# 1. Setup 500 Select All deals
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=select_all ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s
```

#### Feature ON (v3)
```bash
# 1. Setup 500 Select All deals
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=select_all ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s
```

---

### Scenario 3: Mixed Inventory — Combined (50% Mode 17 + 50% Mode 33, 500 Deals, MV=0)
* **Objective:** Measure overall AdServer evaluation time under a balanced, heterogeneous workload (250 deals of Mode 17 and 250 deals of Mode 33).
* **Why it is relevant:** Mirrors typical production traffic where buyers configure a mix of broad brand awareness deals (Select All) and sports-specific deals (Select Few).

#### Feature OFF (v2)
```bash
# 1. Setup 500 Combined deals
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=combined ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s
```

#### Feature ON (v3)
```bash
# 1. Setup 500 Combined deals
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=combined ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s
```

---

### Scenario 4: High-Cardinality Stress Test (100K Values, Mode 33, 500 Deals)
* **Objective:** Push the identifier list size to **100,000 values** per deal and measure evaluator build time, memory usage, and request-time latency.
* **Why it is relevant:** In the legacy design, each candidate deal had to linearly scan through large lists. In Solution 3, request identifiers perform an \(O(1)\) hash lookup into pre-allocated 64-bit word bitmaps, preventing high-cardinality degradation.

#### Feature OFF (v2)
```bash
# 1. Setup 500 deals with 100k HC values
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=select_few HIGH_SCALE_TARGETING_NO_OF_VALUES=100000 ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s
```

#### Feature ON (v3)
```bash
# 1. Setup 500 deals with 100k HC values
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=500 LIVE_EVENT_RUN_TYPE=select_few HIGH_SCALE_TARGETING_NO_OF_VALUES=100000 ENABLE_MULTI_VENDOR=false \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s
```

---

### Scenario 5: Multi-Vendor Compatibility (Mode 33, 100 Deals, MV=1)
* **Objective:** Validate behavior when multiple vendors (`LE_VENDOR` and `LE_VENDOR_2`) exist in the system and deals match on the secondary vendor.
* **Why it is relevant:** Ensures Solution 3 maintains matched-vendor priority resolution for billing and does not regress in latency when handling multi-vendor requests.

#### Feature OFF (v2)
```bash
# 1. Setup 100 Multi-vendor deals
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=100 LIVE_EVENT_RUN_TYPE=select_few ENABLE_MULTI_VENDOR=true \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v2.py::test_scale_live_events_targeting" -s
```

#### Feature ON (v3)
```bash
# 1. Setup 100 Multi-vendor deals
cd /var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST/testcase/video/content/content_obj_exclude_targeting/scale_testing && \
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=true NUMBER_OF_DEALS=100 LIVE_EVENT_RUN_TYPE=select_few ENABLE_MULTI_VENDOR=true \
EXECUTE_ADS_REQ=false DS_REFRESH=true RESTART_ADS=false \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s

# 2. Fire requests
PYTHONPATH=/var/lib/jenkins/workspace/COT_CONTAINS_SCALE_TEST \
DEAL_SETUP=false EXECUTE_ADS_REQ=true DS_REFRESH=false RESTART_ADS=false \
ADSERVER_REQ_EXECUTION_COUNT=500 NUMBER_OF_PARALLEL_EXECUTION_THREADS=5 \
pytest "scale_test_for_live_events_v3.py::test_scale_live_events_targeting" -s
```

---

## 4. Metrics to Capture & Final Report Template

For each scenario, capture the following numbers from your AdServer benchmark logs or deal stats du>mps:

| Metric | Measurement Unit | Extraction Source | Description |
|---|---|---|---|
| **Deal-by-Deal (DBD) Loop Latency** | `nanoseconds` (ns) / `ms` | Deal Evaluation Stats / Logger | Time spent evaluating candidate deals in the loop. |
| **Total Deal Evaluation Time per Imp** | `nanoseconds` (ns) / `ms` | Deal Evaluation Stats / Logger | End-to-end deal matching time per ad request. |
| **Average Nginx/Servlet Latency** | `microseconds` (µs) / `ms` | Nginx access log / HTTP timing | Outer request processing roundtrip time. |
| **Evaluator Build & Reload Time** | `seconds` | AdServer reload log | Time taken during `update_global_ds` to build memory structures. |
| **Clearance Match Count** | Count / `%` | Deal logs / Tracker | Validates functional parity (exact 60% clearance target). |

### Comparison Points for the Final Report

1. **CPU & Loop Latency Reduction:**
   * **Select All (Mode 17):** Expect **~80–90% reduction** in loop time because non-matching vendor deals fail at the early MVFT gate.
   * **Select Few (Mode 33):** Expect **~30–50% reduction** in loop cost due to \(O(1)\) Bitmap word testing instead of scanning high-cardinality arrays.
2. **Linear Scaling Behavior:**
   * Compare 100 deals vs. 500 deals. Check that evaluation time scales with bounded linearity (\(O(n)\) with smaller slope) rather than exponential growth.
3. **100K High-Cardinality Invariance:**
   * Verify that in Feature ON (v3), latency at 100k values remains comparable to 10k values, whereas Feature OFF (v2) shows measurable degradation.
4. **Functional Correctness Invariant:**
   * Verify that **zero deal mismatches** occur between OFF and ON: the same clearing deals must clear, and the same filtered deals must fail.