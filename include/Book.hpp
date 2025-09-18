#ifndef BOOK_HPP
#define BOOK_HPP

#include <unordered_map>
#include <vector>
#include <ostream>

class Limit;
class Order;

class Book {
public:
    static std::ostream* logStream;
    static void setLogStream(std::ostream* s) { logStream = s; }
private:
    Limit *buyTree;
    Limit *sellTree;
    Limit *lowestSell;
    Limit *highestBuy;

    std::unordered_map<int, Order*> orderMap;
    std::unordered_map<int, Limit*> limitBuyMap;
    std::unordered_map<int, Limit*> limitSellMap;

    void addLimit(float limitPrice, bool buyOrSell);
    Limit* insert(Limit* root, Limit* limit, Limit* parent=nullptr);
    void updateBookEdgeInsert(Limit* newLimit);
    void updateBookEdgeRemove(Limit* limit);
    void changeBookRoots(Limit* limit);
    void deleteLimit(Limit* limit);
    void deleteFromOrderMap(int orderId);
    void deleteFromLimitMaps(float LimitPrice, bool buyOrSell);
    int limitOrderAsMarketOrder(int orderId, bool buyOrSell, int shares, float limitPrice);
    void marketOrderHelper(int orderId, bool buyOrSell, int shares);

    // Functions to balance AVL tree
    int limitHeightDifference(Limit* limit);
    Limit* rr_rotate(Limit* limit);
    Limit* ll_rotate(Limit* limit);
    Limit* lr_rotate(Limit* limit);
    Limit* rl_rotate(Limit* limit);
    Limit* balance(Limit* limit);

public:
    Book();
    ~Book();

    // Counts used in order book perforamce visualisations
    int executedOrdersCount=0;
    int AVLTreeBalanceCount=0;

    // Getter and setter functions
    Limit* getBuyTree() const;
    Limit* getSellTree() const;
    Limit* getLowestSell() const;
    Limit* getHighestBuy() const;

    // Functions for different types of orders
    void addLimitOrder(int orderId, bool buyOrSell, int shares, float limitPrice);
    void cancelLimitOrder(int orderId);

    // Functions that needed to be public for testing purposes
    int getLimitHeight(Limit* limit) const;
    Order* searchOrderMap(int orderId) const;
    Limit* searchLimitMaps(float limitPrice, bool buyOrSell) const;

    // Functions for visualising the order book
    void printLimit(float limitPrice, bool buyOrSell) const;
    void printOrder(int orderId) const;
    void printBookEdges() const;
    void printOrderBook() const;
    std::vector<float> inOrderTreeTraversal(Limit* root) const;
    std::vector<float> preOrderTreeTraversal(Limit* root) const;
    std::vector<float> postOrderTreeTraversal(Limit* root) const;

};

#endif