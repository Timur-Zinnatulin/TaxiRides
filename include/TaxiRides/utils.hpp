#pragma once

#include <arrow/api.h>

#include <memory>

using TablePtr = std::shared_ptr<arrow::Table>;
using SchemaPtr = std::shared_ptr<arrow::Schema>;
