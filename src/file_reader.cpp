#include "TaxiRides/file_reader.hpp"
#include "TaxiRides/columns.hpp"
#include "TaxiRides/utils.hpp"

#include <arrow/api.h>
#include <arrow/compute/api.h>
#include <arrow/compute/api_vector.h>
#include <arrow/io/api.h>
#include <arrow/result.h>
#include <arrow/status.h>
#include <arrow/type_fwd.h>
#include <parquet/arrow/reader.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

namespace TaxiRides {

// Verify the parquet file with our requirements
bool FileReader::verifyParquet(
    const std::string &path,
    const std::vector<std::string> &requiredCols) const {
  auto reader = parquet::ParquetFileReader::OpenFile(path);

  auto metadata = reader->metadata();
  size_t cols_found = 0;
  bool found_fitting_group = false;

  for (int i = 0; i < metadata->num_row_groups(); ++i) {
    auto group = metadata->RowGroup(i);

    for (int j = 0; j < group->num_columns(); ++j) {
      auto column = group->ColumnChunk(j);
      auto colName = column->path_in_schema()->ToDotString();

      if (std::find(requiredCols.begin(), requiredCols.end(), colName) !=
          requiredCols.end()) {
        ++cols_found;
      }
    }

    // If at least one row group in parquet fits us, we take it
    if (cols_found == requiredCols.size()) {
      found_fitting_group = true;
    }

    cols_found = 0;
  }

  if (!found_fitting_group) {
    std::cout << path << ": schema does not match the requirements, skipping"
              << '\n';
  }

  return found_fitting_group;
}

// Read relevant data from a single parquet file
arrow::Result<TablePtr> FileReader::readAndFilterSingleParquet(
    const std::string &path, const std::vector<std::string> &requiredCols) {
  ARROW_ASSIGN_OR_RAISE(auto file, arrow::io::ReadableFile::Open(path));

  ARROW_ASSIGN_OR_RAISE(auto reader, parquet::arrow::OpenFile(
                                         file, arrow::default_memory_pool()));

  reader->set_use_threads(true);

  SchemaPtr schema;
  ARROW_RETURN_NOT_OK(reader->GetSchema(&schema));

  std::vector<int> col_idxs;

  col_idxs.reserve(requiredCols.size());

  for (const auto &name : requiredCols) {
    const int index = schema->GetFieldIndex(name);

    if (index < 0) {
      return arrow::Status::Invalid("Missing or ambiguous column: ", name);
    }

    col_idxs.push_back(index);
  }

  ARROW_ASSIGN_OR_RAISE(auto table, reader->ReadTable(col_idxs));

  ARROW_ASSIGN_OR_RAISE(auto filtered,
                        arrow::compute::DropNull(arrow::Datum(table)));

  return filtered.table();
}

arrow::Result<TablePtr> FileReader::readDataset(const std::string &path) {
  namespace fs = std::filesystem;
  const fs::path folder{path};
  std::vector<fs::path> files{};

  if (!fs::is_directory(path)) {
    return arrow::Status::Invalid("Path is invalid: ", path);
  }

  for (const auto &entry : fs::directory_iterator{folder}) {
    if (entry.is_regular_file() && entry.path().extension() == ".parquet") {

      if (!verifyParquet(entry.path().string(), requiredCols)) {
        continue;
      }
      files.push_back(entry.path());
    }
  }

  if (files.empty()) {
    return arrow::Status::Invalid("No .parquet files found in ", path);
  }

  std::sort(files.begin(), files.end());

  std::vector<TablePtr> tables;
  tables.reserve(files.size());
  size_t sumRows = 0;

  const auto start = std::chrono::steady_clock::now();

  for (const auto &file : files) {
    ARROW_ASSIGN_OR_RAISE(auto table,
                          readAndFilterSingleParquet(file, requiredCols));

    if (debugOutput)
      std::cout << file.string() << ": " << table->num_rows()
                << " valid rows\n";

    sumRows += table->num_rows();

    tables.push_back(std::move(table));
  }
  const auto end = std::chrono::steady_clock::now();

  std::cout << "Read " << tables.size() << " files\n\n";

  if (debugOutput)
    std::cout << "Total: " << sumRows << " valid rows\n";

  const std::chrono::duration<double, std::milli> elapsed = end - start;

  if (debugOutput)
    std::cout << "Elapsed read time: " << elapsed.count() << " ms\n\n";

  ARROW_ASSIGN_OR_RAISE(auto result, arrow::ConcatenateTables(tables));

  return result;
}
} // namespace TaxiRides
