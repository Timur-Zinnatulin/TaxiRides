#include "TaxiRides/file_reader.hpp"
#include "TaxiRides/index.hpp"

#include <arrow/api.h>
#include <parquet/arrow/reader.h>
#include <parquet/properties.h>

#include <iostream>

int main() {
  auto result = TaxiRides::FileReader::Instance().GetSchema(
      "data/yellow_tripdata_2020-01.parquet");

  if (!result.ok()) {
    std::cerr << result.status().ToString() << '\n';
    return 1;
  }

  auto schema = result.ValueOrDie();

  std::cout << schema->ToString() << '\n';

  return 0;
}
