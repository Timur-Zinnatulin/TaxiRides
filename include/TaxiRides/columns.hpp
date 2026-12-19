#pragma once

#include <string>
#include <vector>

namespace TaxiRides {
const std::string COL_PASSENGER_COUNT{"passenger_count"};
const std::string COL_PICKUP_TIME{"tpep_pickup_datetime"};
const std::string COL_DROPOFF_TIME{"tpep_dropoff_datetime"};
const std::string COL_TRIP_DISTANCE{"trip_distance"};

const std::vector<std::string> requiredCols = {
    COL_TRIP_DISTANCE, COL_DROPOFF_TIME, COL_PICKUP_TIME, COL_PASSENGER_COUNT};
} // namespace TaxiRides
