#pragma once
#include <string>
#include <vector>
#include <ctime>

// OrderItem 
struct OrderItem {
    std::string name;
    double      price;
};

// OrderType 
enum class OrderType {
    DineIn,
    ToGo
};

// OrderStatus 
enum class OrderStatus {
    Queued,      // baru dipesan, menunggu dalam antrian
    Preparing,   // ditugaskan ke barista
    Processing,  // barista mengklik "Proses"
    Ready,       // siap diambil
    Done,        // diambil oleh pelanggan
    Cancelled    // dibatalkan / undo
};

// Order 
struct Order {
    std::string             id;
    int                     num;
    std::vector<OrderItem>  items;
    OrderType               type;
    OrderStatus             status;
    int                     baristaId;   // 0 = belum ditugaskan
    std::time_t             timestamp;

    Order()
        : num(0)
        , type(OrderType::DineIn)
        , status(OrderStatus::Queued)
        , baristaId(0)
        , timestamp(std::time(nullptr))
    {}
};

// Helpers 
inline std::string orderTypeStr(OrderType t) {
    return t == OrderType::DineIn ? "Dine In" : "To Go";
}

inline std::string orderStatusStr(OrderStatus s) {
    switch (s) {
        case OrderStatus::Queued:     return "queued";
        case OrderStatus::Preparing:  return "preparing";
        case OrderStatus::Processing: return "processing";
        case OrderStatus::Ready:      return "ready";
        case OrderStatus::Done:       return "done";
        case OrderStatus::Cancelled:  return "cancelled";
    }
    return "unknown";
}

inline double orderTotal(const Order& o) {
    double total = 0;
    for (const auto& item : o.items) total += item.price;
    return total;
}
