#pragma once
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <algorithm>
#include <ctime>
#include "queue.h"
#include "stack.h"
#include "order.h"
#include "barista.h"

#include <thread>
#include <mutex>
#include <future>

// UndoAction 
struct UndoAction {
    std::string type;      // "ADD_ORDER"
    std::string orderId;
};

// CafeSystem 
class CafeSystem {
private:
    // All orders ever created (owned here)
    std::map<std::string, Order> orderStore;

    // FIFO queue of order IDs waiting to be assigned
    Queue<std::string> orderQueue;

    // LIFO undo stack
    Stack<UndoAction> undoStack;

    // Baristas
    std::vector<Barista> baristas;

    // Counters
    int nextOrderNum;

    // JSON escape helper 
    static std::string jsonEscape(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n";  break;
                case '\r': out += "\\r";  break;
                case '\t': out += "\\t";  break;
                default:   out += c;
            }
        }
        return out;
    }

    // Serialise a single Order to JSON 
    std::string orderToJson(const Order& o) const {
        std::ostringstream ss;
        ss << "{";
        ss << "\"id\":\"" << jsonEscape(o.id) << "\",";
        ss << "\"num\":" << o.num << ",";
        ss << "\"type\":\"" << jsonEscape(orderTypeStr(o.type)) << "\",";
        ss << "\"status\":\"" << jsonEscape(orderStatusStr(o.status)) << "\",";
        ss << "\"baristaId\":" << o.baristaId << ",";
        ss << "\"timestamp\":" << (long long)o.timestamp << ",";
        ss << "\"items\":[";
        for (size_t i = 0; i < o.items.size(); ++i) {
            if (i) ss << ",";
            ss << "{\"name\":\"" << jsonEscape(o.items[i].name) << "\","
               << "\"price\":" << (long long)o.items[i].price << "}";
        }
        ss << "]}";
        return ss.str();
    }

    // Divide & Conquer: distribute a list of order IDs across baristas 
    // Splits the array in half recursively, then assigns round-robin.
    void dcDistribute(std::vector<std::string>& ids, int lo, int hi,
                      std::vector<std::pair<int,std::string>>& assignments) {
        if (lo > hi) return;
        if (lo == hi) {
            // Base case: single element  assign to least-loaded barista
            int bestIdx = 0;
            int bestLoad = baristas[0].activeCount();
            for (int i = 1; i < (int)baristas.size(); ++i) {
                int load = baristas[i].activeCount();
                if (load < bestLoad) { bestLoad = load; bestIdx = i; }
            }
            assignments.push_back({ bestIdx, ids[lo] });
            return;
        }
        int mid = (lo + hi) / 2;
        dcDistribute(ids, lo,    mid, assignments);
        dcDistribute(ids, mid+1, hi,  assignments);
    }

    // Divide & Conquer: Merge Sort untuk mengurutkan Order 
    void merge(std::vector<const Order*>& arr, int left, int mid, int right) const {
        int n1 = mid - left + 1;
        int n2 = right - mid;

        std::vector<const Order*> L(n1);
        std::vector<const Order*> R(n2);

        for (int i = 0; i < n1; ++i) L[i] = arr[left + i];
        for (int j = 0; j < n2; ++j) R[j] = arr[mid + 1 + j];

        int i = 0, j = 0, k = left;
        while (i < n1 && j < n2) {
            if (L[i]->num <= R[j]->num) {
                arr[k] = L[i];
                i++;
            } else {
                arr[k] = R[j];
                j++;
            }
            k++;
        }
        while (i < n1) { arr[k] = L[i]; i++; k++; }
        while (j < n2) { arr[k] = R[j]; j++; k++; }
    }

    void mergeSort(std::vector<const Order*>& arr, int left, int right) const {
        if (left >= right) return;
        int mid = left + (right - left) / 2;
        mergeSort(arr, left, mid);
        mergeSort(arr, mid + 1, right);
        merge(arr, left, mid, right);
    }

public:
    CafeSystem() : nextOrderNum(142) {
        baristas.emplace_back(1, "Barista 1");
        baristas.emplace_back(2, "Barista 2");
    }

    // placeOrder 
    // Creates an order, enqueues it, pushes undo action.
    // Returns the new order's JSON.
    std::string placeOrder(const std::vector<OrderItem>& items, OrderType type) {
        Order o;
        o.num       = nextOrderNum++;
        o.id        = "order-" + std::to_string(o.num);
        o.items     = items;
        o.type      = type;
        o.status    = OrderStatus::Queued;
        o.baristaId = 0;
        o.timestamp = std::time(nullptr);

        orderStore[o.id] = o;
        orderQueue.enqueue(o.id);

        UndoAction ua;
        ua.type    = "ADD_ORDER";
        ua.orderId = o.id;
        undoStack.push(ua);

        // Immediately distribute queued orders
        distributeOrders();

        return orderToJson(orderStore[o.id]);
    }

    // distributeOrders 
    // D&C: collect all queued order IDs, divide across baristas.
    void distributeOrders() {
        // Drain the queue into a temporary vector
        std::vector<std::string> pending;
        while (!orderQueue.isEmpty()) {
            pending.push_back(orderQueue.dequeue());
        }
        if (pending.empty()) return;

        // D&C assignment
        std::vector<std::pair<int,std::string>> assignments;
        dcDistribute(pending, 0, (int)pending.size() - 1, assignments);

        for (auto& [bIdx, oid] : assignments) {
            Order& o = orderStore[oid];
            o.status    = OrderStatus::Preparing;
            o.baristaId = baristas[bIdx].id;
            baristas[bIdx].orders.push_back(&orderStore[oid]);
        }
    }

    // processOrder 
    // Moves an order from Preparing/Processing → Ready.
    bool processOrder(const std::string& orderId) {
        auto it = orderStore.find(orderId);
        if (it == orderStore.end()) return false;
        Order& o = it->second;
        if (o.status != OrderStatus::Preparing &&
            o.status != OrderStatus::Processing) return false;

        o.status = OrderStatus::Ready;

        // Remove from barista's list
        for (auto& b : baristas) {
            auto& bOrders = b.orders;
            bOrders.erase(
                std::remove_if(bOrders.begin(), bOrders.end(),
                    [&](Order* p){ return p->id == orderId; }),
                bOrders.end()
            );
        }
        return true;
    }

    // undoLastOrder 
    // Pops the undo stack and cancels the order if still cancellable.
    std::string undoLastOrder() {
        if (undoStack.isEmpty()) {
            return "{\"success\":false,\"message\":\"Tidak ada pesanan yang bisa di-undo\"}";
        }
        UndoAction ua = undoStack.pop();
        auto it = orderStore.find(ua.orderId);
        if (it == orderStore.end()) {
            return "{\"success\":false,\"message\":\"Pesanan tidak ditemukan\"}";
        }
        Order& o = it->second;
        if (o.status == OrderStatus::Ready   ||
            o.status == OrderStatus::Done    ||
            o.status == OrderStatus::Processing) {
            // Push back  can't undo
            undoStack.push(ua);
            return "{\"success\":false,\"message\":\"Pesanan sudah diproses, tidak bisa di-undo\"}";
        }

        // Remove from barista
        for (auto& b : baristas) {
            auto& bOrders = b.orders;
            bOrders.erase(
                std::remove_if(bOrders.begin(), bOrders.end(),
                    [&](Order* p){ return p->id == o.id; }),
                bOrders.end()
            );
        }

        o.status = OrderStatus::Cancelled;

        std::ostringstream ss;
        ss << "{\"success\":true,\"message\":\"Pesanan #" << o.num
           << " berhasil dibatalkan\",\"order\":" << orderToJson(o) << "}";
        return ss.str();
    }

    // getStats (Parallel Algorithm) 
    std::string getStats() const {
        int total      = 0;
        int processing = 0;
        int done       = 0;
        double revenue = 0;

        // Menggunakan Algoritma Paralel untuk menghitung statistik pesanan
        // Kasus: Saat pesanan sangat banyak (ribuan), perhitungan dipisah ke beberapa thread
        int num_threads = 4;
        std::vector<std::thread> threads;
        std::mutex mtx;

        // Flatten map to vector for easier splitting
        std::vector<const Order*> allOrders;
        allOrders.reserve(orderStore.size());
        for (const auto& pair : orderStore) {
            allOrders.push_back(&pair.second);
        }

        int chunk_size = allOrders.empty() ? 0 : (allOrders.size() + num_threads - 1) / num_threads;

        auto worker = [&](int start_idx, int end_idx) {
            int local_total = 0;
            int local_processing = 0;
            int local_done = 0;
            double local_revenue = 0;

            for (int i = start_idx; i < end_idx && i < allOrders.size(); ++i) {
                const Order* o = allOrders[i];
                if (o->status == OrderStatus::Cancelled) continue;
                ++local_total;
                if (o->status == OrderStatus::Preparing ||
                    o->status == OrderStatus::Processing ||
                    o->status == OrderStatus::Queued) {
                    ++local_processing;
                }
                if (o->status == OrderStatus::Done) {
                    ++local_done;
                    local_revenue += orderTotal(*o);
                }
            }

            std::lock_guard<std::mutex> lock(mtx);
            total += local_total;
            processing += local_processing;
            done += local_done;
            revenue += local_revenue;
        };

        for (int i = 0; i < num_threads; ++i) {
            int start_idx = i * chunk_size;
            int end_idx = start_idx + chunk_size;
            threads.emplace_back(worker, start_idx, end_idx);
        }

        for (auto& t : threads) {
            if (t.joinable()) t.join();
        }

        std::ostringstream ss;
        ss << "{\"total\":" << total
           << ",\"processing\":" << processing
           << ",\"done\":" << done
           << ",\"revenue\":" << (long long)revenue << "}";
        return ss.str();
    }

    // getState 
    // Returns full JSON state: queue, preparing, ready, baristas.
    std::string getState() const {
        // Categorise orders
        std::vector<const Order*> queuedOrders;
        std::vector<const Order*> preparingOrders;
        std::vector<const Order*> readyOrders;

        for (const auto& [id, o] : orderStore) {
            if (o.status == OrderStatus::Queued)     queuedOrders.push_back(&o);
            if (o.status == OrderStatus::Preparing ||
                o.status == OrderStatus::Processing) preparingOrders.push_back(&o);
            if (o.status == OrderStatus::Ready)      readyOrders.push_back(&o);
        }

        // Sort by num for stable display using Divide & Conquer (Merge Sort)
        if (!queuedOrders.empty())    mergeSort(queuedOrders, 0, queuedOrders.size() - 1);
        if (!preparingOrders.empty()) mergeSort(preparingOrders, 0, preparingOrders.size() - 1);
        if (!readyOrders.empty())     mergeSort(readyOrders, 0, readyOrders.size() - 1);

        std::ostringstream ss;
        ss << "{";

        // queue
        ss << "\"queue\":[";
        for (size_t i = 0; i < queuedOrders.size(); ++i) {
            if (i) ss << ",";
            ss << orderToJson(*queuedOrders[i]);
        }
        ss << "],";

        // preparing
        ss << "\"preparing\":[";
        for (size_t i = 0; i < preparingOrders.size(); ++i) {
            if (i) ss << ",";
            ss << orderToJson(*preparingOrders[i]);
        }
        ss << "],";

        // ready
        ss << "\"ready\":[";
        for (size_t i = 0; i < readyOrders.size(); ++i) {
            if (i) ss << ",";
            ss << orderToJson(*readyOrders[i]);
        }
        ss << "],";

        // baristas
        ss << "\"baristas\":[";
        for (size_t bi = 0; bi < baristas.size(); ++bi) {
            if (bi) ss << ",";
            const Barista& b = baristas[bi];
            ss << "{\"id\":" << b.id
               << ",\"name\":\"" << jsonEscape(b.name) << "\""
               << ",\"activeCount\":" << b.activeCount()
               << ",\"orders\":[";
            bool first = true;
            for (const Order* op : b.orders) {
                if (op->status == OrderStatus::Preparing ||
                    op->status == OrderStatus::Processing) {
                    if (!first) ss << ",";
                    ss << orderToJson(*op);
                    first = false;
                }
            }
            ss << "]}";
        }
        ss << "],";

        // stats inline
        ss << "\"stats\":" << getStats();
        ss << "}";
        return ss.str();
    }
};
