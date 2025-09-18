#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include "../include/Book.hpp"
#include "../include/OrderPipeline.hpp"
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <iostream>
std::ostream* OrderPipeline::logStream = nullptr;

OrderPipeline::OrderPipeline(Book* book) : book(book) {}

void OrderPipeline::processOrdersFromFile(const std::string& filename) 
{
    /*
    process orders from file, read first value in each line to determine type.
    0: AddOrderRequest (input)
    1: CancelOrderRequest (input)
    2: TradeEvent (output)
    3: OrderFullyFilled (output)
    4: OrderPartiallyFilled (output)
    */
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return;
    }

    std::ofstream csvFile("../data/output.csv", std::ios::trunc); // Open in append mode
    if (!csvFile.is_open()) {
        std::cerr << "Error opening CSV file for writing." << std::endl;
        return;
    }
    // Initialize logStream and propagate to Book, Limit, Order
    logStream = &csvFile;
    Book::setLogStream(logStream);
    Limit::setLogStream(logStream);
    Order::setLogStream(logStream);

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string orderType;
        iss >> orderType;

        auto start = std::chrono::steady_clock::now();
        if (orderType == "0") processAddLimitOrder(iss);
        else if (orderType == "1") processCancelLimitOrder(iss);
        else std::cerr << "Unknown order type: " << orderType << std::endl;

        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        
        /*
        if (orderType == "0")
        {
            csvFile << orderType << "," << duration.count() << "," << 0 << "," << book->AVLTreeBalanceCount << std::endl;
        } else {
            csvFile << orderType << "," << duration.count() << "," << book->executedOrdersCount << ","  << book->AVLTreeBalanceCount << std::endl;
        }
        */
    }
    file.close();
    csvFile.close();
}

void OrderPipeline::processAddLimitOrder(std::istringstream& iss) {
    int orderId, shares;
    float limitPrice;
    bool buyOrSell;
    iss >> orderId >> buyOrSell >> shares >> limitPrice;
    book->addLimitOrder(orderId, buyOrSell, shares, limitPrice);
}

void OrderPipeline::processCancelLimitOrder(std::istringstream& iss) {
    int orderId;
    iss >> orderId;
    book->cancelLimitOrder(orderId);
}