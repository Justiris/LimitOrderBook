#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include "../include/Book.hpp"
#include <iostream>
std::ostream* Book::logStream = &std::cout;

Book::Book() : buyTree(nullptr), sellTree(nullptr), lowestSell(nullptr), highestBuy(nullptr){}

// When deleting the book need to ensure all used memory is freed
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

// Add a new limit order to the book
void Book::addLimitOrder(int orderId, bool buyOrSell, int shares, float limitPrice)
{
    AVLTreeBalanceCount = 0;
    // Account for order being executed immediately
    shares = limitOrderAsMarketOrder(orderId, buyOrSell, shares, limitPrice);
    
    Order* newOrder = new Order(orderId, buyOrSell, shares, limitPrice);
    orderMap.emplace(orderId, newOrder);

    auto& limitMap = buyOrSell ? limitSellMap : limitBuyMap;

    if (limitMap.find(limitPrice) == limitMap.end())
    {
        addLimit(limitPrice, newOrder->getBuyOrSell());
    }
    limitMap.at(limitPrice)->append(newOrder);
    // limitOrders.insert(newOrder);

}

// Delete a limit order from the book
void Book::cancelLimitOrder(int orderId)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);

    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {   
                deleteLimit(order->getParentLimit());
            }
        deleteFromOrderMap(orderId);
        // limitOrders.erase(order);
        delete order;
    }
}

// When a limit order overlaps with the highest buy or lowest sell, execute it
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

// Function which actually executes the market order.
// If the book is empty and can't complete market order then remaining order will be added as limit order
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

// Get the height of a limit in a binary tree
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

// Search the order map to find an order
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

// Search the limit maps to find a limit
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

// Add a new limit to the book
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


// Insert a limit into its binary search tree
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


// Update the edge of the book if new limit is on edge of the book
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


// Update the edge of the book if current edge of the book is emptied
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


// Change the root limit in the AVL tree if the root limit is deleted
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


// Delete a limit after it has been emptied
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

// Delete an order from the order map
void Book::deleteFromOrderMap(int orderId)
{
    orderMap.erase(orderId);
}

// Delete a limit from the limit maps
void Book::deleteFromLimitMaps(float limitPrice, bool buyOrSell)
{
    auto& limitMap = buyOrSell ? limitSellMap : limitBuyMap;
    limitMap.erase(limitPrice);
}

// Get height difference between a limits children
int Book::limitHeightDifference(Limit* limit) {
    int l_height = getLimitHeight(limit->getLeftChild());
    int r_height = getLimitHeight(limit->getRightChild());
    int b_factor = l_height - r_height;
    return b_factor;
}

void Book::printLimit(float limitPrice, bool buyOrSell) const
{
    searchLimitMaps(limitPrice, buyOrSell)->print();
}

void Book::printOrder(int orderId) const
{
    searchOrderMap(orderId)->print();
}

void Book::printBookEdges() const
{
    std::cout << "Buy edge: " << highestBuy->getLimitPrice() 
    << "Sell edge: " << lowestSell->getLimitPrice() << std::endl;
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

// In order traversal of the binary search tree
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

// Pre order traversal of the binary search tree
std::vector<float> Book::preOrderTreeTraversal(Limit* root) const
{
    std::vector<float> result;
    if (root == nullptr)
        return result;

    result.push_back(root->getLimitPrice());

    std::vector<float> leftSubtree = preOrderTreeTraversal(root->getLeftChild());
    result.insert(result.end(), leftSubtree.begin(), leftSubtree.end());
    
    std::vector<float> rightSubtree = preOrderTreeTraversal(root->getRightChild());
    result.insert(result.end(), rightSubtree.begin(), rightSubtree.end());

    return result;
}

// Post order traversal of the binary search tree
std::vector<float> Book::postOrderTreeTraversal(Limit* root) const
{
    std::vector<float> result;
    if (root == nullptr)
        return result;

    std::vector<float> leftSubtree = postOrderTreeTraversal(root->getLeftChild());
    result.insert(result.end(), leftSubtree.begin(), leftSubtree.end());
    
    std::vector<float> rightSubtree = postOrderTreeTraversal(root->getRightChild());
    result.insert(result.end(), rightSubtree.begin(), rightSubtree.end());
    
    result.push_back(root->getLimitPrice());

    return result;
}

// RR rotation for AVL restructure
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

// LL rotation for AVL restructure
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

// LR rotation for AVL restructure
Limit* Book::lr_rotate(Limit* parent) {
    Limit* newParent = parent->getLeftChild();
    parent->setLeftChild(rr_rotate(newParent));
    return ll_rotate(parent);
}

// RL rotation for AVL restructure
Limit* Book::rl_rotate(Limit* parent) {
    Limit* newParent = parent->getRightChild();
    parent->setRightChild(ll_rotate(newParent));
    return rr_rotate(parent);
}

// Check if the AVL tree needs to be restructured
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