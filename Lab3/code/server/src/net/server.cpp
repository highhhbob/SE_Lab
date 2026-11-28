#include "ledger/net/server.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <mutex>
#include <string>
#include <thread>

#include <algorithm>

#include <cstdint>

#include "ledger/api/dispatcher.h"
#include "ledger/common/errors.h"
#include "ledger/db/database.h"
#include "ledger/repo/repository.h"

namespace ledger {
namespace {

std::mutex g_log_mutex;

void log_line(const std::string& message) {
  std::lock_guard<std::mutex> lock(g_log_mutex);
  std::cout << message << std::endl;
}

void send_all(SOCKET socket, const std::string& data) {
  std::size_t sent = 0;
  while (sent < data.size()) {
    const int chunk = static_cast<int>(
        std::min<std::size_t>(data.size() - sent, static_cast<std::size_t>(8192)));
    const int written = ::send(socket, data.data() + sent, chunk, 0);
    if (written <= 0) return;
    sent += static_cast<std::size_t>(written);
  }
}

std::string error_response(const std::string& code, const std::string& message) {
  Json response{{"id", nullptr}, {"ok", false}, {"error", Json{{"code", code}, {"message", message}}}};
  return response.dump() + "\n";
}

void handle_client(SOCKET client, const std::string& db_path) {
  try {
    Database db(db_path);
    Repository repo(db);
    Dispatcher dispatcher(db, repo);
    std::string buffer;
    char chunk[8192];
    while (true) {
      const int received = ::recv(client, chunk, sizeof(chunk), 0);
      if (received <= 0) break;
      buffer.append(chunk, static_cast<std::size_t>(received));
      if (buffer.size() > 4 * 1024 * 1024) break;
      std::size_t position = 0;
      while ((position = buffer.find('\n')) != std::string::npos) {
        std::string line = buffer.substr(0, position);
        buffer.erase(0, position + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        Json request;
        try {
          request = Json::parse(line);
        } catch (const std::exception&) {
          const std::string response = error_response("BAD_JSON", "request is not valid JSON");
          send_all(client, response);
          continue;
        }
        Json response = dispatcher.handle(request);
        send_all(client, response.dump() + "\n");
      }
    }
  } catch (const std::exception& error) {
    log_line(std::string("[server] connection error: ") + error.what());
  }
}

}  // namespace

void Server::run() {
  WSADATA wsa_data{};
  if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
    throw AppError("NETWORK_ERROR", "WSAStartup failed");
  }
  SOCKET listener = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (listener == INVALID_SOCKET) {
    WSACleanup();
    throw AppError("NETWORK_ERROR", "cannot create socket");
  }
  const int reuse = 1;
  ::setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse),
               sizeof(reuse));
  sockaddr_in address{};
  address.sin_family = AF_INET;
  if (::inet_pton(AF_INET, host_.c_str(), &address.sin_addr) != 1) {
    ::closesocket(listener);
    WSACleanup();
    throw AppError("NETWORK_ERROR", "invalid bind host: " + host_);
  }
  address.sin_port = htons(static_cast<std::uint16_t>(port_));
  if (::bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
    ::closesocket(listener);
    WSACleanup();
    throw AppError("NETWORK_ERROR", "cannot bind port " + std::to_string(port_));
  }
  if (::listen(listener, SOMAXCONN) == SOCKET_ERROR) {
    ::closesocket(listener);
    WSACleanup();
    throw AppError("NETWORK_ERROR", "cannot listen on port " + std::to_string(port_));
  }
  log_line("[server] listening on " + host_ + ":" + std::to_string(port_) + " db=" + db_path_);
  while (true) {
    SOCKET client = ::accept(listener, nullptr, nullptr);
    if (client == INVALID_SOCKET) continue;
    log_line("[server] client connected");
    std::thread([client, db_path = db_path_]() {
      handle_client(client, db_path);
      ::closesocket(client);
      log_line("[server] client disconnected");
    }).detach();
  }
}

}  // namespace ledger
