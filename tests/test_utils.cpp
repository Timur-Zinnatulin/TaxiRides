#include "TaxiRides/utils.hpp"
#include <catch2/catch_test_macros.hpp>

#include <chrono>

TEST_CASE("Old-style timestamp conversion works", "[utils]") {

  const std::string time_str = "2000-05-05T00:00:00";
  const int64_t time_int = 957470400;

  auto conv_int = timestampStrToInt64(time_str);
  REQUIRE(time_int == conv_int);

  auto conv_str = int64ToTimestampStr(time_int);
  REQUIRE(time_str == conv_str);
}

TEST_CASE("Timestamp conversion respects Arrow time units", "[utils]") {
  using namespace std::chrono;

  const auto time = sys_days{1970y / January / 1} + 1s + 234ms + 567us + 890ns;

  REQUIRE(toTimestamp(time, arrow::TimeUnit::SECOND) == 1);

  REQUIRE(toTimestamp(time, arrow::TimeUnit::MILLI) == 1234);

  REQUIRE(toTimestamp(time, arrow::TimeUnit::MICRO) == 1234567);

  REQUIRE(toTimestamp(time, arrow::TimeUnit::NANO) == 1234567890);
}
