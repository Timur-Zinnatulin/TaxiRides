#include "TaxiRides/avg_distances.hpp"

#include <arrow/api.h>
#include <arrow/result.h>
#include <parquet/arrow/reader.h>
#include <parquet/properties.h>

using namespace TaxiRides;

int main() {
  AverageDistances avg;

  auto result = avg.init("data");

  if (!result.ok()) {
    return 1;
  }

  return 0;
}
