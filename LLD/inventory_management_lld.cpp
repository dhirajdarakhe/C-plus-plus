/*
===============================================================================
  LLD : INVENTORY MANAGEMENT SYSTEM        (Flipkart interview practice)
  Build : g++ -std=c++17 -pthread inventory_management_lld.cpp -o inv && ./inv
===============================================================================

1. PROBLEM STATEMENT
--------------------
Design an inventory system for an e-commerce company. Stock of a product is
kept in one or more warehouses. While a customer is paying, the units must be
BLOCKED so that nobody else can buy them.

Functional requirements
  F1. createProduct(productId, name, category)
  F2. addStock(productId, warehouseId, quantity)
  F3. getInventory(productId)          -> units available to sell
  F4. blockInventory(orderId, productId, quantity)
  F5. confirmOrder(orderId)            -> payment success, stock leaves
  F6. cancelOrder(orderId)             -> stock becomes available again
  F7. A block expires automatically after a timeout (TTL)
  F8. Send an alert when stock of a product becomes low

Non-functional requirements
  N1. Thread safe: never sell more than we have (no overselling)
  N2. Orders for different products should not wait on one stock lock
  N3. Easy to change the warehouse selection rule

Assumptions (say these aloud in the interview)
  - In-memory storage, single process
  - One order = one product
  - An order may be split across warehouses
  - orderId is unique and can be used only once

2. CORE ENTITIES
----------------
  Product      : id, name, category
  Stock        : available, blocked   (per product, per warehouse)
  Reservation  : orderId, productId, allocations, status, expiry
  Allocation   : warehouseId, quantity

3. DESIGN PATTERNS
------------------
  Strategy   : AllocationStrategy  -> which warehouse gives the stock
  Observer   : StockObserver       -> low stock alert
  Factory    : ProductFactory      -> validated product creation
  Repository : ReservationRepo     -> hides how orders are stored
  Facade     : InventoryService    -> one simple entry point for the client
  (Clock is injected so that expiry can be tested without sleeping.)

4. CLASS DIAGRAM
----------------

                          +----------------------+
              Client ---->|   InventoryService   |  (Facade)
                          +----------------------+
                             :    :     :     :
          ...................:    :     :     :....................
          :                  .....:     :.....                   :
          v                  v                v                  v
  +---------------+  +----------------+  +-------------+  +---------------+
  |  ProductEntry |  |ReservationRepo |  | <<iface>>   |  |  <<iface>>    |
  |---------------|  |----------------|  | Allocation  |  | StockObserver |
  | Product       |  | Reservation[*] |  | Strategy    |  +---------------+
  | mutex         |  | mutex          |  +-------------+          ^
  | Stock[*]      |  +----------------+         ^                 :
  +---------------+                             :                 :
          ^                              +--------------+  +---------------+
          :                              | MostStock    |  | LowStockAlert |
  +----------------+                     | First        |  +---------------+
  | ProductFactory |                     | LowestIdFirst|
  +----------------+                     +--------------+

5. ORDER STATE DIAGRAM
----------------------

     block()                  stock found
    ---------> [PENDING] ....................> [BLOCKED]
                   :                            :  :  :
                   : no stock                   :  :  :.....> [CONFIRMED]
                   v                            :  :           confirm()
               (removed)                        :  :
                                                :  :........> [CANCELLED]
                                                :              cancel()
                                                :
                                                :...........> [EXPIRED]
                                                               TTL over

6. SEQUENCE DIAGRAM : block -> confirm
--------------------------------------

  Client          InventoryService       ReservationRepo       ProductEntry
    :                    :                      :                    :
    :---block()--------->:                      :                    :
    :                    :---create PENDING---->:                    :
    :                    :---lock, allocate, available -> blocked--->:
    :                    :---mark BLOCKED------>:                    :
    :<------true---------:                      :                    :
    :                    :                      :                    :
    :---confirm()------->:                      :                    :
    :                    :--BLOCKED->CONFIRMED->:                    :
    :                    :---lock, reduce blocked------------------->:
    :<------true---------:                      :                    :

7. CONCURRENCY IDEA
-------------------
  - catalog   : shared_mutex (many readers, rare writers)
  - each SKU  : its own mutex, so check + block is one atomic step
  - repo      : its own mutex; a status change is compare-and-set, so only
                ONE of confirm / cancel / expire can win for an order
  - No thread holds two of the SKU / repo locks together -> no deadlock
===============================================================================
*/

#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;

// ============================ CLOCK =========================================
struct Clock {
    virtual ~Clock() = default;
    virtual long long now() const = 0;          // seconds
};

struct SystemClock : Clock {
    long long now() const override {
        using namespace chrono;
        return duration_cast<seconds>(steady_clock::now().time_since_epoch()).count();
    }
};

struct FakeClock : Clock {                      // for demo and tests
    atomic<long long> t{0};
    long long now() const override { return t; }
};

// ============================ ENTITIES ======================================
enum class Category { ELECTRONICS, FASHION, GROCERY };
enum class Status { PENDING, BLOCKED, CONFIRMED, CANCELLED, EXPIRED };

struct Product {
    string id;
    string name;
    Category category;
};

struct Stock {
    int available = 0;
    int blocked = 0;
};

struct Allocation {
    string warehouseId;
    int quantity;
};

struct Reservation {
    string orderId;
    string productId;
    vector<Allocation> allocations;
    Status status = Status::PENDING;
    long long expiresAt = 0;
};

using WarehouseStock = map<string, Stock>;      // warehouseId -> Stock

struct ProductEntry {
    Product product;
    WarehouseStock stock;
    mutable mutex m;                            // guards stock
    explicit ProductEntry(Product p) : product(move(p)) {}

    int totalAvailableLocked() const {          // caller must hold m
        int sum = 0;
        for (const auto& kv : stock) sum += kv.second.available;
        return sum;
    }
};

// ============================ FACTORY =======================================
struct ProductFactory {
    static shared_ptr<ProductEntry> create(const string& id, const string& name,
                                           Category c) {
        if (id.empty() || name.empty())
            throw invalid_argument("product id and name are required");
        return make_shared<ProductEntry>(Product{id, name, c});
    }
};

// ============================ STRATEGY ======================================
struct AllocationStrategy {
    virtual ~AllocationStrategy() = default;
    // Returns an empty vector if the full quantity cannot be served.
    virtual vector<Allocation> allocate(const WarehouseStock& stock, int qty) const = 0;
protected:
    static vector<Allocation> take(const vector<pair<string, int>>& order, int qty) {
        vector<Allocation> result;
        for (const auto& [warehouse, available] : order) {
            int n = min(qty, available);
            if (n > 0) {
                result.push_back({warehouse, n});
                qty -= n;
            }
            if (qty == 0) return result;
        }
        return {};                              // all or nothing
    }
};

struct LowestIdFirst : AllocationStrategy {
    vector<Allocation> allocate(const WarehouseStock& stock, int qty) const override {
        vector<pair<string, int>> order;
        for (const auto& [id, s] : stock) order.push_back({id, s.available});
        return take(order, qty);
    }
};

struct MostStockFirst : AllocationStrategy {    // tends to reduce splitting
    vector<Allocation> allocate(const WarehouseStock& stock, int qty) const override {
        vector<pair<string, int>> order;
        for (const auto& [id, s] : stock) order.push_back({id, s.available});
        stable_sort(order.begin(), order.end(),
                    [](const auto& a, const auto& b) { return a.second > b.second; });
        return take(order, qty);
    }
};

// ============================ OBSERVER ======================================
struct StockObserver {
    virtual ~StockObserver() = default;
    virtual void onStockChange(const string& productId, int available) = 0;
};

class LowStockAlert : public StockObserver {
    int threshold;
    mutex m;
public:
    explicit LowStockAlert(int t) : threshold(t) {}
    void onStockChange(const string& productId, int available) override {
        if (available > threshold) return;
        lock_guard<mutex> lock(m);
        cout << "  [ALERT] low stock: " << productId << " = " << available << "\n";
    }
};

// ============================ REPOSITORY ====================================
class ReservationRepo {
    unordered_map<string, Reservation> data;
    mutex m;
public:
    bool createPending(const string& orderId, const string& productId) {
        lock_guard<mutex> lock(m);
        Reservation r;
        r.orderId = orderId;
        r.productId = productId;
        return data.emplace(orderId, r).second; // false if duplicate
    }

    void markBlocked(const string& orderId, vector<Allocation> a, long long expiry) {
        lock_guard<mutex> lock(m);
        Reservation& r = data.at(orderId);
        r.allocations = move(a);
        r.expiresAt = expiry;
        r.status = Status::BLOCKED;
    }

    void remove(const string& orderId) {
        lock_guard<mutex> lock(m);
        data.erase(orderId);
    }

    // Compare-and-set: moves BLOCKED -> target exactly once.
    // An expired block can only become EXPIRED.
    optional<Reservation> close(const string& orderId, Status target, long long now) {
        lock_guard<mutex> lock(m);
        auto it = data.find(orderId);
        if (it == data.end() || it->second.status != Status::BLOCKED) return nullptr;
        bool expired = now >= it->second.expiresAt;
        it->second.status = expired ? Status::EXPIRED : target;
        return it->second;
    }

    vector<string> expiredOrders(long long now) {
        lock_guard<mutex> lock(m);
        vector<string> ids;
        for (const auto& [id, r] : data)
            if (r.status == Status::BLOCKED && now >= r.expiresAt) ids.push_back(id);
        return ids;
    }
};

// ============================ FACADE / SERVICE ==============================
class InventoryService {
    unordered_map<string, shared_ptr<ProductEntry>> catalog;
    mutable shared_mutex catalogMutex;
    ReservationRepo repo;
    shared_ptr<AllocationStrategy> strategy;
    shared_ptr<Clock> clock;
    vector<shared_ptr<StockObserver>> observers;    // register at startup only
    long long ttl;

    shared_ptr<ProductEntry> find(const string& productId) const {
        shared_lock<shared_mutex> lock(catalogMutex);
        auto it = catalog.find(productId);
        return it == catalog.end() ? nullptr : it->second;
    }

    void notify(const string& productId, int available) {  // called without locks
        for (auto& o : observers) o->onStockChange(productId, available);
    }

    // Move blocked units either out of the system (sold) or back to available.
    void settle(const Reservation& r) {
        auto entry = find(r.productId);
        lock_guard<mutex> lock(entry->m);
        for (const auto& a : r.allocations) {
            Stock& s = entry->stock[a.warehouseId];
            s.blocked -= a.quantity;
            if (r.status != Status::CONFIRMED) s.available += a.quantity;
        }
    }

    bool closeOrder(const string& orderId, Status target) {
        auto r = repo.close(orderId, target, clock->now());
        if (!r) return false;
        settle(*r);
        return r->status == target;
    }

public:
    InventoryService(shared_ptr<AllocationStrategy> s, shared_ptr<Clock> c,
                     long long ttlSeconds)
        : strategy(move(s)), clock(move(c)), ttl(ttlSeconds) {}

    void addObserver(shared_ptr<StockObserver> o) { observers.push_back(move(o)); }

    bool createProduct(const string& id, const string& name, Category c) {
        auto entry = ProductFactory::create(id, name, c);
        unique_lock<shared_mutex> lock(catalogMutex);
        return catalog.emplace(id, entry).second;
    }

    bool addStock(const string& productId, const string& warehouseId, int qty) {
        auto entry = find(productId);
        if (!entry || qty <= 0) return false;
        lock_guard<mutex> lock(entry->m);
        entry->stock[warehouseId].available += qty;
        return true;
    }

    int getInventory(const string& productId) {
        releaseExpired();
        auto entry = find(productId);
        if (!entry) return 0;
        lock_guard<mutex> lock(entry->m);
        return entry->totalAvailableLocked();
    }

    bool blockInventory(const string& orderId, const string& productId, int qty) {
        releaseExpired();
        auto entry = find(productId);
        if (!entry || qty <= 0) return false;
        if (!repo.createPending(orderId, productId)) return false;

        vector<Allocation> plan;
        int left = 0;
        {
            lock_guard<mutex> lock(entry->m);   // check + block is atomic
            plan = strategy->allocate(entry->stock, qty);
            for (const auto& a : plan) {
                entry->stock[a.warehouseId].available -= a.quantity;
                entry->stock[a.warehouseId].blocked += a.quantity;
            }
            left = entry->totalAvailableLocked();
        }
        if (plan.empty()) {
            repo.remove(orderId);
            return false;
        }
        repo.markBlocked(orderId, plan, clock->now() + ttl);
        notify(productId, left);
        return true;
    }

    bool confirmOrder(const string& orderId) { return closeOrder(orderId, Status::CONFIRMED); }
    bool cancelOrder(const string& orderId)  { return closeOrder(orderId, Status::CANCELLED); }

    // Lazy expiry. In production, also call this from a background job.
    void releaseExpired() {
        for (const auto& id : repo.expiredOrders(clock->now()))
            closeOrder(id, Status::EXPIRED);
    }
};

// ============================ DRIVER ========================================
static void check(const string& what, bool ok) {
    cout << (ok ? "PASS  " : "FAIL  ") << what << "\n";
}

int main() {
    auto clock = make_shared<FakeClock>();
    InventoryService service(make_shared<MostStockFirst>(), clock, 300);
    service.addObserver(make_shared<LowStockAlert>(2));

    service.createProduct("P1", "iPhone", Category::ELECTRONICS);
    service.addStock("P1", "BLR", 6);
    service.addStock("P1", "MUM", 4);
    check("initial stock is 10", service.getInventory("P1") == 10);

    check("O1 blocks 7 (split across warehouses)", service.blockInventory("O1", "P1", 7));
    check("available is 3", service.getInventory("P1") == 3);
    check("O2 cannot block 5", !service.blockInventory("O2", "P1", 5));
    check("duplicate order id rejected", !service.blockInventory("O1", "P1", 1));

    check("O1 confirmed", service.confirmOrder("O1"));
    check("O1 cannot be cancelled after confirm", !service.cancelOrder("O1"));

    check("O3 blocks 2", service.blockInventory("O3", "P1", 2));
    check("O3 cancelled", service.cancelOrder("O3"));
    check("available back to 3", service.getInventory("P1") == 3);

    check("O4 blocks 3", service.blockInventory("O4", "P1", 3));
    clock->t = 301;                                     // TTL over
    check("O4 cannot confirm after expiry", !service.confirmOrder("O4"));
    check("expired stock released", service.getInventory("P1") == 3);

    // Concurrency: 20 buyers, only 3 units left
    atomic<int> success{0};
    vector<thread> buyers;
    for (int i = 0; i < 20; ++i)
        buyers.emplace_back([&service, &success, i] {
            if (service.blockInventory("T" + to_string(i), "P1", 1)) ++success;
        });
    for (auto& t : buyers) t.join();
    check("exactly 3 of 20 buyers succeed", success == 3);
    check("available is 0", service.getInventory("P1") == 0);
    return 0;
}

/*
===============================================================================
8. DATABASE DESIGN
===============================================================================
Ask first: "Is in-memory storage fine, or do you want a DB schema too?"
Use a relational DB (MySQL / PostgreSQL) because we need transactions.
The C++ code above is in-memory; this is how it maps to tables.

TABLE DIAGRAM        (1 ........ * means one-to-many)

  +------------------+                          +--------------------+
  | products         |                          | warehouses         |
  |------------------|                          |--------------------|
  | product_id  PK   |                          | warehouse_id  PK   |
  | name             |                          | city               |
  | category         |                          +--------------------+
  +------------------+                             : 1            : 1
     : 1          : 1                              :              :
     :            :         +------------------+   :              :
     :            :....... *| stock            |*..:              :
     :                      |------------------|                  :
     :                      | product_id   FK  |                  :
     :                      | warehouse_id FK  |                  :
     :                      | available        |                  :
     :                      | blocked          |                  :
     :                      +------------------+                  :
     :                                                            :
     :      +------------------+       +-------------------+      :
     :.....*| reservations     |1 ....*| reservation_items |*.....:
            |------------------|       |-------------------|
            | order_id    PK   |       | order_id     FK   |
            | product_id  FK   |       | warehouse_id FK   |
            | status           |       | quantity          |
            | expires_at       |       +-------------------+
            +------------------+

SCHEMA

  CREATE TABLE products (
      product_id   VARCHAR(64) PRIMARY KEY,
      name         VARCHAR(255) NOT NULL,
      category     VARCHAR(32)  NOT NULL
  );
  CREATE TABLE warehouses (
      warehouse_id VARCHAR(64) PRIMARY KEY,
      city         VARCHAR(64) NOT NULL
  );
  CREATE TABLE stock (
      product_id   VARCHAR(64),
      warehouse_id VARCHAR(64),
      available    INT NOT NULL CHECK (available >= 0),
      blocked      INT NOT NULL CHECK (blocked >= 0),
      PRIMARY KEY (product_id, warehouse_id),
      FOREIGN KEY (product_id)   REFERENCES products(product_id),
      FOREIGN KEY (warehouse_id) REFERENCES warehouses(warehouse_id)
  );
  CREATE TABLE reservations (
      order_id     VARCHAR(64) PRIMARY KEY,
      product_id   VARCHAR(64) NOT NULL,
      status       VARCHAR(16) NOT NULL,
      expires_at   TIMESTAMP   NOT NULL,
      FOREIGN KEY (product_id) REFERENCES products(product_id)
  );
  CREATE TABLE reservation_items (
      order_id     VARCHAR(64),
      warehouse_id VARCHAR(64),
      quantity     INT NOT NULL CHECK (quantity > 0),
      PRIMARY KEY (order_id, warehouse_id),
      FOREIGN KEY (order_id)     REFERENCES reservations(order_id),
      FOREIGN KEY (warehouse_id) REFERENCES warehouses(warehouse_id)
  );
  CREATE INDEX idx_expiry ON reservations (status, expires_at);

KEY QUERIES

  -- Block (inside one transaction, together with the reservation inserts)
  UPDATE stock
  SET available = available - 3, blocked = blocked + 3
  WHERE product_id = 'P1' AND warehouse_id = 'BLR' AND available >= 3;
  -- 0 rows updated means not enough stock: ROLLBACK or re-plan

  -- Confirm (only one of confirm / cancel / expire can win)
  UPDATE reservations SET status = 'CONFIRMED'
  WHERE order_id = 'O1' AND status = 'BLOCKED'
    AND expires_at > CURRENT_TIMESTAMP;
  -- if 1 row updated, then for each item of the order:
  UPDATE stock SET blocked = blocked - 3
  WHERE product_id = 'P1' AND warehouse_id = 'BLR';
  -- COMMIT both together. Cancel / expire also adds back to available.

===============================================================================
9. REVISION NOTES : FOLLOW-UP QUESTIONS
===============================================================================
Q. How do you prevent overselling?
A. Check and block happen inside the same per-product lock.

Q. Multiple servers?
A. An in-memory mutex is not enough. Use a conditional DB update, e.g.
   UPDATE stock SET available = available - q, blocked = blocked + q
   WHERE sku = ? AND warehouse = ? AND available >= q;
   and check the affected row count. Use a transaction for split orders.

Q. Why not one global lock?
A. Simple, but every stock update in the system would wait on it.

Q. releaseExpired() scans all orders. Improve it?
A. Keep a min-heap ordered by expiry time, or use a delay queue.

Q. Multiple products in one order?
A. Block them one by one and undo earlier blocks if one fails. If holding
   several locks together, always lock in sorted productId order.

Q. Why not Singleton for InventoryService?
A. Creating one object and passing it around is easier to test.

Known limits of this code
  - Observers may receive counts slightly out of order under heavy load
  - An expiring block may show as unavailable for a tiny moment while another
    thread is releasing it (safe side: it never oversells)
  - Closed orders are never deleted; no persistence

Practice on your own
  1. Add a NearestWarehouseFirst strategy (only one new class needed)
  2. Add removeStock() for damaged goods
  3. Support many products in one order
===============================================================================
*/
