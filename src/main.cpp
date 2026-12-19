#include "TaxiRides/avg_distances.hpp"
#include "TaxiRides/utils.hpp"

#include <arrow/api.h>
#include <arrow/result.h>
#include <parquet/arrow/reader.h>
#include <parquet/properties.h>

#include <iostream>

int main() {
  using namespace TaxiRides;
  using namespace std::chrono;

  AverageDistances avg;

  auto result = avg.init("data");

  if (!result.ok()) {
    std::cout << "ERROR: " << result.message();
    return 1;
  }

#ifdef QUERY_DEBUG
  auto start = sys_days{January / 1 / 2020} + 0h + 0min + 0s;
  auto end = sys_days{December / 31 / 2020} + 23h + 59min + 59s;

  std::cout << "Start time: " << start << '\n';
  std::cout << "End time:   " << end << "\n\n";

  auto status = avg.benchmark(toTimestamp(start, avg.getTimeUnit()),
                              toTimestamp(end, avg.getTimeUnit()));
  if (!status.ok()) {
    std::cout << "ERROR: " << status.message();
    return 1;
  }
#endif

  return 0;
}
