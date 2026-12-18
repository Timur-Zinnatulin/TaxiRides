#pragma once

#include <array>
#include <string_view>

constexpr std::string_view COL_PASSENGER_COUNT{"passenger_count"};
constexpr std::string_view COL_PICKUP_TIME{"tpep_pickup_datetime"};
constexpr std::string_view COL_DROPOFF_TIME{"tpep_dropoff_datetime"};
constexpr std::string_view COL_TRIP_DISTANCE{"trip_distance"};

constexpr std::array requiredCols = {COL_TRIP_DISTANCE, COL_DROPOFF_TIME,
                                     COL_PICKUP_TIME, COL_PASSENGER_COUNT};
