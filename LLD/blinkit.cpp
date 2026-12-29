
#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

// ==========================================
// 1. BASIC MODELS
// ==========================================

struct Location {
    double x, y;

    double distanceTo(const Location& other) const {
        return hypot(x - other.x, y - other.y);
    }
};

struct Product {
    string id;
    string name;
    int price;
};

struct Cart {
    map<string, int> items;

    void add(const string& id, int qty) {
        if (qty > 0) items[id] += qty;
    }
};

// ==========================================
// 2. INVENTORY
// Mutex + reserve all items or none
// ==========================================

class Inventory {
    unordered_map<string, int> stock;
    mutex m;

public:
    void add(const string& id, int qty) {
        lock_guard<mutex> lock(m);
        stock[id] += qty;
    }

    bool reserve(const map<string, int>& items) {
        lock_guard<mutex> lock(m);

        // STEP 1: Check availability of ALL products
        for (auto& [id, qty] : items) {
            auto it = stock.find(id);

            if (it == stock.end() || it->second < qty)
                return false;
        }

        // STEP 2: Deduct only if ALL products are available
        for (auto& [id, qty] : items) {
            stock[id] -= qty;
        }

        return true;
    }

    void release(const map<string, int>& items) {
        lock_guard<mutex> lock(m);

        for (auto& [id, qty] : items) {
            stock[id] += qty;
        }
    }
};

struct DarkStore {
    string id;
    Location loc;
    Inventory inventory;

    DarkStore(string id, Location loc)
        : id(id), loc(loc) {}
};

struct Partner {
    string id;
    Location loc;
    bool free = true;
};

// ==========================================
// 3. PAYMENT STRATEGY
// Strategy Pattern
// ==========================================

struct Payment {
    virtual bool pay(int amount) = 0;
    virtual ~Payment() = default;
};

struct UpiPayment : Payment {
    bool pay(int amount) override {
        cout << "Paid Rs " << amount << " using UPI\n";
        return true;
    }
};

struct CardPayment : Payment {
    bool pay(int amount) override {
        cout << "Paid Rs " << amount << " using Card\n";
        return true;
    }
};

// ==========================================
// 4. STORE SELECTION STRATEGY
// Strategy Pattern
// ==========================================

struct StoreSelector {
    virtual vector<shared_ptr<DarkStore>> rank(
        const Location& user,
        vector<shared_ptr<DarkStore>> stores
    ) = 0;

    virtual ~StoreSelector() = default;
};

struct NearestStoreSelector : StoreSelector {

    vector<shared_ptr<DarkStore>> rank(
        const Location& user,
        vector<shared_ptr<DarkStore>> stores
    ) override {

        // Remove stores beyond 5 km
        stores.erase(
            remove_if(stores.begin(), stores.end(),
                [&](auto& s) {
                    return s->loc.distanceTo(user) > 5.0;
                }),
            stores.end()
        );

        // Sort nearest store first
        sort(stores.begin(), stores.end(),
            [&](auto& a, auto& b) {
                return a->loc.distanceTo(user) <
                       b->loc.distanceTo(user);
            });

        return stores;
    }
};

// ==========================================
// 5. PARTNER SELECTION STRATEGY
// Strategy Pattern
// ==========================================

struct PartnerAssigner {
    virtual shared_ptr<Partner> pick(
        const Location& store,
        const vector<shared_ptr<Partner>>& partners
    ) = 0;

    virtual ~PartnerAssigner() = default;
};

struct NearestPartnerAssigner : PartnerAssigner {

    shared_ptr<Partner> pick(
        const Location& store,
        const vector<shared_ptr<Partner>>& partners
    ) override {

        shared_ptr<Partner> best;

        for (auto& p : partners) {
            if (p->free &&
                (!best ||
                 p->loc.distanceTo(store) <
                 best->loc.distanceTo(store))) {
                best = p;
            }
        }

        return best;
    }
};

// ==========================================
// 6. ORDER STATUS STATE MACHINE
// ==========================================

enum class Status {
    CONFIRMED,
    PACKED,
    OUT_FOR_DELIVERY,
    DELIVERED,
    CANCELLED
};

string toString(Status s) {
    switch (s) {
        case Status::CONFIRMED: return "CONFIRMED";
        case Status::PACKED: return "PACKED";
        case Status::OUT_FOR_DELIVERY: return "OUT_FOR_DELIVERY";
        case Status::DELIVERED: return "DELIVERED";
        case Status::CANCELLED: return "CANCELLED";
    }

    return "UNKNOWN";
}

// Defines which transitions are allowed
bool canMove(Status from, Status to) {

    switch (from) {

        case Status::CONFIRMED:
            return to == Status::PACKED ||
                   to == Status::CANCELLED;

        case Status::PACKED:
            return to == Status::OUT_FOR_DELIVERY ||
                   to == Status::CANCELLED;

        case Status::OUT_FOR_DELIVERY:
            return to == Status::DELIVERED;

        default:
            return false;
    }
}

// ==========================================
// 7. ORDER MODEL
// ==========================================

struct Order {
    int id;
    int total;
    map<string, int> items;

    shared_ptr<DarkStore> store;
    shared_ptr<Partner> partner;

    Status status = Status::CONFIRMED;
};

// ==========================================
// 8. OBSERVER PATTERN
// ==========================================

struct OrderObserver {
    virtual void onChange(const Order& order) = 0;
    virtual ~OrderObserver() = default;
};

struct ConsoleNotifier : OrderObserver {

    void onChange(const Order& order) override {
        cout << "Order " << order.id
             << " status: "
             << toString(order.status) << "\n";
    }
};

// ==========================================
// 9. ORDER SERVICE
// ==========================================

class OrderService {

    unordered_map<string, Product> catalog;

    vector<shared_ptr<DarkStore>> stores;
    vector<shared_ptr<Partner>> partners;

    // Strategy objects
    unique_ptr<StoreSelector> selector;
    unique_ptr<PartnerAssigner> assigner;

    // Observer objects
    vector<shared_ptr<OrderObserver>> observers;

    atomic<int> nextId{1};

    // Protects partner availability and status updates
    mutex m;

    void notify(const Order& order) {
        for (auto& observer : observers) {
            observer->onChange(order);
        }
    }

public:

    OrderService(
        unique_ptr<StoreSelector> s,
        unique_ptr<PartnerAssigner> a
    ) : selector(move(s)), assigner(move(a)) {}

    // Add products to catalog
    void addProduct(const Product& p) {
        catalog[p.id] = p;
    }

    void addStore(shared_ptr<DarkStore> s) {
        stores.push_back(s);
    }

    void addPartner(shared_ptr<Partner> p) {
        partners.push_back(p);
    }

    void subscribe(shared_ptr<OrderObserver> o) {
        observers.push_back(o);
    }

    // ======================================
    // PLACE ORDER
    // ======================================

    shared_ptr<Order> placeOrder(
        const Location& user,
        const Cart& cart,
        Payment& payment
    ) {

        if (cart.items.empty())
            return nullptr;

        // STEP 1: Calculate total using catalog
        int total = 0;

        for (auto& [id, qty] : cart.items) {

            auto it = catalog.find(id);

            if (it == catalog.end())
                return nullptr;

            total += it->second.price * qty;
        }

        // STEP 2: Get stores ranked by strategy
        auto rankedStores = selector->rank(user, stores);

        // STEP 3: Try reserving stock from nearest store
        for (auto& store : rankedStores) {

            if (!store->inventory.reserve(cart.items))
                continue;

            // STEP 4: Process payment
            if (!payment.pay(total)) {
                store->inventory.release(cart.items);
                return nullptr;
            }

            // STEP 5: Create order
            auto order = make_shared<Order>();

            order->id = nextId++;
            order->total = total;
            order->items = cart.items;
            order->store = store;
            order->status = Status::CONFIRMED;

            // STEP 6: Notify observers
            notify(*order);

            return order;
        }

        return nullptr;
    }

    // ======================================
    // UPDATE ORDER STATUS
    // ======================================

    bool updateStatus(
        Order& order,
        Status next
    ) {

        {
            lock_guard<mutex> lock(m);

            // STEP 1: Validate state transition
            if (!canMove(order.status, next))
                return false;

            // STEP 2: Assign delivery partner
            if (next == Status::OUT_FOR_DELIVERY) {

                order.partner =
                    assigner->pick(order.store->loc, partners);

                if (!order.partner)
                    return false;

                order.partner->free = false;
            }

            // STEP 3: Free partner after delivery
            if (next == Status::DELIVERED) {
                order.partner->free = true;
            }

            // STEP 4: Release stock on cancellation
            if (next == Status::CANCELLED) {
                order.store->inventory.release(order.items);
            }

            // STEP 5: Update status
            order.status = next;
        }

        // Notify outside the critical section
        notify(order);

        return true;
    }
};

// ==========================================
// 10. MAIN
// ==========================================

int main() {

    // Select strategies
    OrderService service(
        make_unique<NearestStoreSelector>(),
        make_unique<NearestPartnerAssigner>()
    );

    // Add products to catalog
    service.addProduct({"milk", "Milk", 30});
    service.addProduct({"bread", "Bread", 40});

    // Create store and inventory
    auto store = make_shared<DarkStore>(
        "S1", Location{0, 0}
    );

    store->inventory.add("milk", 5);
    store->inventory.add("bread", 2);

    service.addStore(store);

    // Add delivery partner
    service.addPartner(
        make_shared<Partner>(
            Partner{"P1", {1, 1}}
        )
    );

    // Subscribe observer
    service.subscribe(
        make_shared<ConsoleNotifier>()
    );

    // Create cart
    Cart cart;
    cart.add("milk", 2);
    cart.add("bread", 1);

    // Select payment strategy
    UpiPayment upi;

    // Place order
    auto order = service.placeOrder(
        Location{1, 2},
        cart,
        upi
    );

    if (!order) {
        cout << "Order failed\n";
        return 0;
    }

    // Update order lifecycle
    service.updateStatus(*order, Status::PACKED);

    service.updateStatus(
        *order, Status::OUT_FOR_DELIVERY
    );

    service.updateStatus(
        *order, Status::DELIVERED
    );

    return 0;
}


/*

The code above is a good LLD learning implementation, but there are some production-level details worth discussing:
1. Payment failure: Release reserved inventory, as implemented.
2. Payment/order consistency: Real systems need payment idempotency 
   and reliable handling of failures between payment success and order creation.
3. Thread safety: The service's catalog, store list and observer list need protection 
   if they can be modified while requests are running.
4. Order concurrency: Protecting the partner list and status transitions 
   with a mutex is not sufficient if callers can independently modify or read the same Order. Order state should be encapsulated.
5. Inventory cancellation: Release stock only when cancellation is 
   permitted and the stock is still considered reserved. A real system needs to account for whether packing or 
   dispatch has already happened.

   **Strategy** chooses how to pay and whom to assign;
   **Observer** notifies about status changes; 
   **State Machine** controls valid transitions; 
   **Mutex** prevents overselling through atomic all-or-nothing stock reservation.
*/