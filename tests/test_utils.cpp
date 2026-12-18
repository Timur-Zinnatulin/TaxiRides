#include "TaxiRides/utils.hpp"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Time conversion works") {

  const std::string time_str = "2000-05-05T00:00:00";
  const int64_t time_int = 957470400;

  auto conv_int = timestampStrToInt64(time_str);
  REQUIRE(time_int == conv_int);

  auto conv_str = int64ToTimestampStr(time_int);
  REQUIRE(time_str == conv_str);
}
