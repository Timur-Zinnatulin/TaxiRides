#pragma once

#include "TaxiRides/utils.hpp"

#include <arrow/acero/api.h>
#include <arrow/api.h>
#include <arrow/compute/api.h>

#include <arrow/scalar.h>
#include <arrow/status.h>

arrow::Result<TablePtr> narrowRange(const TablePtr &table, int64_t query_start,
                                    int64_t query_end);
arrow::Result<TablePtr> intervalQuery(const TablePtr &table,
                                      int64_t query_start, int64_t query_end);
