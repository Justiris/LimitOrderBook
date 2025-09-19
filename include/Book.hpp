#ifndef BOOK_HPP
#define BOOK_HPP

#include <unordered_map>
#include <vector>
#include <ostream>

class Limit;
class Order;

// Book represents a Limit Order Book for a single instrument.
//
// The implementation stores buy and sell limits in two AVL trees (one per side)
// to allow efficient insertions, deletions and edge (best-price) updates.
// Orders are tracked in maps for O(1) lookup by order id. The boolean
// 'buyOrSell' is used across the codebase to distinguish sides (true = sell,
// false = buy) — consult Limit for the accessor.
class Book {
public:
    static std::ostream* logStream;
    static void setLogStream(std::ostream* s) { logStream = s; }
private:
    // Root pointers for the two AVL trees that store Limit nodes.
    // 'buyTree' stores buy-side limits (descending prices),
    // 'sellTree' stores sell-side limits (ascending prices).
    Limit *buyTree;
    Limit *sellTree;

    // Book edge pointers referencing the best available price on each side.
    // For buys this is the highest bid; for sells this is the lowest ask.
    Limit *lowestSell;
    Limit *highestBuy;

    // Maps for quick lookups:
    // - orderMap: orderId -> Order*
    // - limitBuyMap / limitSellMap: limitPrice -> Limit*
    std::unordered_map<int, Order*> orderMap;
    std::unordered_map<int, Limit*> limitBuyMap;
    std::unordered_map<int, Limit*> limitSellMap;

    // Internal helpers for managing limits and trees.
    void addLimit(float limitPrice, bool buyOrSell);
    Limit* insert(Limit* root, Limit* limit, Limit* parent=nullptr); // recursive BST insert with AVL balancing
    void updateBookEdgeInsert(Limit* newLimit); // update best-price pointer after insert
    void updateBookEdgeRemove(Limit* limit);   // update best-price pointer after a removal
    void changeBookRoots(Limit* limit);         // adjust tree root when a root node is removed
    void deleteLimit(Limit* limit);             // remove Limit node and rebalance tree
    void deleteFromOrderMap(int orderId);
    void deleteFromLimitMaps(float LimitPrice, bool buyOrSell);

    // Matching helpers: attempt to treat a limit order as a market order
    // (i.e. match against resting liquidity at the opposite book edge).
    int limitOrderAsMarketOrder(int orderId, bool buyOrSell, int shares, float limitPrice);
    void marketOrderHelper(int orderId, bool buyOrSell, int shares);

    // Functions to balance the AVL trees used for limits
    int limitHeightDifference(Limit* limit);
    Limit* rr_rotate(Limit* limit);
    Limit* ll_rotate(Limit* limit);
    Limit* lr_rotate(Limit* limit);
    Limit* rl_rotate(Limit* limit);
    Limit* balance(Limit* limit);

public:
    Book();
    ~Book();

    // Counters used for lightweight performance analysis / metrics
    int executedOrdersCount=0;
    int AVLTreeBalanceCount=0;

    // Accessors
    Limit* getBuyTree() const;
    Limit* getSellTree() const;
    Limit* getLowestSell() const;
    Limit* getHighestBuy() const;

    // Public API to add/cancel orders. Side is indicated by 'buyOrSell'.
    // Note: The code treats some limit orders as market orders when they
    // cross the opposite book edge and will execute them immediately.
    void addOrderRequest(int orderId, bool buyOrSell, int shares, float limitPrice);
    void cancelOrderRequest(int orderId);

    // Utility functions exposed for testing / debugging.
    int getLimitHeight(Limit* limit) const;
    Order* searchOrderMap(int orderId) const;
    Limit* searchLimitMaps(float limitPrice, bool buyOrSell) const;

    // Printing / debugging helpers (not optimized for production use).
    void printLimit(float limitPrice, bool buyOrSell) const;
    void printOrder(int orderId) const;
    void printBookEdges() const;
    void printOrderBook() const;
    std::vector<float> inOrderTreeTraversal(Limit* root) const;

};

#endif