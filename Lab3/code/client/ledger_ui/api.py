"""TCP 客户端：与 C++ 服务端使用逐行 JSON 通信。"""
from __future__ import annotations

import json
import socket
from typing import Any


class ApiError(Exception):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code
        self.message = message


class LedgerApi:
    def __init__(self, host: str = "127.0.0.1", port: int = 8765, timeout: float = 6.0) -> None:
        self.host = host
        self.port = port
        self.timeout = timeout
        self._socket: socket.socket | None = None
        self._file: Any = None
        self._request_id = 0

    def connect(self) -> None:
        self.close()
        self._socket = socket.create_connection((self.host, self.port), timeout=self.timeout)
        self._socket.settimeout(self.timeout)
        self._file = self._socket.makefile("rwb")

    def close(self) -> None:
        try:
            if self._file is not None:
                self._file.close()
        except OSError:
            pass
        try:
            if self._socket is not None:
                self._socket.close()
        except OSError:
            pass
        self._file = None
        self._socket = None

    def call(self, action: str, data: dict[str, Any] | None = None, token: str = "") -> dict[str, Any]:
        if self._socket is None:
            self.connect()
        self._request_id += 1
        request = {"id": self._request_id, "action": action, "data": data or {}, "token": token}
        try:
            payload = (json.dumps(request, ensure_ascii=False) + "\n").encode("utf-8")
            assert self._file is not None
            self._file.write(payload)
            self._file.flush()
            line = self._file.readline()
        except OSError as exc:
            self.close()
            raise ApiError("CONNECTION", f"无法连接服务端：{exc}") from exc
        if not line:
            self.close()
            raise ApiError("CONNECTION", "服务端已关闭连接")
        try:
            response = json.loads(line.decode("utf-8"))
        except json.JSONDecodeError as exc:
            raise ApiError("BAD_RESPONSE", f"服务端响应不是合法 JSON：{exc}") from exc
        if not response.get("ok", False):
            error = response.get("error", {})
            raise ApiError(error.get("code", "UNKNOWN"), error.get("message", "操作失败"))
        return response.get("data", {})
