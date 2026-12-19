#include "TaxiRides/utils.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

namespace TaxiRides {
const std::string timeISOFormat = "%Y-%m-%dT%H:%M:%S";

// Convert ISO-8601 formatted string to int64_t
int64_t timestampStrToInt64(const std::string &input) {
  std::tm tmStruct{};
  std::istringstream ss(input);
  ss >> std::get_time(&tmStruct, timeISOFormat.c_str());

  // We do NOT want Daylight Savings adding 1 hour
  tmStruct.tm_isdst = -1;

  return static_cast<int64_t>(mktime(&tmStruct));
}

// Convert int_64 timestamp data to string ISO-8601 format
std::string int64ToTimestampStr(int64_t input) {
  char buffer[80];
  std::tm *tmStruct = std::localtime(static_cast<time_t *>(&input));
  strftime(buffer, sizeof(buffer), timeISOFormat.c_str(), tmStruct);
  return buffer;
}
} // namespace TaxiRides
