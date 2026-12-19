#include "TaxiRides/avg_distances.hpp"
#include "TaxiRides/columns.hpp"
#include "TaxiRides/file_reader.hpp"
#include "TaxiRides/interval_query.hpp"
#include "TaxiRides/utils.hpp"

#include <arrow/compute/api.h>
#include <arrow/compute/api_vector.h>
#include <arrow/compute/exec.h>
#include <arrow/compute/initialize.h>
#include <arrow/compute/ordering.h>
#include <arrow/record_batch.h>
#include <arrow/result.h>
#include <arrow/status.h>
#include <arrow/table.h>

#include <arrow/type_fwd.h>
#include <iomanip>
#include <iostream>
#include <memory>
#include <ostream>
#include <unordered_map>

namespace TaxiRides {

arrow::Result<TablePtr>
AverageDistances::_removeInvalidRows(const TablePtr &table) {
  namespace ac = arrow::compute;

  auto counts = table->GetColumnByName(COL_PASSENGER_COUNT);
  auto startTimes = table->GetColumnByName(COL_PICKUP_TIME);
  auto endTimes = table->GetColumnByName(COL_DROPOFF_TIME);
  auto distances = table->GetColumnByName(COL_TRIP_DISTANCE);

  if (!counts || !startTimes || !endTimes) {
    return arrow::Status::Invalid("Missing columns!");
  }

  // Exclude NaNs and +/- inf trip_distance
  ARROW_ASSIGN_OR_RAISE(auto finite_distance_mask,
                        ac::CallFunction("is_finite", {distances}));

  // We want only positive distance rides. No backpedaling!
  //
  // Zero-distance rides could possibly exist. Maybe you sat in a traffic jam
  // and decided to end the ride
  ARROW_ASSIGN_OR_RAISE(
      auto non_negative_distance_mask,
      ac::CallFunction("greater_equal", {distances, arrow::Datum(0)}));

  // Require all distance conditions
  ARROW_ASSIGN_OR_RAISE(auto distance_mask,
                        ac::CallFunction("and", {finite_distance_mask,
                                                 non_negative_distance_mask}));

  // Exclude NaNs and +/- inf passenger_count
  ARROW_ASSIGN_OR_RAISE(auto finite_passenger_mask,
                        ac::CallFunction("is_finite", {counts}));

  // Taxi rides without any passengers sound wrong
  //
  // (I know there are plenty of those in the dataset)
  ARROW_ASSIGN_OR_RAISE(auto positive_passenger_mask,
                        ac::CallFunction("greater", {counts, arrow::Datum(0)}));

  // Require all passenger conditions
  ARROW_ASSIGN_OR_RAISE(auto passenger_mask,
                        ac::CallFunction("and", {finite_passenger_mask,
                                                 positive_passenger_mask}));
  // Require start <= end
  ARROW_ASSIGN_OR_RAISE(auto interval_mask,
                        ac::CallFunction("less_equal", {startTimes, endTimes}));

  // Require all conditions
  ARROW_ASSIGN_OR_RAISE(
      auto submask, ac::CallFunction("and", {distance_mask, passenger_mask}));

  ARROW_ASSIGN_OR_RAISE(auto mask,
                        ac::CallFunction("and", {submask, interval_mask}));

  std::cout << "Filtering dataset..." << std::flush;

  const auto start = std::chrono::steady_clock::now();
  ARROW_ASSIGN_OR_RAISE(auto result, ac::Filter(arrow::Datum(table), mask));

  const auto end = std::chrono::steady_clock::now();
  std::cout << " done!\n\n";

  const std::chrono::duration<double, std::milli> elapsed = end - start;

  if (debugOutput)
    std::cout << "Elapsed filter time: " << elapsed.count() << " ms\n\n";

  return result.table();
}

// Since our passenger_count column is double (for some reason...)
// We convert it to int32 for consistency
arrow::Status AverageDistances::_convertIndexToInt(TablePtr &table) {
  namespace ac = arrow::compute;

  int index = table->schema()->GetFieldIndex(COL_PASSENGER_COUNT);

  if (index < 0) {
    return arrow::Status::Invalid("Missing passenger count");
  }

  ARROW_ASSIGN_OR_RAISE(
      auto casted,
      ac::Cast(arrow::Datum(table->column(index)), arrow::int32()));

  ARROW_ASSIGN_OR_RAISE(
      table,
      table->SetColumn(index, table->field(index)->WithType(arrow::int32()),
                       casted.chunked_array()));

  return arrow::Status::OK();
}

// Sorts the dataset by tpep_pickup_datetime
//
// We do it because this lets us greatly optimize our scans
// because we can automatically pick a contiguous slice of memory
// based on start_time of our query
arrow::Result<TablePtr> AverageDistances::_sortDataset(const TablePtr &table) {
  namespace ac = arrow::compute;

  ac::SortOptions options(
      {ac::SortKey(COL_PICKUP_TIME, ac::SortOrder::Ascending)});

  std::cout << "Sorting dataset..." << std::flush;

  const auto start = std::chrono::steady_clock::now();
  ARROW_ASSIGN_OR_RAISE(auto indices,
                        ac::SortIndices(arrow::Datum(table), options));

  ARROW_ASSIGN_OR_RAISE(auto sorted, ac::Take(arrow::Datum(table), indices));
  const auto end = std::chrono::steady_clock::now();

  std::cout << " done!\n\n";

  const std::chrono::duration<double, std::milli> elapsed = end - start;

  if (debugOutput)
    std::cout << "Elapsed sort time: " << elapsed.count() << " ms\n\n";

  return sorted.table()->CombineChunks();
}

// Convert the resulting arrow::Table to an unordered_map
arrow::Result<std::unordered_map<int, double>>
AverageDistances::_convertToMap(const TablePtr &table) const {
  std::unordered_map<int, double> result{};

  arrow::TableBatchReader reader(*table);

  std::shared_ptr<arrow::RecordBatch> batch;

  while (true) {
    ARROW_RETURN_NOT_OK(reader.ReadNext(&batch));

    if (!batch) {
      break;
    }

    auto ids = std::static_pointer_cast<arrow::Int32Array>(
        batch->GetColumnByName(COL_PASSENGER_COUNT));

    auto averages = std::static_pointer_cast<arrow::DoubleArray>(
        batch->GetColumnByName("average"));

    const int32_t *keys = ids->raw_values();
    const double *values = averages->raw_values();

    for (int64_t i = 0; i < batch->num_rows(); ++i) {
      result.emplace(keys[i], values[i]);
    }
  }

  return result;
}

// Initializing function for the whole interface
// Read all relevant files and index them for efficient search
arrow::Status AverageDistances::init(const std::string &dataDir) {
  _path = dataDir;

  auto &parquetReader = FileReader::Instance();

  const auto totalStart = std::chrono::steady_clock::now();

  // Initialize arrow::compute functions for later use
  ARROW_RETURN_NOT_OK(arrow::compute::Initialize());

  // Read the dataset from the input folder
  ARROW_ASSIGN_OR_RAISE(auto table, parquetReader.readDataset(_path));

  ARROW_ASSIGN_OR_RAISE(table, _removeInvalidRows(table));

  ARROW_RETURN_NOT_OK(_convertIndexToInt(table));

  ARROW_ASSIGN_OR_RAISE(table, _sortDataset(table));

  const auto totalEnd = std::chrono::steady_clock::now();
  const std::chrono::duration<double, std::milli> totalElapsed =
      totalEnd - totalStart;
  if (debugOutput)
    std::cout << "Total elapsed time: " << totalElapsed.count() << " ms\n";

  _table = std::move(table);
  if (debugOutput)
    std::cout << "Final number of rows: " << _table->num_rows() << "\n\n";

  _unitType = std::static_pointer_cast<arrow::TimestampType>(
                  _table->GetColumnByName(COL_PICKUP_TIME)->type())
                  ->unit();

  return arrow::Status::OK();
}

/**
 * Calculates an average of all trip_distance fields for each distinct
 * passenger_count value for trips with tpep_pickup_datetime >= start
 * and tpep_dropoff_datetime <= end.
 * @return A map where key is passenger count and value is the average
 *         trip distance for this passenger count.
 */
arrow::Result<std::unordered_map<int, double>>
AverageDistances::getAverageDistances(int64_t start, int64_t end) const {
  return _getAverageDistances_impl(start, end, true);
}

#ifdef QUERY_DEBUG
arrow::Status AverageDistances::benchmark(int64_t start, int64_t end) const {

  const auto slow_start = std::chrono::steady_clock::now();
  ARROW_ASSIGN_OR_RAISE(auto result_slow,
                        _getAverageDistances_impl(start, end, false));
  const auto slow_end = std::chrono::steady_clock::now();

  const auto fast_start = std::chrono::steady_clock::now();
  ARROW_ASSIGN_OR_RAISE(auto result_fast,
                        _getAverageDistances_impl(start, end, true));
  const auto fast_end = std::chrono::steady_clock::now();

  // Comparator function for doubles because they are a pain to compare
  auto logically_equal = [](double a, double b, double error_factor = 1e-12) {
    return a == b || std::abs(a - b) < error_factor;
  };
  if (result_fast.size() != result_slow.size())
    return arrow::Status::Invalid(
        "Benchmark failed: different number of groups");

  // Compare results
  for (auto &[pass_fast, avg_fast] : result_fast) {
    if (!result_slow.contains(pass_fast) ||
        !logically_equal(avg_fast, result_slow[pass_fast])) {
      return arrow::Status::Invalid(
          "Benchmark failed: queries returned different results");
    }
  }

  const std::chrono::duration<double, std::milli> slow_elapsed =
      slow_end - slow_start;
  const std::chrono::duration<double, std::milli> fast_elapsed =
      fast_end - fast_start;

  std::cout << "Full table scan time:     " << slow_elapsed << "\n";
  std::cout << "Narrowed table scan time: " << fast_elapsed << "\n";
  std::cout << "Speedup factor: x" << std::setprecision(4)
            << slow_elapsed / fast_elapsed << "\n";

  return arrow::Status::OK();
}
#endif

arrow::Result<std::unordered_map<int, double>>
AverageDistances::_getAverageDistances_impl(int64_t start, int64_t end,
                                            bool narrow) const {

  if (!_table) {
    return arrow::Status::Invalid(
        "AverageDistances has not yet been initialized");
  }

  TablePtr candidates{};
  // Narrow the range of search to only relevant pickup_times
  // Since we sorted them during preprocessing, range selection comes down to 2
  // binary searches
  //
  // Since this view is non-owning, we also do not consume extra memory
  if (narrow) {
    ARROW_ASSIGN_OR_RAISE(candidates, narrowRange(_table, start, end));
  } else {
    candidates = _table;
  }

  // Calculate the actual result on our slice
  ARROW_ASSIGN_OR_RAISE(auto queryResult,
                        intervalQuery(candidates, start, end));

  // Our query returned a TablePtr, so it needs to be converted to a map
  ARROW_ASSIGN_OR_RAISE(auto result, _convertToMap(queryResult));

  return result;
}
} // namespace TaxiRides
