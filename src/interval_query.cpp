#include "TaxiRides/interval_query.hpp"
#include "TaxiRides/columns.hpp"
#include <arrow/type_fwd.h>
#include <iostream>
#include <memory>

namespace ac = arrow::compute;
namespace ae = arrow::acero;

arrow::Result<TablePtr> intervalQuery(const TablePtr &table,
                                      int64_t query_start, int64_t query_end) {
  if (query_start > query_end) {
    return arrow::Status::Invalid("Invalid query interval");
  }

  auto starts = table->GetColumnByName(COL_PICKUP_TIME);
  auto ends = table->GetColumnByName(COL_DROPOFF_TIME);

  if (!starts || !ends || starts->type()->id() != arrow::Type::TIMESTAMP ||
      ends->type()->id() != arrow::Type::TIMESTAMP ||
      !starts->type()->Equals(ends->type())) {
    return arrow::Status::Invalid("Missing or incompatible timestamp columns");
  }

  auto start =
      std::make_shared<arrow::TimestampScalar>(query_start, starts->type());
  auto end = std::make_shared<arrow::TimestampScalar>(query_end, ends->type());

  auto predicate =
      ac::call("and_kleene",
               {ac::call("greater_equal", {ac::field_ref(COL_PICKUP_TIME),
                                           ac::literal(arrow::Datum(start))}),
                ac::call("less_equal", {ac::field_ref(COL_DROPOFF_TIME),
                                        ac::literal(arrow::Datum(end))})});

  auto aggregation = ae::AggregateNodeOptions{
      {{"hash_mean", nullptr, COL_TRIP_DISTANCE, "average"}},
      {COL_PASSENGER_COUNT}};

  auto plan = ae::Declaration::Sequence(
      {{"table_source", ae::TableSourceNodeOptions{table}},
       {"filter", ae::FilterNodeOptions{predicate}},
       {"aggregate", aggregation}});

  return ae::DeclarationToTable(std::move(plan), true);
}

arrow::Result<TablePtr> narrowRange(const TablePtr &table, int64_t query_start,
                                    int64_t query_end) {
  if (query_start > query_end) {
    return arrow::Status::Invalid("Invalid query interval");
  }

  if (table->num_rows() == 0) {
    return table;
  }

  auto column = table->GetColumnByName(COL_PICKUP_TIME);

  if (!column || column->type()->id() != arrow::Type::TIMESTAMP ||
      column->num_chunks() != 1 || column->null_count() != 0) {
    return arrow::Status::Invalid(
        "Expected a contiguous non-null timestamp column");
  }

  auto starts =
      std::static_pointer_cast<arrow::TimestampArray>(column->chunk(0));

  const auto *begin = starts->raw_values();
  const auto *end = begin + starts->length();

  const auto *first = std::lower_bound(begin, end, query_start);
  const auto *last = std::upper_bound(first, end, query_end);

  if (debugOutput)
    std::cout << "Scan volume: " << last - first << " rows\n";

  return table->Slice(first - begin, last - first);
}
