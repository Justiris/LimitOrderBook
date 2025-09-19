#ifndef ORDERPIPELINE_HPP
#define ORDERPIPELINE_HPP

#include <ostream>

class Book;

class OrderPipeline {
public:
    static std::ostream* logStream;
private:
    Book* book;

    void processAddOrderRequest(std::istringstream& iss);
    void processCancelOrderRequest(std::istringstream& iss);

public:
    OrderPipeline(Book* book);
    void processOrdersFromFile(const std::string& filename);
};

#endif