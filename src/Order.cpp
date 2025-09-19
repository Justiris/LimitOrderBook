#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include <iostream>

// Default logging stream; can be redirected for unit tests or file traces.
std::ostream* Order::logStream = &std::cout;

Order::Order(int _idNumber, bool _buyOrSell, int _shares, float _limit)
    : idNumber(_idNumber), buyOrSell(_buyOrSell), shares(_shares), limit(_limit), 
    nextOrder(nullptr), prevOrder(nullptr), parentLimit(nullptr) {}

int Order::getShares() const
{
    return shares;
}

int Order::getOrderId() const
{
    return idNumber;
}

bool Order::getBuyOrSell() const
{
    return buyOrSell;
}

float Order::getLimit() const
{
    return limit;
}

Limit* Order::getParentLimit() const
{
    return parentLimit;
}

// Reduce the number of shares on this order by 'orderedShares'. Update the
// parent limit's total volume accordingly and emit a partial-fill log
// record. The order remains on the limit's queue (it may be fully filled by
// repeated calls).
void Order::partiallyFillOrder(int orderedShares)
{ 
    shares -= orderedShares;
    if (logStream) *logStream << "4," << idNumber << "," << shares << std::endl;
    parentLimit->partiallyFillTotalVolume(orderedShares);
}

// Cancel this order: remove it from the parent limit's FIFO linked list and
// decrement the limit's counters. This does not delete the Order object
// itself; callers are responsible for freeing memory if needed.
void Order::cancel()
{
    if (prevOrder == nullptr)
    {
        parentLimit->headOrder = nextOrder;
    } else
    {
        prevOrder->nextOrder = nextOrder;
    }
    if (nextOrder == nullptr)
    {
        parentLimit->tailOrder = prevOrder;
    } else
    {
        nextOrder->prevOrder = prevOrder;
    }

    parentLimit->totalVolume -= shares;
    parentLimit->size -= 1;
}

// Execute this order as the head of its limit queue. This updates the
// parent limit's head/tail pointers and decrements its counters. The Order
// object remains owned by the caller and will typically be deleted after
// execution handling by the Book.
void Order::execute()
{
    if (logStream) *logStream << "3," << idNumber << std::endl;
    parentLimit->headOrder = nextOrder;
    if (nextOrder == nullptr)
    {
        parentLimit->tailOrder = nullptr;
    } else
    {
        nextOrder->prevOrder = nullptr;
    }
    nextOrder = nullptr;
    prevOrder = nullptr;

    parentLimit->totalVolume -= shares;
    parentLimit->size -= 1;
}

void Order::print() const
{
    std::cout << "Order ID: " << idNumber 
    << ", Order Type: " << (buyOrSell == 1 ? "sell" : "buy") 
    << ", Order Size: " << shares
    << ", Order Limit: " << limit 
    << std::endl;
}