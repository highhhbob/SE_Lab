#pragma once

#include <string>

#include <utility>

namespace ledger {

class Server {
 public:
  Server(int port, std::string db_path) : port_(port), db_path_(std::move(db_path)) {}
  // 阻塞运行：接受多个客户端连接，每个连接一个工作线程。
  void run();

 private:
  int port_;
  std::string db_path_;
};

}  // namespace ledger
