#include "TaxiRides/file_reader.hpp"

#include <arrow/api.h>
#include <arrow/compute/api.h>
#include <arrow/compute/api_vector.h>
#include <arrow/io/api.h>
#include <arrow/result.h>
#include <arrow/status.h>
#include <arrow/type_fwd.h>
#include <parquet/arrow/reader.h>

#include <iostream>
#include <memory>
#include <string>

namespace TaxiRides {
constexpr std::array requiredCols = {"tpep_pickup_datetime",
                                     "tpep_dropoff_datetime", "passenger_count",
                                     "trip_distance"};

bool FileReader::verifyParquet(const std::string &path) const {
  auto reader = parquet::ParquetFileReader::OpenFile(path);

  auto metadata = reader->metadata();
  size_t cols_found = 0;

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

    if (cols_found != requiredCols.size()) {
      std::cout << path << ": schema does not match the requirements, skipping"
                << '\n';
      return false;
    }
  }

  return true;
}

// Exploratory printer function for reading data specifics
void FileReader::inspectParquet(const std::string &path) const {
  auto reader = parquet::ParquetFileReader::OpenFile(path);

  auto metadata = reader->metadata();

  std::cout << "Rows: " << metadata->num_rows() << '\n'
            << "Columns: " << metadata->num_columns() << '\n'
            << "Row groups: " << metadata->num_row_groups() << '\n'
            << "Created by: " << metadata->created_by() << '\n';

  for (int i = 0; i < metadata->num_row_groups(); ++i) {
    auto group = metadata->RowGroup(i);

    std::cout << "\nRow group: " << i << '\n'
              << "Rows: " << group->num_rows() << '\n'
              << "Uncompressed bytes: " << group->total_byte_size() << '\n';

    for (int j = 0; j < group->num_columns(); ++j) {
      auto column = group->ColumnChunk(j);
      auto colName = column->path_in_schema()->ToDotString();

      if (std::find(requiredCols.begin(), requiredCols.end(), colName) !=
          requiredCols.end()) {
        std::cout << "  Column: " << column->path_in_schema()->ToDotString()
                  << '\n'
                  << "    Compressed bytes: " << column->total_compressed_size()
                  << '\n'
                  << "    Uncompressed bytes: "
                  << column->total_uncompressed_size() << '\n';
      }
    }
  }
}

// Exploratory function to get uncompressed size of relevant data in a file
int64_t FileReader::getUncompressedDataSize(const std::string &path) const {
  auto reader = parquet::ParquetFileReader::OpenFile(path);
  int64_t totalSize = 0;

  auto metadata = reader->metadata();
  for (int i = 0; i < metadata->num_row_groups(); ++i) {
    auto group = metadata->RowGroup(i);

    for (int j = 0; j < group->num_columns(); ++j) {
      auto column = group->ColumnChunk(j);
      auto colName = column->path_in_schema()->ToDotString();

      if (std::find(requiredCols.begin(), requiredCols.end(), colName) !=
          requiredCols.end()) {
        totalSize += column->total_uncompressed_size();
      }
    }
  }
  return totalSize;
}

// Read relevant data from a single parquet file
arrow::Result<TablePtr> FileReader::readParquet(const std::string &path) {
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

} // namespace TaxiRides
