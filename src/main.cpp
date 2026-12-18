#include "TaxiRides/file_reader.hpp"
#include "TaxiRides/index.hpp"

#include <arrow/api.h>
#include <arrow/result.h>
#include <parquet/arrow/reader.h>
#include <parquet/properties.h>

#include <chrono>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;
using namespace TaxiRides;

int64_t getTotalSize(const std::string &dirPath) {
  const fs::path folder{dirPath};
  int64_t totalSize = 0;

  for (const auto &entry : fs::directory_iterator{folder}) {
    if (entry.is_regular_file()) {
      std::string pathStr = entry.path().string();
      int64_t fileSize =
          TaxiRides::FileReader::Instance().getUncompressedDataSize(pathStr);

      totalSize += fileSize;
      std::cout << pathStr << " " << fileSize << '\n';
    }
  }

  return totalSize;
}

int main() {
  // auto result = TaxiRides::FileReader::Instance().getSchema(
  //  "data/yellow_tripdata_2020-01.parquet");

  // if (!result.ok()) {
  //   std::cerr << result.status().ToString() << '\n';
  //   return 1;
  // }

  // auto schema = result.ValueOrDie();

  // std::cout << schema->ToString() << '\n';

  //  TaxiRides::FileReader::Instance().inspectParquet(
  //      "data/yellow_tripdata_2020-01.parquet");
  // std::cout << getTotalSize("data");

  const std::string file = "data/yellow_tripdata_2020-01.parquet";

  const auto start = std::chrono::steady_clock::now();
  auto table = FileReader::Instance().readParquet(file);
  const auto end = std::chrono::steady_clock::now();

  std::cout << "File read successful!" << '\n';

  const std::chrono::duration<double, std::milli> elapsed = end - start;

  std::cout << "Elapsed time: " << elapsed.count() << " ms\n";

  return 0;
}
