#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include <iostream>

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

void Order::partiallyFillOrder(int orderedShares)
{ 
    shares -= orderedShares;
    if (logStream) *logStream << "4," << idNumber << "," << shares << std::endl;
    parentLimit->partiallyFillTotalVolume(orderedShares);
}

// Remove order from its parent limit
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

// Execute head order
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