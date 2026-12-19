#pragma once

#include "TaxiRides/utils.hpp"

#include <arrow/status.h>

#include <string>
#include <unordered_map>

namespace TaxiRides {
class AverageDistances {

public:
  /**
   * Initializes the instance.
   * @param dataDir Path to the data directory that contains the files
   *                with Parquet data files.
   */
  arrow::Status init(const std::string &dataDir);

  /**
   * Calculates an average of all trip_distance fields for each distinct
   * passenger_count value for trips with tpep_pickup_datetime >= start
   * and tpep_dropoff_datetime <= end.
   * @return A map where key is passenger count and value is the average
   *         trip distance for this passenger count.
   */
  arrow::Result<std::unordered_map<int, double>>
  getAverageDistances(int64_t start, int64_t end);

  arrow::TimeUnit::type getTimeUnit() const { return _unitType; }

#ifdef QUERY_DEBUG
  /**
   * Demonstrative function purely for benchmarking the query
   */
  arrow::Status benchmark(int64_t start, int64_t end);
#endif

private:
  std::string _path{};
  TablePtr _table{};
  arrow::TimeUnit::type _unitType{};

  arrow::Result<TablePtr> _readDataset();
  arrow::Result<TablePtr> _removeInvalidRows(const TablePtr &table);
  arrow::Status _convertIndexToInt(TablePtr &table);
  arrow::Result<TablePtr> _sortDataset(const TablePtr &table);

  arrow::Result<std::unordered_map<int, double>>
  _convertToMap(const TablePtr &table);

  arrow::Result<std::unordered_map<int, double>>
  _getAverageDistances_impl(int64_t start, int64_t end, bool narrow);
};
} // namespace TaxiRides
