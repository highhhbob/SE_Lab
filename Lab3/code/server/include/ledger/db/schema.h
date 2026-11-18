#pragma once

#include "ledger/db/database.h"

namespace ledger {

// 建表语句（幂等）与初始化入口：WAL、外键、忙等待。
void initialize_database(Database& db);

}  // namespace ledger
