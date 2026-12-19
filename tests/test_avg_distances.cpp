#include "TaxiRides/avg_distances.hpp"
#include "TaxiRides/columns.hpp"

#include <arrow/api.h>
#include <arrow/io/api.h>
#include <parquet/arrow/writer.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <random>
#include <unordered_map>
#include <vector>

namespace {

struct Trip {
  int32_t passengers;
  double distance;
  int64_t pickup;
  int64_t dropoff;
};

using ResultMap = std::unordered_map<int, double>;

ResultMap referenceQuery(const std::vector<Trip> &trips, int64_t start,
                         int64_t end) {

  struct Aggregate {
    double sum = 0;
    int64_t count = 0;
  };

  std::unordered_map<int, Aggregate> groups;

  for (const auto &trip : trips) {
    if (trip.passengers <= 0 || !std::isfinite(trip.distance) ||
        trip.distance < 0 || trip.pickup > trip.dropoff) {
      continue;
    }

    if (trip.pickup >= start && trip.dropoff <= end) {
      auto &group = groups[trip.passengers];

      group.sum += trip.distance;
      ++group.count;
    }
  }

  ResultMap result;

  for (const auto &[id, group] : groups) {
    result.emplace(id, group.sum / group.count);
  }

  return result;
}

arrow::Status writeTrips(const std::filesystem::path &path,
                         const std::vector<Trip> &trips) {

  auto timeType = arrow::timestamp(arrow::TimeUnit::MICRO);

  auto schema =
      arrow::schema({arrow::field(COL_PASSENGER_COUNT, arrow::int64()),
                     arrow::field(COL_TRIP_DISTANCE, arrow::float64()),
                     arrow::field(COL_PICKUP_TIME, timeType),
                     arrow::field(COL_DROPOFF_TIME, timeType)});

  arrow::Int64Builder passengers;
  arrow::DoubleBuilder distances;

  arrow::TimestampBuilder pickups(timeType, arrow::default_memory_pool());

  arrow::TimestampBuilder dropoffs(timeType, arrow::default_memory_pool());

  for (const auto &trip : trips) {
    ARROW_RETURN_NOT_OK(passengers.Append(trip.passengers));
    ARROW_RETURN_NOT_OK(distances.Append(trip.distance));
    ARROW_RETURN_NOT_OK(pickups.Append(trip.pickup));
    ARROW_RETURN_NOT_OK(dropoffs.Append(trip.dropoff));
  }

  ARROW_ASSIGN_OR_RAISE(auto p, passengers.Finish());
  ARROW_ASSIGN_OR_RAISE(auto d, distances.Finish());
  ARROW_ASSIGN_OR_RAISE(auto s, pickups.Finish());
  ARROW_ASSIGN_OR_RAISE(auto e, dropoffs.Finish());

  auto table = arrow::Table::Make(schema, {p, d, s, e});

  ARROW_ASSIGN_OR_RAISE(auto output,
                        arrow::io::FileOutputStream::Open(path.string()));

  ARROW_RETURN_NOT_OK(parquet::arrow::WriteTable(
      *table, arrow::default_memory_pool(), output, 128));

  return output->Close();
}

struct TestDirectory {
  std::filesystem::path path;

  TestDirectory() {
    std::random_device random;

    for (int attempt = 0; attempt < 10; ++attempt) {
      auto candidate = std::filesystem::temp_directory_path() /
                       ("taxirides-test-" + std::to_string(random()));

      if (std::filesystem::create_directory(candidate)) {
        path = std::move(candidate);
        return;
      }
    }

    throw std::runtime_error("Failed to create temporary test directory");
  }

  ~TestDirectory() {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
  }

  TestDirectory(const TestDirectory &) = delete;
  TestDirectory &operator=(const TestDirectory &) = delete;
};

TEST_CASE("AverageDistances removes invalid trips",
          "[integration][preprocessing]") {

  TestDirectory dir;

  const std::vector<Trip> trips = {{1, 10.0, 10, 20},     // Valid
                                   {1, 20.0, 15, 25},     // Valid
                                   {1, -5.0, 10, 20},     // Negative distance
                                   {2, 30.0, 30, 20},     // Reversed interval
                                   {0, 40.0, 10, 20},     // No passengers
                                   {2, 50.0, 10, 30},     // Valid
                                   {3, 0.0, 10, 30},      // Valid zero distance
                                   {4, NAN, 10, 30},      // Invalid distance
                                   {5, INFINITY, 10, 30}} // Indalid distance
  ;

  REQUIRE(writeTrips(dir.path / "test.parquet", trips).ok());

  TaxiRides::AverageDistances avg;

  auto status = avg.init(dir.path.string());

  INFO(status.ToString());
  REQUIRE(status.ok());

  REQUIRE(avg.getTimeUnit() == arrow::TimeUnit::MICRO);

  auto result = avg.getAverageDistances(0, 100);

  REQUIRE(result.ok());

  REQUIRE(result->size() == 3);

  REQUIRE(result->at(1) == 15.0);
  REQUIRE(result->at(2) == 50.0);
  REQUIRE(result->at(3) == 0.0);
}

TEST_CASE("Optimized queries match a full scan", "[integration][correctness]") {

  TestDirectory dir;

  std::mt19937 rng(42);

  std::uniform_int_distribution<int> passengers(1, 8);
  std::uniform_int_distribution<int> pickup(0, 1000);
  std::uniform_int_distribution<int> duration(0, 100);
  std::uniform_real_distribution<double> distance(0, 50);

  std::vector<Trip> trips;
  trips.reserve(2000);

  for (int i = 0; i < 2000; ++i) {
    const int64_t start = pickup(rng);

    trips.push_back(
        {passengers(rng), distance(rng), start, start + duration(rng)});
  }

  REQUIRE(writeTrips(dir.path / "test.parquet", trips).ok());

  TaxiRides::AverageDistances avg;

  auto status = avg.init(dir.path.string());

  INFO(status.ToString());
  REQUIRE(status.ok());

  for (int i = 0; i < 100; ++i) {
    int64_t start = pickup(rng);
    int64_t end = pickup(rng);

    if (start > end) {
      std::swap(start, end);
    }

    CAPTURE(start, end);

    const auto expected = referenceQuery(trips, start, end);

    auto actual = avg.getAverageDistances(start, end);

    INFO(actual.status().ToString());
    REQUIRE(actual.ok());

    REQUIRE(actual->size() == expected.size());

    for (const auto &[id, value] : expected) {
      CAPTURE(id);

      REQUIRE(actual->contains(id));

      REQUIRE(actual->at(id) ==
              Catch::Approx(value).epsilon(1e-10).margin(1e-12));
    }
  }
}
} // namespace
