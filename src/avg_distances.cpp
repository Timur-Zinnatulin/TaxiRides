#include "TaxiRides/avg_distances.hpp"
#include "TaxiRides/file_reader.hpp"

#include <arrow/result.h>
#include <arrow/table.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

namespace TaxiRides {

namespace fs = std::filesystem;

// Initializing function for the whole interface
// Read all relevant files and index them for efficient search
arrow::Status AverageDistances::init(const std::string &dataDir) {
  const fs::path folder{dataDir};
  std::vector<fs::path> files{};

  const auto totalStart = std::chrono::steady_clock::now();
  for (const auto &entry : fs::directory_iterator{folder}) {
    if (entry.is_regular_file() && entry.path().extension() == ".parquet") {

      if (!FileReader::Instance().verifyParquet(entry.path().string())) {
        continue;
      }
      files.push_back(entry.path());
    }
  }

  if (files.empty()) {
    return arrow::Status::Invalid("No .parquet files found in ", dataDir);
  }

  std::sort(files.begin(), files.end());

  std::vector<TablePtr> tables;
  tables.reserve(files.size());
  size_t sumRows = 0;

  for (const auto &file : files) {
    const auto start = std::chrono::steady_clock::now();
    ARROW_ASSIGN_OR_RAISE(auto table, FileReader::Instance().readParquet(file));
    const auto end = std::chrono::steady_clock::now();

    std::cout << file.string() << ": " << table->num_rows() << " valid rows\n";
    sumRows += table->num_rows();

    const std::chrono::duration<double, std::milli> elapsed = end - start;

    std::cout << "Elapsed time: " << elapsed.count() << " ms\n\n";

    tables.push_back(std::move(table));
  }

  const auto totalEnd = std::chrono::steady_clock::now();

  const std::chrono::duration<double, std::milli> totalElapsed =
      totalEnd - totalStart;
  std::cout << "Elapsed time: " << totalElapsed.count() << " ms\n";
  std::cout << "Total: " << sumRows << " valid rows\n";

  ARROW_ASSIGN_OR_RAISE(_tables, arrow::ConcatenateTables(tables));

  return arrow::Status::OK();
}
} // namespace TaxiRides
