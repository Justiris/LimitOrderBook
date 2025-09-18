#ifndef ORDER_HPP
#define ORDER_HPP

#include <ostream>
class Limit;

class Order {
public:
    static std::ostream* logStream;
    static void setLogStream(std::ostream* s) { logStream = s; }
private:
    int idNumber;
    bool buyOrSell;
    int shares;
    float limit;
    Order *nextOrder;
    Order *prevOrder;
    Limit *parentLimit;

    friend class Limit;
public:
    Order(int _idNumber, bool _buyOrSell, int _shares, float _limit);

    int getShares() const;
    int getOrderId() const;
    bool getBuyOrSell() const;
    float getLimit() const;
    Limit* getParentLimit() const;

    void partiallyFillOrder(int orderedShares);
    void cancel();
    void execute();

    void print() const;
};

#endif