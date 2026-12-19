#pragma once

#include <arrow/api.h>
#include <arrow/type.h>

#include <chrono>
#include <memory>
#include <string>

namespace TaxiRides {
#ifdef QUERY_DEBUG
inline bool debugOutput = true;
#else
inline bool debugOutput = false;
#endif
using TablePtr = std::shared_ptr<arrow::Table>;
using SchemaPtr = std::shared_ptr<arrow::Schema>;

// Old-style string-int64 conversion variant
int64_t timestampStrToInt64(const std::string &input);
std::string int64ToTimestampStr(int64_t input);

// New-style (C++20) timestamp conversion
// template <typename Duration>
// int64_t toTimestamp(std::chrono::sys_time<Duration> time,
//                     arrow::TimeUnit::type unit);

template <typename Duration>
int64_t toTimestamp(std::chrono::sys_time<Duration> time,
                    arrow::TimeUnit::type unit) {
  using namespace std::chrono;

  const auto duration = time.time_since_epoch();

  switch (unit) {
  case arrow::TimeUnit::SECOND:
    return duration_cast<seconds>(duration).count();

  case arrow::TimeUnit::MILLI:
    return duration_cast<milliseconds>(duration).count();

  case arrow::TimeUnit::MICRO:
    return duration_cast<microseconds>(duration).count();

  case arrow::TimeUnit::NANO:
    return duration_cast<nanoseconds>(duration).count();
  }

  throw std::invalid_argument("Unsupported timestamp unit");
}
} // namespace TaxiRides
