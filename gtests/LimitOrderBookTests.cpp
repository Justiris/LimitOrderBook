#include <fstream>
#include <string>
#include <vector>
#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include "../include/Book.hpp"
#include "../include/OrderPipeline.hpp"
#include <gtest/gtest.h>


struct LimitOrderBookTest: public ::testing::Test
{
    Book* book;
    OrderPipeline* orderPipeline;

    virtual void SetUp() override{
        book = new Book();
        orderPipeline = new OrderPipeline(book);
    }

    virtual void TearDown() override{
        delete orderPipeline;
        delete book;
    }
};

// Order class tests
TEST(OrderTests, CreateOrderFields) {
    Order order(1, true, 100, 50.5f);
    EXPECT_EQ(order.getOrderId(), 1);
    EXPECT_TRUE(order.getBuyOrSell()); // sell
    EXPECT_EQ(order.getShares(), 100);
    EXPECT_FLOAT_EQ(order.getLimit(), 50.5f);
}

TEST(OrderTests, PartiallyFillOrderWithParentLimit) {
    // Create a Limit and an Order, append order to limit to set parentLimit
    Limit* limit = new Limit(123.4f, false);
    Order* order = new Order(42, false, 50, 123.4f);
    limit->append(order); // This sets order->parentLimit
    int initialVolume = limit->getTotalVolume();
    order->partiallyFillOrder(20);
    EXPECT_EQ(order->getShares(), 30);
    EXPECT_EQ(limit->getTotalVolume(), initialVolume - 20);
    delete order;
    delete limit;
}


// Limit class tests
TEST(LimitTests, CreateLimitFields) {
    Limit limit(100.0f, false);
    EXPECT_FLOAT_EQ(limit.getLimitPrice(), 100.0f);
    EXPECT_FALSE(limit.getBuyOrSell()); // buy
    EXPECT_EQ(limit.getSize(), 0);
    EXPECT_EQ(limit.getTotalVolume(), 0);
}

TEST(LimitTests, AppendOrderIncreasesSizeAndVolume) {
    Limit limit(101.0f, true);
    Order* order1 = new Order(10, true, 50, 101.0f);
    Order* order2 = new Order(11, true, 30, 101.0f);
    limit.append(order1);
    limit.append(order2);
    EXPECT_EQ(limit.getSize(), 2);
    EXPECT_EQ(limit.getTotalVolume(), 80);
    EXPECT_EQ(limit.getHeadOrder(), order1);
    delete order1;
    delete order2;
}

TEST(LimitTests, PartiallyFillTotalVolume) {
    Limit limit(102.0f, true);
    Order* order = new Order(12, true, 40, 102.0f);
    limit.append(order);
    limit.partiallyFillTotalVolume(10);
    EXPECT_EQ(limit.getTotalVolume(), 30);
    delete order;
}

// Book class tests
TEST(BookTests, AddLimitOrderCreatesLimitAndOrder) {
    Book book;
    EXPECT_EQ(book.searchOrderMap(1001), nullptr);
    EXPECT_EQ(book.searchLimitMaps(200.0f, false), nullptr);
    book.addLimitOrder(1001, false, 10, 200.0f);
    Order* order = book.searchOrderMap(1001);
    Limit* limit = book.searchLimitMaps(200.0f, false);
    ASSERT_NE(order, nullptr);
    ASSERT_NE(limit, nullptr);
    EXPECT_EQ(order->getShares(), 10);
    EXPECT_EQ(limit->getTotalVolume(), 10);
}

TEST(BookTests, CancelLimitOrderRemovesOrder) {
    Book book;
    book.addLimitOrder(1002, true, 20, 300.0f);
    EXPECT_NE(book.searchOrderMap(1002), nullptr);
    book.cancelLimitOrder(1002);
    EXPECT_EQ(book.searchOrderMap(1002), nullptr);
    // Limit may still exist if other orders are present, or be removed if empty
}

// Book market order and limitOrderAsMarketOrder tests
TEST(BookTests, MarketOrderHelperExecutesOrders) {
    Book book;
    // Add two sell orders at the same price
    book.addLimitOrder(2001, false, 10, 50.0f);
    book.addLimitOrder(2002, false, 15, 50.0f);
    // Execute a market buy for 20 shares
    book.addLimitOrder(3001,true, 20, 45.0f);
    // First order should be gone, second partially filled
    EXPECT_EQ(book.searchOrderMap(2001), nullptr);
    Order* remaining = book.searchOrderMap(2002);
    ASSERT_NE(remaining, nullptr);
    EXPECT_EQ(remaining->getShares(), 5);
}

TEST(BookTests, LimitOrderAsMarketOrderPartialFill) {
    Book book;
    book.addLimitOrder(4001, false, 10, 60.0f);
    book.addLimitOrder(5001,true, 25, 60.0f);
    Order* remaining = book.searchOrderMap(5001);
    // Only 10 shares available, so 15 should remain
    EXPECT_EQ(remaining->getShares(), 15);
    // The sell order should be gone
    EXPECT_EQ(book.searchOrderMap(4001), nullptr);
}

TEST(BookTests, LimitOrderAsMarketOrderFullFill) {
    Book book;
    book.addLimitOrder(4002, false, 10, 70.0f);
    book.addLimitOrder(4003, false, 10, 70.0f);
    book.addLimitOrder(5002, true, 20, 70.0f);
    Order* remaining = book.searchOrderMap(5002);
    // All shares should be filled
    EXPECT_EQ(remaining->getShares(), 0);
    EXPECT_EQ(book.searchOrderMap(4002), nullptr);
    EXPECT_EQ(book.searchOrderMap(4003), nullptr);
}

// AVL tree traversal tests with 10 trades
TEST(BookTests, AVLTreeTraversalWithTenTrades) {
    Book book;
    std::vector<float> prices = {100, 90, 110, 80, 120, 95, 105, 85, 115, 125};
    for (int i = 0; i < 10; ++i) {
        book.addLimitOrder(i+1, false, 10, prices[i]);
    }
    std::vector<float> inorder = book.inOrderTreeTraversal(book.getBuyTree());
    
    ASSERT_EQ(inorder.size(), 10);
    // Inorder traversal should be sorted
    for (size_t i = 1; i < inorder.size(); ++i) {
        EXPECT_LT(inorder[i-1], inorder[i]);
    }
    std::vector<float> preorder = book.preOrderTreeTraversal(book.getBuyTree());
    ASSERT_EQ(preorder.size(), 10);
    // The root should be the median for a balanced AVL tree (here, 100)
    EXPECT_EQ(preorder[0], 100);
    std::vector<float> postorder = book.postOrderTreeTraversal(book.getBuyTree());
    ASSERT_EQ(postorder.size(), 10);
    // The last element in postorder should be the root (100)
    EXPECT_EQ(postorder[9], 100);
}

// Combined Order and Book tests
TEST(OrderBookIntegration, AddOrdersUpdatesBook) {
    Book book;
    book.addLimitOrder(1, false, 10, 90.0f);
    book.addLimitOrder(2, false, 20, 100.0f);
    book.addLimitOrder(3, true, 15, 110.0f);
    // Check orders exist
    EXPECT_NE(book.searchOrderMap(1), nullptr);
    EXPECT_NE(book.searchOrderMap(2), nullptr);
    EXPECT_NE(book.searchOrderMap(3), nullptr);
    // Check limits exist and are updated
    Limit* buyLimit = book.searchLimitMaps(100.0f, false);
    ASSERT_NE(buyLimit, nullptr);
    EXPECT_EQ(buyLimit->getSize(), 1);
    EXPECT_EQ(buyLimit->getTotalVolume(), 20);
    Limit* sellLimit = book.searchLimitMaps(110.0f, true);
    ASSERT_NE(sellLimit, nullptr);
    EXPECT_EQ(sellLimit->getSize(), 1);
    EXPECT_EQ(sellLimit->getTotalVolume(), 15);
    EXPECT_EQ(book.getLowestSell()->getLimitPrice(), 110.0f);
    EXPECT_EQ(book.getHighestBuy()->getLimitPrice(), 100.0f);
    book.addLimitOrder(4, true, 25, 100.0f);
    EXPECT_EQ(book.getLowestSell()->getLimitPrice(), 100.0f);
    EXPECT_EQ(book.getHighestBuy()->getLimitPrice(), 90.0f);
}

TEST(OrderBookIntegration, CancelOrderUpdatesBook) {
    Book book;
    book.addLimitOrder(1, true, 10, 100.0f);
    book.addLimitOrder(2, true, 20, 100.0f);
    book.cancelLimitOrder(1);
    // Order 1 should be gone
    EXPECT_EQ(book.searchOrderMap(1), nullptr);
    // Limit should still exist with one order
    Limit* buyLimit = book.searchLimitMaps(100.0f, true);
    ASSERT_NE(buyLimit, nullptr);
    EXPECT_EQ(buyLimit->getSize(), 1);
    EXPECT_EQ(buyLimit->getTotalVolume(), 20);
}

TEST(OrderBookIntegration, ExecuteOrderRemovesFromBook) {
    Book book;
    book.addLimitOrder(1, false, 10, 120.0f);
    // Execute a market buy for 10 shares, should remove order 1
    
    book.addLimitOrder(2, true, 10, 100.0f);
    EXPECT_EQ(book.searchOrderMap(1), nullptr);
    // Limit should be removed if empty
    EXPECT_EQ(book.searchLimitMaps(120.0f, false), nullptr);
}

// Helper to read file lines into vector
std::vector<std::string> readFileLines(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

TEST(OrderPipelineIntegration, ProcessTestFileAndCheckOutput) {
    Book* book = new Book();
    OrderPipeline pipeline(book);
    pipeline.processOrdersFromFile("../data/test.txt");
    std::vector<std::string> actual = readFileLines("../data/output.csv");
    std::vector<std::string> expected = readFileLines("../data/testOutput.txt");
    ASSERT_EQ(actual.size(), expected.size());
    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(actual[i], expected[i]);
    }
    delete book;
}