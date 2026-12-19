#include "TaxiRides/columns.hpp"
#include "TaxiRides/interval_query.hpp"

#include <arrow/api.h>
#include <arrow/compute/initialize.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace {

TablePtr makeTestTable() {
  auto timeType = arrow::timestamp(arrow::TimeUnit::MICRO);

  auto schema =
      arrow::schema({arrow::field(COL_PASSENGER_COUNT, arrow::int32()),
                     arrow::field(COL_TRIP_DISTANCE, arrow::float64()),
                     arrow::field(COL_PICKUP_TIME, timeType),
                     arrow::field(COL_DROPOFF_TIME, timeType)});

  arrow::Int32Builder passengers;
  arrow::DoubleBuilder distances;

  arrow::TimestampBuilder pickups(timeType, arrow::default_memory_pool());

  arrow::TimestampBuilder dropoffs(timeType, arrow::default_memory_pool());

  REQUIRE(
      passengers.AppendValues(std::vector<int32_t>{1, 1, 2, 1, 2, 1, 3}).ok());

  REQUIRE(
      distances.AppendValues(std::vector<double>{10, 20, 30, 40, 50, 60, 70})
          .ok());

  REQUIRE(pickups.AppendValues(std::vector<int64_t>{5, 10, 10, 15, 20, 30, 40})
              .ok());

  REQUIRE(
      dropoffs.AppendValues(std::vector<int64_t>{15, 20, 30, 25, 35, 30, 50})
          .ok());

  return arrow::Table::Make(schema, {passengers.Finish().ValueOrDie(),
                                     distances.Finish().ValueOrDie(),
                                     pickups.Finish().ValueOrDie(),
                                     dropoffs.Finish().ValueOrDie()});
}

TEST_CASE("narrowRange selects inclusive pickup boundaries", "[query][range]") {
  auto table = makeTestTable();

  auto result = narrowRange(table, 10, 30);

  REQUIRE(result.ok());

  const auto &candidates = *result;

  REQUIRE(candidates->num_rows() == 5);

  auto pickups = std::static_pointer_cast<arrow::TimestampArray>(
      candidates->GetColumnByName(COL_PICKUP_TIME)->chunk(0));

  REQUIRE(pickups->Value(0) == 10);
  REQUIRE(pickups->Value(1) == 10);
  REQUIRE(pickups->Value(2) == 15);
  REQUIRE(pickups->Value(3) == 20);
  REQUIRE(pickups->Value(4) == 30);
}

TEST_CASE("intervalQuery computes grouped averages", "[query][aggregation]") {
  REQUIRE(arrow::compute::Initialize().ok());

  auto table = makeTestTable();

  auto result = intervalQuery(table, 10, 30);

  REQUIRE(result.ok());

  const auto &output = *result;

  REQUIRE(output->num_rows() == 2);

  auto ids = output->GetColumnByName(COL_PASSENGER_COUNT);
  auto averages = output->GetColumnByName("average");

  REQUIRE(ids != nullptr);
  REQUIRE(averages != nullptr);

  for (int64_t i = 0; i < output->num_rows(); ++i) {
    auto id = ids->GetScalar(i);
    auto avg = averages->GetScalar(i);

    REQUIRE(id.ok());
    REQUIRE(avg.ok());

    auto key = std::static_pointer_cast<arrow::Int32Scalar>(*id);

    auto value = std::static_pointer_cast<arrow::DoubleScalar>(*avg);

    REQUIRE(key->is_valid);
    REQUIRE(value->is_valid);

    switch (key->value) {
    case 1:
      REQUIRE(value->value == 40.0);
      break;
    case 2:
      REQUIRE(value->value == 30.0);
      break;
    default:
      FAIL("Unexpected passenger count");
    }
  }
}

TEST_CASE("Interval query handles edge cases", "[query][edge]") {
  REQUIRE(arrow::compute::Initialize().ok());

  auto table = makeTestTable();

  SECTION("Reversed interval") {
    auto range = narrowRange(table, 30, 10);
    auto query = intervalQuery(table, 30, 10);

    REQUIRE_FALSE(range.ok());
    REQUIRE_FALSE(query.ok());

    REQUIRE(range.status().IsInvalid());
    REQUIRE(query.status().IsInvalid());
  }

  SECTION("Interval outside the dataset") {
    auto result = narrowRange(table, 100, 200);

    REQUIRE(result.ok());
    REQUIRE((*result)->num_rows() == 0);
  }

  SECTION("Empty dataset") {
    auto empty = table->Slice(0, 0);

    auto result = narrowRange(empty, 10, 30);

    REQUIRE(result.ok());
    REQUIRE((*result)->num_rows() == 0);
  }

  SECTION("Zero-width interval") {
    auto result = intervalQuery(table, 30, 30);

    REQUIRE(result.ok());
    REQUIRE((*result)->num_rows() == 1);
  }

  SECTION("Candidates exist but no trip fits") {
    auto result = intervalQuery(table, 10, 14);

    REQUIRE(result.ok());
    REQUIRE((*result)->num_rows() == 0);
  }
}

TEST_CASE("narrowRange shares underlying column buffers",
          "[query][optimization]") {
  auto table = makeTestTable();

  auto result = narrowRange(table, 10, 30);

  REQUIRE(result.ok());

  const auto &slice = *result;

  REQUIRE(slice->num_rows() == 5);

  for (int i = 0; i < table->num_columns(); ++i) {
    const auto original = table->column(i)->chunk(0);
    const auto sliced = slice->column(i)->chunk(0);

    REQUIRE(original->data()->buffers[1]->data() ==
            sliced->data()->buffers[1]->data());
  }
}

} // namespace
