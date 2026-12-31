#pragma once

/**
 * @brief 用于启动Web服务器
 */

class WebServer {
 public:
  bool run(int requested_port, bool open_browser);
};