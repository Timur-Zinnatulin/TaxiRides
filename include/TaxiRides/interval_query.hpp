#pragma once

#include "TaxiRides/utils.hpp"

#include <arrow/acero/api.h>
#include <arrow/api.h>
#include <arrow/compute/api.h>

#include <arrow/scalar.h>
#include <arrow/status.h>

namespace TaxiRides {
// Narrows the range of scanned rows to only those whose tpep_pickup_datetime
// fits in the interval
//
// It is very quick thanks to our preprocessing efforts
arrow::Result<TablePtr> narrowRange(const TablePtr &table, int64_t query_start,
                                    int64_t query_end);

// Executes the interval query
// SQL signature of this query would be something like this:
//   SELECT passenger_count, AVG(trip_distance) FROM trip_data
//   WHERE tpep_pickup_datetime >= $1
//   AND tpep_dropoff_datetime <= $2
//   GROUP BY passenger_count;
//
// $1 and $2 are variable start and end points of the interval respectively
arrow::Result<TablePtr> intervalQuery(const TablePtr &table,
                                      int64_t query_start, int64_t query_end);
} // namespace TaxiRides
