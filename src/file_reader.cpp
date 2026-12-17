#include "TaxiRides/file_reader.hpp"

namespace TaxiRides {
arrow::Result<std::shared_ptr<arrow::Schema>>
FileReader::GetSchema(const std::string &path) {
  ARROW_ASSIGN_OR_RAISE(auto file, arrow::io::ReadableFile::Open(path));

  ARROW_ASSIGN_OR_RAISE(auto reader, parquet::arrow::OpenFile(
                                         file, arrow::default_memory_pool()));

  std::shared_ptr<arrow::Schema> schema;
  ARROW_RETURN_NOT_OK(reader->GetSchema(&schema));

  return schema;
}
} // namespace TaxiRides
