#pragma once

#include <arrow/api.h>

#include <memory>
#include <string>

using TablePtr = std::shared_ptr<arrow::Table>;
using SchemaPtr = std::shared_ptr<arrow::Schema>;

// const std::string timeISOFormat = "%Y-%m-%dT%H:%M:%S";

int64_t TimestampStrToInt64(const std::string &input);
std::string Int64ToTimestampStr(int64_t input);
