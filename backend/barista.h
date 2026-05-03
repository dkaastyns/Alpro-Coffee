#pragma once
#include <string>
#include <vector>
#include "order.h"

// Barista 
struct Barista {
    int                  id;
    std::string          name;
    std::vector<Order*>  orders;   // pointer ke penyimpanan pesanan di CafeSystem

    Barista() : id(0) {}
    Barista(int id_, const std::string& name_) : id(id_), name(name_) {}

    // Jumlah pesanan aktif (bukan yang sudah selesai/dibatalkan)
    int activeCount() const {
        int n = 0;
        for (const auto* o : orders) {
            if (o->status == OrderStatus::Preparing ||
                o->status == OrderStatus::Processing) {
                ++n;
            }
        }
        return n;
    }
};
