#include "TaxiRides/avg_distances.hpp"
#include "TaxiRides/utils.hpp"

#include <arrow/api.h>
#include <arrow/result.h>
#include <parquet/arrow/reader.h>
#include <parquet/properties.h>

#include <iostream>

using namespace TaxiRides;
using namespace std::chrono;

#ifdef QUERY_DEBUG
void benchmarkPrintStart(const std::string &dur) {
  std::cout << "Benchmark: " << dur << "\n";
  std::cout << "=======================\n";
}

void benchmarkPrintEnd(void) { std::cout << "=======================\n\n"; }

const std::vector<std::string> durations = {
    "1 year", "6 months", "1 month", "1 week", "1 day", "12 hours", "1 hour"};

auto startDate = sys_days{January / 1 / 2020};

const std::vector<sys_time<hours>> endDates =
    {sys_days{January / 1 / 2021},             // 1 year
     sys_days{July / 1 / 2020},                // 6 months
     sys_days{February / 1 / 2020},            // 1 month
     sys_days{January / 8 / 2020},             // 1 week
     sys_days{January / 2 / 2020},             // 1 day
     sys_days{January / 1 / 2020} + hours{12}, // 12 hours
     sys_days{January / 1 / 2020} + hours{1}}  // 1 hour
;

void performBenchmarks(AverageDistances &avg, size_t index) {

  benchmarkPrintStart(durations[index]);
  auto status = avg.benchmark(toTimestamp(startDate, avg.getTimeUnit()),
                              toTimestamp(endDates[index], avg.getTimeUnit()));
  if (!status.ok()) {
    std::cout << "ERROR: " << status.message();
    return;
  }
  benchmarkPrintEnd();
}
#endif

int main() {
#ifdef QUERY_DEBUG
  if (durations.size() != endDates.size()) {
    std::cout << "ERROR: durations and endDates sizes are mismatched!\n";
    return 1;
  }
  AverageDistances avg;

  auto result = avg.init("data");

  if (!result.ok()) {
    std::cout << "ERROR: " << result.message();
    return 1;
  }

  for (size_t i = 0; i < durations.size(); ++i) {
    performBenchmarks(avg, i);
  }

#else
  std::cout
      << "Non-debug version of this executable does nothing, exiting...\n";
#endif

  return 0;
}
