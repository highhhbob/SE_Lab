#pragma once

#include <string>

#include <utility>

namespace ledger {

class Server {
 public:
  Server(int port, std::string db_path, std::string host = "127.0.0.1")
      : port_(port), db_path_(std::move(db_path)), host_(std::move(host)) {}
  // 阻塞运行：接受多个客户端连接，每个连接一个工作线程。
  void run();

 private:
  int port_;
  std::string db_path_;
  std::string host_;
};

}  // namespace ledger
