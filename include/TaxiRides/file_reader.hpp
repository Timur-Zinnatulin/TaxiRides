#pragma once

#include "TaxiRides/utils.hpp"

#include <arrow/api.h>
#include <arrow/compute/api.h>
#include <arrow/io/api.h>
#include <parquet/arrow/reader.h>
#include <parquet/file_reader.h>
#include <parquet/metadata.h>
#include <parquet/schema.h>

#include <string>

namespace TaxiRides {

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

  void inspectParquet(const std::string &path) const;
  [[nodiscard]] bool verifyParquet(const std::string &path) const;
  int64_t getUncompressedDataSize(const std::string &path) const;

  arrow::Result<TablePtr> readAndFilterParquet(const std::string &path);

private:
  FileReader() = default;
};

} // namespace TaxiRides
