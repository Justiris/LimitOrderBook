#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include <iostream>
// Default log stream used by Limit instances (can be redirected for tests).
std::ostream* Limit::logStream = &std::cout;

Limit::Limit(float _limitPrice, bool _buyOrSell, int _size, int _totalVolume)
    : limitPrice(_limitPrice), buyOrSell(_buyOrSell), size(_size), totalVolume(_totalVolume),
    parent(nullptr), leftChild(nullptr), rightChild(nullptr),
    headOrder(nullptr), tailOrder(nullptr) {}

// Destructor for Limit: when a Limit node is removed from the tree the
// destructor rewires the parent's child pointer(s) and reattaches children
// to preserve BST invariants. This function assumes that higher-level
// bookkeeping (maps, order deletion) has already been handled by the
// caller (Book::deleteLimit).
Limit::~Limit()
{
    if (parent != nullptr) {
        bool leftOrRightChild = (limitPrice < parent->getLimitPrice());
        // Case 1: Node with only one child or no child
        if (leftChild == nullptr) {
            if (leftOrRightChild) {
                parent->leftChild = rightChild;
            } else {
                parent->rightChild = rightChild;
            }
            if (rightChild != nullptr) {
                rightChild->setParent(parent);
            }
            return;
        } else if (rightChild == nullptr) {
            if (leftOrRightChild) {
                parent->leftChild = leftChild;
            } else {
                parent->rightChild = leftChild;
            }
            leftChild->setParent(parent);
            return;
        }

        // Case 2: Node with two children — replace with in-order successor
        Limit* temp = rightChild;

        while (temp->getLeftChild() != nullptr) 
        {
            temp = temp->getLeftChild();
        }

        if (rightChild->getLeftChild() != nullptr)
        {
            temp->getParent()->setLeftChild(temp->getRightChild());
            if (temp->getRightChild() != nullptr)
            {
                temp->getRightChild()->setParent(temp->getParent());
            }
            temp->setRightChild(rightChild);
            rightChild->setParent(temp);
        }

        temp->setParent(parent);
        temp->setLeftChild(leftChild);
        leftChild->setParent(temp);
        if (leftOrRightChild) {
            parent->leftChild = temp;
        } else {
            parent->rightChild = temp;
        }
    } else
    {
        // Deleting the root node: handle child cases and promote a child
        // appropriately. When root is replaced the new root's parent becomes
        // nullptr.
        if (leftChild == nullptr && rightChild == nullptr) {
            return;
        } else if (leftChild == nullptr)
        {
            rightChild->setParent(nullptr);
            return;
        } else if (rightChild == nullptr)
        {
            leftChild->setParent(nullptr);
            return;
        }
        
        // Root has two children — use in-order successor as replacement.
        Limit* temp = rightChild;
        while (temp->getLeftChild() != nullptr) {
            temp = temp->getLeftChild();
        }
        if (rightChild->getLeftChild() != nullptr)
        {
            temp->getParent()->setLeftChild(temp->getRightChild());
            if (temp->getRightChild() != nullptr)
            {
                temp->getRightChild()->setParent(temp->getParent());
            }
            temp->setRightChild(rightChild);
            rightChild->setParent(temp);
        }
        temp->setParent(parent); // nullptr
        temp->setLeftChild(leftChild);
        leftChild->setParent(temp);
    }
}

Order* Limit::getHeadOrder() const
{
    return headOrder;
}

float Limit::getLimitPrice() const
{
    return limitPrice;
}

int Limit::getSize() const
{
    return size;
}

int Limit::getTotalVolume() const
{
    return totalVolume;
}

bool Limit::getBuyOrSell() const
{
    return buyOrSell;
}

Limit* Limit::getParent() const
{
    return parent;
}

Limit* Limit::getLeftChild() const
{
    return leftChild;
}

Limit* Limit::getRightChild() const
{
    return rightChild;
}

void Limit::setParent(Limit* newParent)
{
    parent = newParent;
}

void Limit::setLeftChild(Limit* newLeftChild)
{
    leftChild = newLeftChild;
}

void Limit::setRightChild(Limit* newRightChild)
{
    rightChild = newRightChild;
}

void Limit::partiallyFillTotalVolume(int orderedShares)
{
    // Reduce total volume tracked at this limit when a child order is
    // partially or fully executed.
    totalVolume -= orderedShares;
}

// Append an Order to this limit's FIFO queue of resting orders. The limit
// maintains a head/tail linked list of Order objects; appending sets the
// order's parentLimit and next/prev pointers and updates size/volume
// invariants.
void Limit::append(Order *order)
{
        if (headOrder == nullptr) {
            headOrder = tailOrder = order;
        } else {
            tailOrder->nextOrder = order;
            order->prevOrder = tailOrder;
            order->nextOrder = nullptr;
            tailOrder = order;
        }
        size += 1;
        totalVolume += order->getShares();
        order->parentLimit = this;
}

void Limit::print() const
{
    std::cout << "Limit Price: " << limitPrice 
    << ", Limit Volume: " << totalVolume 
    << ", Limit Size: " << size 
    << std::endl;
}
