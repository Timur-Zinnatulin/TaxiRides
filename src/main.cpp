#include "TaxiRides/index.hpp"

#include <arrow/api.h>
#include <parquet/arrow/reader.h>
#include <parquet/properties.h>

#include <iostream>

int main() {
  std::cout << arrow::int64()->ToString() << '\n';

  parquet::ReaderProperties properties;

  std::cout << "Arrow and Parquet linked successfully!" << '\n';
  std::cout << "Hello Taxi World!" << '\n';

  return 0;
}
