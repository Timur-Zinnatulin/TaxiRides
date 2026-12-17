#pragma once

#include <arrow/api.h>
#include <arrow/io/api.h>
#include <parquet/arrow/reader.h>

#include <iostream>
#include <memory>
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

  arrow::Result<std::shared_ptr<arrow::Schema>>
  GetSchema(const std::string &path);

private:
  FileReader() = default;
};

} // namespace TaxiRides
