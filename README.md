# Limit Order Book Implmentation

This is an efficient c++ implementation of reconstructing a Limit Order Book utilizing AVL tree. Testing data is sourced from https://github.com/martinobdl/ITCH where I picked order message data for AAPL on 12/30/2019. During testing, my implementation handled 1.5mm messages in 1.5s.

# Folder Structure

```
LIMITORDERBOOK
│
└───build     (dependency and object files)
│
└───data      (testing data)
│
└───gtests    (.cpp for tests)
│
└───include   (.hpp for main program)
│
└───src       (.cpp for main program)

```

# Architecture

```cpp
Order
    int idNumber;
    bool buyOrSell;
    int shares;
    float limit;
    Order *nextOrder;
    Order *prevOrder;
    Limit *parentLimit;

Limit
    float limitPrice;
    bool buyOrSell;
    int size;
    int totalVolume;
    Limit *parent;
    Limit *leftChild;
    Limit *rightChild;
    Order *headOrder;
    Order *tailOrder;

Book
    Limit *buyTree;
    Limit *sellTree;
    Limit *lowestSell;
    Limit *highestBuy;

    unordered_map<int, Order*> orderMap;
    unordered_map<int, Limit*> limitBuyMap;
    unordered_map<int, Limit*> limitSellMap;
```

The idea is to have a binary tree of Limit objects sorted by limitPrice, each of which is itself a doubly linked list of Order objects.  Each side of the book, the buy Limits and the sell Limits, should be in separate trees so that the inside of the book corresponds to the end and beginning of the buy Limit tree and sell Limit tree, respectively.  Each order is also an entry in a map keyed off idNumber, and each Limit is also an entry in a map keyed off limitPrice.

With this structure you can easily implement these key operations with good performance:

● Determining whether an AddOrderRequest results in a match

Considering getBestBid/Offer takes O(1), AddOrderRequest takes O(1) 

● Removing filled orders from the order book

As orders are stored as map with idNumber as key and together form a double linked list for each limit price, it takes O(1) to remove filled orders

● Removing canceled orders (via CancelOrderRequest)

Similarly it takes O(1) to remove canceled orders.

The bottleneck here is that we need to rebalance the binary search tree when an order with a new limit price is added, this action takes O(logN) (N as number of unique limit prices in orderbook). In my implementation, this rebalance is ensured by using AVL tree. 

As mentioned in [1], we could also make orderBook a sparse array instead of a tree.  This will give O(1) always for add operations, but at the cost of making deletion/execution of the last order at the inside limit O(M) as Book.lowestSell/highestBuy have to be updated. A quick count over the AAPL 12/30/2019 order messages shows that for 1.5mm AddOrderRequest and CancelOrderRequest combined, we have 140k executions but only 401 times when an order is added with a new price. Considering this, I believe spend O(logN) for adding new limits would be a good trade off for ensuring O(1) when making execution/deletion.

## Running Instruction
```sh
git clone https://github.com/Justiris/LimitOrderBook.git
cd LimitOrderBook
mkdir build
cd build
cmake..
cmake --build .
```

this will create two executables
```sh
./LimitOrderBook  #for running the program
./gtests/LimitOrderBookTests  #for testing
```

An output file will be created as /data/output.txt which contains output messaged required.

2: TradeEvent (output)

3: OrderFullyFilled (output)

4: OrderPartiallyFilled (output)

Please note in the gtest folders there are unit tests in order to test the principal components of the code, they are the Google c++ unittesting libraries. I used CMake's FetchContent module to include googletest in case it's not installed.
```
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
```

## Test Data
Test data are sourced from [2] with raw data 12302019.NASDAQ_ITCH50.gz downloaded from https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/. I picked AAPL for testing as it's liquid and contains over 1m messages. I aggregated original messages with following logics.

original messages have 6 types, 'A','D','E','P','R' and 'C'.
| time | type | id     | side                   | size                                                        | price                                      | cancSize                      | execSize                    | oldId        | oldSize                           | oldPrice                          | MPID                                                 |
|------|------|--------|------------------------|-------------------------------------------------------------|--------------------------------------------|-------------------------------|-----------------------------|--------------|-----------------------------------|-----------------------------------|------|
| ...  | A    | ...    | ...                    | added size                                                  | limit price of the add order               | -                             | -                           | -            | -                                 | -                                 | mpid of the market partecipant who issued the order  |
| ...  | D    | ...    | ...                    | remaining size after the deletion (may be total or partial) | price of the original order                | canceled size by the message | -                           | -            | -                                 | -                                 | mpid of the market partecipant who deleted the order |
| ...  | E    | ...    | ...                    | remaining size after the execution                          | price of the order being executed          | -                             | size being executed         | -            | -                                 | -                                 | mpid of the mp whos resting order is being executed |
| ...  | P    | ...    | ...                    | execution of an hidden order                                | price of the execution                     | -                             | size of the hidden execution | -            | -                                 | -                                 | - |
| ...  | R    | new id | equal to the old order | new size                                                    | new limit size                             | -                             | -                           | old order id | size of the order being replaced  | price of the order being replaced | same as the old order (if any) |
| ...  | C    | ...    | ...                    | remaining size after the execution                          | price at which the order is being executed | -                             | -                           | -            | -                                 | original price of the order       | the mpid of the executed order |

messages with type 'A' and 'R' are taken as addOrderRequest directly while messaged with type 'D' are taken as cancelOrderRequest. Messages with type 'E','P','C' are aggregated using lowest execution price as order price for sell or highest execution price as order price for buy. Particularly messages with type 'P' are added with orderId as '0' considering they are hidden orders. Aggregation is done by data/testDataGenerator.py but since raw data is removed, you cannot simply run it. 

## Further Improvment

### 1. **Optimizing the AVL Tree Structure**

* **Self-balancing vs. Optimized Insertions**: Instead of strictly balancing the tree after each insertion or deletion, we could implement a more heuristic balancing approach for different trading scenarios (e.g., balance less aggressively during periods of low activity).
* **Lazy Deletion**: Instead of immediately deleting orders from the AVL tree, we could implement lazy deletion, where orders are marked as removed and actually cleaned up only after they are no longer needed, reducing the overhead for high-frequency order cancellations especially considering we have 40% of total messages are cancellations request.
* **Range Queries and Order Matching**: When market is volatile, the price range could be large which makes the tree very large. In this case we could augment the tree with additional indexing strategies or use hybrid trees like **B+ Trees**, which are more efficient for range queries.

### 2. **Memory Allocation**

* **Pre-Execution Caching**: For liquid stocks, a lot of executions happen within a small range of price levels. We could implement an in-memory cache for frequently accessed price levels or order information to reduce search time.
* **Memory Pool for Order Objects**: Instead of allocating memory for each order individually, we can preallocate a large memory pool for orders, reusing memory when orders are cancelled or completed. This helps mitigate memory fragmentation and improves cache locality.

### 3. **Architectural Enhancements**

* **Snapshotting**: To ensure durability, we could periodically take snapshots of the LOB’s state and store them in persistent storage. This is useful for recovering in the event of a failure or crash.

### 4. **Scalability Measures**

* **Parallelized Order Book Updates**: Instead of performing all updates in a single thread, we could break down buy and sell updates into discrete tasks that can be processed in parallel. If we have supported range queries for order book, orders from different ranges could be handled in parallel as well.


## Reference
[1] http://howtohft.wordpress.com/2011/02/15/how-to-build-a-fast-limit-order-book/

[2] https://github.com/martinobdl/ITCH

