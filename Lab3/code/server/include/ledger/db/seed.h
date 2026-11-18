#pragma once

#include "ledger/db/database.h"
#include "ledger/repo/repository.h"

namespace ledger {

bool is_database_empty(Repository& repo);
// 初始化演示数据：英文人名、Graduation Trip 2026 账本与 10 条记录。
void seed_demo_data(Database& db, Repository& repo);

}  // namespace ledger
