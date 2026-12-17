#include "TaxiRides/file_reader.hpp"

#include <iostream>

namespace TaxiRides {
constexpr std::array requiredCols = {"tpep_pickup_datetime",
                                     "tpep_dropoff_datetime", "passenger_count",
                                     "trip_distance"};

arrow::Result<std::shared_ptr<arrow::Schema>>
FileReader::getSchema(const std::string &path) const {
  ARROW_ASSIGN_OR_RAISE(auto file, arrow::io::ReadableFile::Open(path));

  ARROW_ASSIGN_OR_RAISE(auto reader, parquet::arrow::OpenFile(
                                         file, arrow::default_memory_pool()));

  std::shared_ptr<arrow::Schema> schema;
  ARROW_RETURN_NOT_OK(reader->GetSchema(&schema));

  return schema;
}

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
} // namespace TaxiRides
