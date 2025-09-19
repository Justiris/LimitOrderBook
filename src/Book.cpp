#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include "../include/Book.hpp"
#include <iostream>
// Default logging stream; can be redirected for testing or file logging.
std::ostream* Book::logStream = &std::cout;

Book::Book() : buyTree(nullptr), sellTree(nullptr), lowestSell(nullptr), highestBuy(nullptr){}

// Destructor: free all allocated Orders and Limits. The Book owns the
// Order* and Limit* pointers stored in the maps and is responsible for
// deleting them to avoid memory leaks.
Book::~Book()
{
    for (auto& [id, order] : orderMap) {
        delete order;
    }
    orderMap.clear();

    for (auto& [limitPrice, limit] : limitBuyMap) {
        delete limit;
    }
    limitBuyMap.clear();

    for (auto& [limitPrice, limit] : limitSellMap) {
        delete limit;
    }
    limitSellMap.clear();
}

Limit* Book::getBuyTree() const
{
    return buyTree;
}

Limit* Book::getSellTree() const
{
    return sellTree;
}

Limit* Book::getLowestSell() const
{
    return lowestSell;
}

Limit* Book::getHighestBuy() const
{
    return highestBuy;
}

// Public API: submit a new limit order request.
// If the provided limit crosses the opposite best price, this function will
// match as much as possible immediately (treating it partially like a
// market order) then insert any remaining shares as a resting limit.
void Book::addOrderRequest(int orderId, bool buyOrSell, int shares, float limitPrice)
{
    // If the new limit crosses the opposite book edge, execute matches
    // immediately. limitOrderAsMarketOrder returns the remaining shares
    // that should be added as a resting limit (possibly zero).
    shares = limitOrderAsMarketOrder(orderId, buyOrSell, shares, limitPrice);
    
    Order* newOrder = new Order(orderId, buyOrSell, shares, limitPrice);
    orderMap.emplace(orderId, newOrder);

    auto& limitMap = buyOrSell ? limitSellMap : limitBuyMap;

    if (limitMap.find(limitPrice) == limitMap.end())
    {
        addLimit(limitPrice, newOrder->getBuyOrSell());
    }
    limitMap.at(limitPrice)->append(newOrder);

}

// Cancel an existing order by id. If the parent limit becomes empty as a
// result, the limit node is removed from the tree as well.
void Book::cancelOrderRequest(int orderId)
{
    Order* order = searchOrderMap(orderId);

    if (order != nullptr)
    {
        order->cancel();
        if (order->getParentLimit()->getSize() == 0)
        {   
            deleteLimit(order->getParentLimit());
        }
        deleteFromOrderMap(orderId);
        delete order;
    }
}

// Try to match a newly submitted limit order against the opposite side's
// resting liquidity. This effectively treats the submitted limit as a
// market order up to its limit price. Returns remaining shares that need
// to be added to the book as a resting order (0 if fully executed).
int Book::limitOrderAsMarketOrder(int orderId, bool buyOrSell, int shares, float limitPrice)
{
    if (buyOrSell)
    {
        while (highestBuy != nullptr && shares != 0 && highestBuy->getLimitPrice() >= limitPrice)
        {
            if (shares <= highestBuy->getTotalVolume())
            {
                marketOrderHelper(orderId, buyOrSell, shares);
                return 0;
            } else {
                shares -= highestBuy->getTotalVolume();
                marketOrderHelper(orderId, buyOrSell, highestBuy->getTotalVolume());
            }
        }
        return shares;
    } else {
        while (lowestSell != nullptr && shares != 0 && lowestSell->getLimitPrice() <= limitPrice)
        {
            if (shares <= lowestSell->getTotalVolume())
            {
                marketOrderHelper(orderId, buyOrSell, shares);
                return 0;
            } else {
                shares -= lowestSell->getTotalVolume();
                marketOrderHelper(orderId, buyOrSell, lowestSell->getTotalVolume());
            }
        }
        return shares;
    }
}

// Helper that performs the actual matching against the book edge.
// It repeatedly consumes entire head orders at the best price, deleting
// filled orders and limits as necessary. If a head order is only partially
// filled, it will be updated in place and the remaining submitter shares
// are considered executed.
//
// Note: logging format here appears to follow a simple CSV-style trace
// used by the author's testing harness.
void Book::marketOrderHelper(int orderId, bool buyOrSell, int shares)
{
    auto& bookEdge = buyOrSell ? highestBuy : lowestSell;

    while (bookEdge != nullptr && bookEdge->getHeadOrder()->getShares() <= shares)
    {
        Order* headOrder = bookEdge->getHeadOrder();
        shares -= headOrder->getShares();
        if (logStream) *logStream << "2," << headOrder->getShares() << "," << headOrder->getLimit() << std::endl;
        if (logStream) *logStream << "4," << orderId << "," << shares << std::endl;
        headOrder->execute();
        if (bookEdge->getSize() == 0)
        {
            deleteLimit(bookEdge);
        }
        deleteFromOrderMap(headOrder->getOrderId());
        // limitOrders.erase(headOrder);
        delete headOrder;
        executedOrdersCount += 1;
    }
    if (bookEdge != nullptr && shares != 0)
    {
        Order* headOrder = bookEdge->getHeadOrder();
        if (logStream) *logStream << "2," << shares << "," << headOrder->getLimit() << std::endl;
        if (logStream) *logStream << "3," << orderId << std::endl;
        headOrder->partiallyFillOrder(shares);
        executedOrdersCount += 1;
    }
}

// Compute the height of the (sub)tree rooted at 'limit'. Used by AVL
// balancing helpers and tests. An empty subtree has height 0.
int Book::getLimitHeight(Limit* limit) const {
    if (limit == nullptr) {
        return 0; // Height of an empty tree is 0
    } else {
        int l_height = getLimitHeight(limit->getLeftChild());
        int r_height = getLimitHeight(limit->getRightChild());
        int max = std::max(l_height, r_height) + 1;
        return max;
    }
}

// Lookup an order by id. Returns nullptr and emits a message when not found.
// (Printing here is convenient for debugging but may be noisy in unit tests.)
Order* Book::searchOrderMap(int orderId) const
{
    auto it = orderMap.find(orderId);
    if (it != orderMap.end())
    {
        return it->second;
    } else
    {
        std::cout << "No order number " << orderId << std::endl;
        return nullptr;
    }
}

// Lookup a limit node by price and side. Returns nullptr and prints a
// diagnostic when not found.
Limit* Book::searchLimitMaps(float limitPrice, bool buyOrSell) const
{
    auto& limitMap = buyOrSell ? limitSellMap : limitBuyMap;

    auto it = limitMap.find(limitPrice);
    if (it != limitMap.end())
    {
        return it->second;
    } else
    {
        std::cout << "No "<< (buyOrSell ? "sell " : "buy ") << "limit at " << limitPrice << std::endl;
        return nullptr;
    }
}

// Create and insert a new Limit node into the appropriate tree and map.
// This does not attach orders to the limit; callers should append orders
// after insertion.
void Book::addLimit(float limitPrice, bool buyOrSell)
{
    auto& limitMap = buyOrSell ? limitSellMap : limitBuyMap;
    auto& tree = buyOrSell ? sellTree : buyTree;
    auto& bookEdge = buyOrSell ? lowestSell : highestBuy;

    Limit* newLimit = new Limit(limitPrice, buyOrSell);
    limitMap.emplace(limitPrice, newLimit);

    if (tree == nullptr)
    {
        tree = newLimit;
        bookEdge = newLimit;
    } else
    {
        Limit* root = insert(tree, newLimit);
        updateBookEdgeInsert(newLimit);
    }
}

// Recursive BST insert. After inserting the node, the subtree is balanced
// using AVL rotations and the updated subtree root is returned.
Limit* Book::insert(Limit* root, Limit* limit, Limit* parent)
{
    if (root == nullptr)
    {
        limit->setParent(parent);
        return limit;
    }
    if (limit->getLimitPrice() < root->getLimitPrice())
    {
        root->setLeftChild(insert(root->getLeftChild(), limit, root));
        root = balance(root);
    } else if (limit->getLimitPrice() > root->getLimitPrice())
    {
        root->setRightChild(insert(root->getRightChild(), limit, root));
        root = balance(root);
    }

    return root;
}


// After inserting a new limit, update the best-price edge pointer if the
// new limit becomes the new best on its side.
void Book::updateBookEdgeInsert(Limit* newLimit)
{
    if (newLimit->getBuyOrSell())
    {
        if (newLimit->getLimitPrice() < lowestSell->getLimitPrice())
        {
            lowestSell = newLimit;
        }
    } else
    {
        if (newLimit->getLimitPrice() > highestBuy->getLimitPrice())
        {
            highestBuy = newLimit;
        }
    }
}


// When a limit is removed or emptied, update the book edge pointer to the
// next best limit on that side. This function handles several tree shape
// cases and walks parent/children pointers to select the replacement.
void Book::updateBookEdgeRemove(Limit* limit)
{
    auto& bookEdge = limit->getBuyOrSell() ? lowestSell : highestBuy;
    auto& tree = limit->getBuyOrSell() ? sellTree : buyTree;

    if (limit == bookEdge)
    {
        if (bookEdge != tree)
        {
            if (!limit->getBuyOrSell() && bookEdge->getLeftChild() != nullptr)
            {
                bookEdge = bookEdge->getLeftChild();
            } else if (limit->getBuyOrSell() && bookEdge->getRightChild() != nullptr)
            {
                bookEdge = bookEdge->getRightChild();
            } else {
            bookEdge = bookEdge->getParent();
            }
        } else {
            if (!limit->getBuyOrSell() && bookEdge->getLeftChild() != nullptr)
            {
                bookEdge = bookEdge->getLeftChild();
            } else if (limit->getBuyOrSell() && bookEdge->getRightChild() != nullptr)
            {
                bookEdge = bookEdge->getRightChild();
            } else {
            bookEdge = nullptr;
            }
        }
    }
}


// When the current tree root is deleted, choose a new root consistent
// with BST properties. This is a localized operation; full rebalancing
// happens elsewhere after deletions.
void Book::changeBookRoots(Limit* limit){
    auto& tree = limit->getBuyOrSell() ? sellTree : buyTree;
    if (limit == tree)
    {
        if (limit->getRightChild() != nullptr)
        {
            tree = tree->getRightChild();
            while (tree->getLeftChild() != nullptr)
            {
                tree = tree->getLeftChild();
            }
        } else
        {
            tree = limit->getLeftChild();
        }
    }
}


// Remove a Limit node from the book entirely. This adjusts edge pointers,
// removes the node from maps, updates the tree root if necessary, deletes
// the Limit object and then walks up the parent chain to rebalance the
// tree via AVL rotations.
void Book::deleteLimit(Limit* limit)
{
    updateBookEdgeRemove(limit);
    deleteFromLimitMaps(limit->getLimitPrice(), limit->getBuyOrSell());
    changeBookRoots(limit);

    Limit* parent = limit->getParent();
    int limitPrice = limit->getLimitPrice();
    delete limit;
    while (parent != nullptr)
    {
        parent = balance(parent);
        if (parent->getParent() != nullptr)
        {
            if (parent->getParent()->getLimitPrice() > limitPrice)
            {
                parent->getParent()->setLeftChild(parent);
            } else {
                parent->getParent()->setRightChild(parent);
            }
        }
        parent = parent->getParent();
    }
}

// Remove an entry from the order lookup map.
void Book::deleteFromOrderMap(int orderId)
{
    orderMap.erase(orderId);
}

// Remove a limit from the price -> Limit* map for the given side.
void Book::deleteFromLimitMaps(float limitPrice, bool buyOrSell)
{
    auto& limitMap = buyOrSell ? limitSellMap : limitBuyMap;
    limitMap.erase(limitPrice);
}

// Compute balance factor for AVL: height(left) - height(right)
int Book::limitHeightDifference(Limit* limit) {
    int l_height = getLimitHeight(limit->getLeftChild());
    int r_height = getLimitHeight(limit->getRightChild());
    int b_factor = l_height - r_height;
    return b_factor;
}

void Book::printLimit(float limitPrice, bool buyOrSell) const
{
    // Helper for debugging: print a specific limit's details.
    auto *l = searchLimitMaps(limitPrice, buyOrSell);
    if (l) l->print();
}

void Book::printOrder(int orderId) const
{
    searchOrderMap(orderId)->print();
}

void Book::printBookEdges() const
{
    // Print best bid and best ask; check for empty sides.
    if (highestBuy) std::cout << "Buy edge: " << highestBuy->getLimitPrice();
    else std::cout << "Buy edge: <empty>";
    if (lowestSell) std::cout << " Sell edge: " << lowestSell->getLimitPrice();
    else std::cout << " Sell edge: <empty>";
    std::cout << std::endl;
}

// Print out all the limit and stop levels and their liquidity
void Book::printOrderBook() const
{
    std::vector<float> vec = inOrderTreeTraversal(getBuyTree());
    std::cout << "[";
    for (size_t i = 0; i < vec.size(); ++i) {
        std::cout << vec[i] << "-" << searchLimitMaps(vec[i], false)->getTotalVolume();
        if (i != 0 && i != vec.size()-1 && vec[i] < vec[i-1]) {
            throw std::runtime_error("Error: vector is error");
        }
        if (i != vec.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;

    vec = inOrderTreeTraversal(getSellTree());
    std::cout << "[";
    for (size_t i = 0; i < vec.size(); ++i) {
        std::cout << vec[i] << "-" << searchLimitMaps(vec[i], true)->getTotalVolume();
        if (i != 0 && i != vec.size()-1 && vec[i] < vec[i-1]) {
            throw std::runtime_error("Error: Vector is error");
        }
        if (i != vec.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;
}

// In-order traversal that returns a vector of limit prices from the
// (sub)tree rooted at 'root'. For the buy tree this will produce prices in
// ascending order; callers are responsible for interpreting the order
// relative to side semantics.
std::vector<float> Book::inOrderTreeTraversal(Limit* root) const
{
    std::vector<float> result;
    if (root == nullptr)
        return result;

    std::vector<float> leftSubtree = inOrderTreeTraversal(root->getLeftChild());
    result.insert(result.end(), leftSubtree.begin(), leftSubtree.end());
    
    result.push_back(root->getLimitPrice());

    std::vector<float> rightSubtree = inOrderTreeTraversal(root->getRightChild());
    result.insert(result.end(), rightSubtree.begin(), rightSubtree.end());

    return result;
}

// Right-Right rotation: promote parent's right child.
// Returns the new subtree root after rotation.
Limit* Book::rr_rotate(Limit* parent) {
    Limit* newParent = parent->getRightChild();
    parent->setRightChild(newParent->getLeftChild());
    if (newParent->getLeftChild() != nullptr)
    {
        newParent->getLeftChild()->setParent(parent);
    }
    newParent->setLeftChild(parent);
    if (parent->getParent() != nullptr)
    {
        newParent->setParent(parent->getParent());
    } else {
        newParent->setParent(nullptr);
        auto& tree = parent->getBuyOrSell() ? sellTree : buyTree;
        tree = newParent;
    }
    parent->setParent(newParent);
    return newParent;
}

// Left-Left rotation: promote parent's left child.
// Returns the new subtree root after rotation.
Limit* Book::ll_rotate(Limit* parent) {
    Limit* newParent = parent->getLeftChild();
    parent->setLeftChild(newParent->getRightChild());
    if (newParent->getRightChild() != nullptr)
    {
        newParent->getRightChild()->setParent(parent);
    }
    newParent->setRightChild(parent);
    if (parent->getParent() != nullptr)
    {
        newParent->setParent(parent->getParent());
    } else {
        newParent->setParent(nullptr);
        auto& tree = parent->getBuyOrSell() ? sellTree : buyTree;
        tree = newParent;
    }
    parent->setParent(newParent);
    return newParent;
}

// Left-Right rotation: first rotate left child right, then rotate parent left.
Limit* Book::lr_rotate(Limit* parent) {
    Limit* newParent = parent->getLeftChild();
    parent->setLeftChild(rr_rotate(newParent));
    return ll_rotate(parent);
}

// Right-Left rotation: first rotate right child left, then rotate parent right.
Limit* Book::rl_rotate(Limit* parent) {
    Limit* newParent = parent->getRightChild();
    parent->setRightChild(ll_rotate(newParent));
    return rr_rotate(parent);
}

// Balance a subtree rooted at 'limit' using AVL rules. If a rotation is
// performed, the returned pointer is the new root of that subtree.
Limit* Book::balance(Limit* limit) {
    int bal_factor = limitHeightDifference(limit);
    if (bal_factor > 1) {
        if (limitHeightDifference(limit->getLeftChild()) >= 0)
            limit = ll_rotate(limit);
        else
            limit = lr_rotate(limit);
        AVLTreeBalanceCount += 1;
    } else if (bal_factor < -1) {
        if (limitHeightDifference(limit->getRightChild()) > 0)
            limit = rl_rotate(limit);
        else
            limit = rr_rotate(limit);
        AVLTreeBalanceCount += 1;
    }
    return limit;
}