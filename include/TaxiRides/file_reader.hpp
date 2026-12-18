#pragma once

#include <arrow/api.h>
#include <arrow/compute/api.h>
#include <arrow/io/api.h>
#include <parquet/arrow/reader.h>
#include <parquet/file_reader.h>
#include <parquet/metadata.h>
#include <parquet/schema.h>

#include <memory>
#include <string>

namespace TaxiRides {

using TablePtr = std::shared_ptr<arrow::Table>;
using SchemaPtr = std::shared_ptr<arrow::Schema>;

class FileReader {
public:
  FileReader(const FileReader &) = delete;
  FileReader &operator=(const FileReader &) = delete;
  FileReader(FileReader &&) = delete;
  FileReader &operator=(FileReader &&) = delete;

  static FileReader &Instance() {
    static FileReader reader;
    return reader;
  }

  arrow::Result<SchemaPtr> getSchema(const std::string &path) const;

  void inspectParquet(const std::string &path) const;
  int64_t getUncompressedDataSize(const std::string &path) const;

  arrow::Result<TablePtr> readParquet(const std::string &path);

private:
  FileReader() = default;
};

} // namespace TaxiRides
