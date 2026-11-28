#include <cstdlib>
#include <iostream>
#include <string>

#include "ledger/db/database.h"
#include "ledger/db/schema.h"
#include "ledger/db/seed.h"
#include "ledger/net/server.h"
#include "ledger/repo/repository.h"

namespace {

void print_usage() {
  std::cout << "usage: ledger_server [--port 8765] [--db ledger.db] [--seed]\n";
}

}  // namespace

int main(int argc, char** argv) {
  int port = 8765;
  std::string db_path = "ledger.db";
  std::string host = "127.0.0.1";
  bool force_seed = false;
  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--port" && i + 1 < argc) {
      port = std::atoi(argv[++i]);
    } else if (argument == "--db" && i + 1 < argc) {
      db_path = argv[++i];
    } else if (argument == "--host" && i + 1 < argc) {
      host = argv[++i];
    } else if (argument == "--seed") {
      force_seed = true;
    } else if (argument == "--help" || argument == "-h") {
      print_usage();
      return 0;
    } else {
      std::cerr << "unknown argument: " << argument << "\n";
      print_usage();
      return 2;
    }
  }

  try {
    ledger::Database db(db_path);
    ledger::initialize_database(db);
    ledger::Repository repo(db);
    if (force_seed || ledger::is_database_empty(repo)) {
      ledger::seed_demo_data(db, repo);
      std::cout << "[server] demo data seeded (alice/bob/carol/dave, password like Alice1234)\n";
    }
    ledger::Server server(port, db_path, host);
    server.run();
  } catch (const std::exception& error) {
    std::cerr << "[server] fatal: " << error.what() << "\n";
    return 1;
  }
  return 0;
}
