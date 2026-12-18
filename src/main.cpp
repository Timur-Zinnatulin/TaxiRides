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

  auto start = sys_days{January / 1 / 2020} + 0h + 0min + 0s;
  auto end = sys_days{December / 31 / 2020} + 23h + 59min + 59s;

  std::cout << "Start time: " << start << '\n';
  std::cout << "End time:   " << end << "\n\n";

  const auto totalStart = std::chrono::steady_clock::now();
  auto resultMap =
      avg.getAverageDistances(toTimestamp(start, avg.getTimeUnit()),
                              toTimestamp(end, avg.getTimeUnit()));
  const auto totalEnd = std::chrono::steady_clock::now();

  if (!resultMap.ok()) {
    std::cout << "ERROR: " << resultMap.status().message();
    return 1;
  }

  for (const auto &[passengers, avg_dist] : *resultMap) {
    std::cout << "Passengers: " << passengers << ", Average: " << avg_dist
              << "\n";
  }

  const std::chrono::duration<double, std::milli> totalElapsed =
      totalEnd - totalStart;
  std::cout << "Total elapsed time: " << totalElapsed.count() << " ms\n";

  return 0;
}
