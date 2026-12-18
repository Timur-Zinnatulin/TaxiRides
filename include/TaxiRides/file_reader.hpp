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

  arrow::Result<TablePtr> readDataset(const std::string &path);

private:
  FileReader() = default;

  [[nodiscard]] bool
  verifyParquet(const std::string &path,
                const std::vector<std::string> &requiredCols) const;

  arrow::Result<TablePtr>
  readAndFilterSingleParquet(const std::string &path,
                             const std::vector<std::string> &requiredCols);
};

} // namespace TaxiRides
