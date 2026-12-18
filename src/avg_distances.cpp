#include "TaxiRides/avg_distances.hpp"
#include "TaxiRides/columns.hpp"
#include "TaxiRides/file_reader.hpp"

#include <arrow/compute/api.h>
#include <arrow/compute/api_vector.h>
#include <arrow/compute/exec.h>
#include <arrow/compute/initialize.h>
#include <arrow/compute/ordering.h>
#include <arrow/result.h>
#include <arrow/status.h>
#include <arrow/table.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

namespace TaxiRides {

arrow::Result<TablePtr> AverageDistances::_readDataset() {
  namespace fs = std::filesystem;
  auto &parquetReader = FileReader::Instance();
  const fs::path folder{_path};
  std::vector<fs::path> files{};

  for (const auto &entry : fs::directory_iterator{folder}) {
    if (entry.is_regular_file() && entry.path().extension() == ".parquet") {

      if (!parquetReader.verifyParquet(entry.path().string())) {
        continue;
      }
      files.push_back(entry.path());
    }
  }

  if (files.empty()) {
    return arrow::Status::Invalid("No .parquet files found in ", _path);
  }

  std::sort(files.begin(), files.end());

  std::vector<TablePtr> tables;
  tables.reserve(files.size());
  size_t sumRows = 0;

  const auto start = std::chrono::steady_clock::now();

  for (const auto &file : files) {
    ARROW_ASSIGN_OR_RAISE(auto table, parquetReader.readAndFilterParquet(file));

    std::cout << file.string() << ": " << table->num_rows() << " valid rows\n";
    sumRows += table->num_rows();

    tables.push_back(std::move(table));
  }
  const auto end = std::chrono::steady_clock::now();

  std::cout << "Total: " << sumRows << " valid rows\n";

  const std::chrono::duration<double, std::milli> elapsed = end - start;
  std::cout << "Elapsed read time: " << elapsed.count() << " ms\n\n";

  ARROW_ASSIGN_OR_RAISE(auto result, arrow::ConcatenateTables(tables));

  return result;
}

arrow::Result<TablePtr>
AverageDistances::_removeInvalidRows(const TablePtr &table) {
  namespace ac = arrow::compute;

  auto counts =
      table->GetColumnByName(static_cast<std::string>(COL_PASSENGER_COUNT));
  auto startTimes =
      table->GetColumnByName(static_cast<std::string>(COL_PICKUP_TIME));
  auto endTimes =
      table->GetColumnByName(static_cast<std::string>(COL_DROPOFF_TIME));

  if (!counts || !startTimes || !endTimes) {
    return arrow::Status::Invalid("Missing columns!");
  }

  // Exclude NaNs and +/- inf
  ARROW_ASSIGN_OR_RAISE(auto finite_mask,
                        ac::CallFunction("is_finite", {counts}));

  // Require start <= end
  ARROW_ASSIGN_OR_RAISE(auto interval_mask,
                        ac::CallFunction("less_equal", {startTimes, endTimes}));

  // Require both conditions
  ARROW_ASSIGN_OR_RAISE(auto mask,
                        ac::CallFunction("and", {finite_mask, interval_mask}));

  std::cout << "Filtering dataset...\n";

  const auto start = std::chrono::steady_clock::now();
  ARROW_ASSIGN_OR_RAISE(auto result, ac::Filter(arrow::Datum(table), mask));

  const auto end = std::chrono::steady_clock::now();
  std::cout << "Filtered!\n\n";

  const std::chrono::duration<double, std::milli> elapsed = end - start;
  std::cout << "Elapsed filter time: " << elapsed.count() << " ms\n\n";

  return result.table();
}

arrow::Result<TablePtr> AverageDistances::_sortDataset(const TablePtr &table) {
  namespace ac = arrow::compute;

  ac::SortOptions options({ac::SortKey(
      static_cast<std::string>(COL_PICKUP_TIME), ac::SortOrder::Ascending)});

  std::cout << "Sorting dataset...\n";

  const auto start = std::chrono::steady_clock::now();
  ARROW_ASSIGN_OR_RAISE(auto indices,
                        ac::SortIndices(arrow::Datum(table), options));

  ARROW_ASSIGN_OR_RAISE(auto sorted, ac::Take(arrow::Datum(table), indices));
  const auto end = std::chrono::steady_clock::now();

  std::cout << "Sorted!\n\n";

  const std::chrono::duration<double, std::milli> elapsed = end - start;
  std::cout << "Elapsed sort time: " << elapsed.count() << " ms\n\n";

  return sorted.table()->CombineChunks();
}

// Initializing function for the whole interface
// Read all relevant files and index them for efficient search
arrow::Status AverageDistances::init(const std::string &dataDir) {
  _path = dataDir;

  const auto totalStart = std::chrono::steady_clock::now();

  ARROW_RETURN_NOT_OK(arrow::compute::Initialize());

  ARROW_ASSIGN_OR_RAISE(auto table, _readDataset());

  ARROW_ASSIGN_OR_RAISE(table, _removeInvalidRows(table));

  ARROW_ASSIGN_OR_RAISE(table, _sortDataset(table));

  const auto totalEnd = std::chrono::steady_clock::now();
  const std::chrono::duration<double, std::milli> totalElapsed =
      totalEnd - totalStart;
  std::cout << "Total elapsed time: " << totalElapsed.count() << " ms\n";

  _table = table;
  std::cout << "Final number of rows: " << _table->num_rows() << "\n";

  return arrow::Status::OK();
}
} // namespace TaxiRides
