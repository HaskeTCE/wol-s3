#pragma once
#include <atomic>
#include <string>
#include <esp_http_server.h>
#include <esp_random.h>
#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "page.h"

namespace esphome {
namespace dashboard {

class Dashboard : public Component {
 public:
  void configure(const std::string &u, const std::string &p, uint16_t port) {
    cred_ = u + "\n" + p;
    port_ = port;
  }
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }
  void setup() override {
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.server_port = port_;
    c.ctrl_port = 32769;
    c.max_open_sockets = 3;
    c.lru_purge_enable = true;
    c.stack_size = 6144;
    if (httpd_start(&server_, &c) != ESP_OK) {
      this->mark_failed();
      return;
    }
    add_("/", HTTP_GET, [](httpd_req_t *r) {
      httpd_resp_set_type(r, "text/html; charset=utf-8");
      return httpd_resp_sendstr(r, PAGE);
    });
    add_("/state", HTTP_GET, [](httpd_req_t *r) {
      auto *d = (Dashboard *) r->user_ctx;
      if (!d->authed_(r)) return deny_(r, "401 Unauthorized");
      return httpd_resp_sendstr(r, d->on_ ? "on" : "off");
    });
    add_("/login", HTTP_POST, [](httpd_req_t *r) {
      auto *d = (Dashboard *) r->user_ctx;
      if (millis() - d->failed_at_ < 3000) return deny_(r, "429 Too Many Requests");
      if (body_(r) != d->cred_) {
        d->failed_at_ = millis();
        return deny_(r, "401 Unauthorized");
      }
      char t[33];
      snprintf(t, sizeof(t), "%08lx%08lx%08lx%08lx", (unsigned long) esp_random(), (unsigned long) esp_random(),
               (unsigned long) esp_random(), (unsigned long) esp_random());
      d->sessions_[d->next_++ % 4] = t;
      std::string cookie = std::string("s=") + t + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=604800";
      httpd_resp_set_hdr(r, "Set-Cookie", cookie.c_str());
      return httpd_resp_sendstr(r, "ok");
    });
    // Body: "<command> <milliseconds>"
    add_("/cmd", HTTP_POST, [](httpd_req_t *r) {
      auto *d = (Dashboard *) r->user_ctx;
      if (!d->authed_(r)) return deny_(r, "401 Unauthorized");
      int cmd = 0, ms = 0;
      sscanf(body_(r).c_str(), "%d %d", &cmd, &ms);
      if (cmd < 1 || cmd > 6 || (cmd == 6 && (ms < 100 || ms > 10000))) return deny_(r, "400 Bad Request");
      d->ms_ = ms;
      d->cmd_ = cmd;
      return httpd_resp_sendstr(r, "ok");
    });
  }
  // Called from YAML, on the main loop
  int take() { return cmd_.exchange(0); }
  int ms() { return ms_; }
  void set_on(bool on) { on_ = on; }

 protected:
  void add_(const char *uri, httpd_method_t m, esp_err_t (*h)(httpd_req_t *)) {
    httpd_uri_t u{};
    u.uri = uri;
    u.method = m;
    u.handler = h;
    u.user_ctx = this;
    httpd_register_uri_handler(server_, &u);
  }
  static esp_err_t deny_(httpd_req_t *r, const char *status) {
    httpd_resp_set_status(r, status);
    return httpd_resp_sendstr(r, "no");
  }
  static std::string body_(httpd_req_t *r) {
    char buf[160];
    if (r->content_len == 0 || r->content_len >= sizeof(buf)) return "";
    size_t got = 0;
    while (got < r->content_len) {
      int n = httpd_req_recv(r, buf + got, r->content_len - got);
      if (n <= 0) return "";
      got += n;
    }
    return std::string(buf, got);
  }
  bool authed_(httpd_req_t *r) {
    char v[40];
    size_t len = sizeof(v);
    if (httpd_req_get_cookie_val(r, "s", v, &len) != ESP_OK) return false;
    for (auto &s : sessions_)
      if (!s.empty() && s == v) return true;
    return false;
  }
  httpd_handle_t server_{nullptr};
  std::string cred_, sessions_[4];
  uint16_t port_{8080};
  uint32_t failed_at_{0};
  uint8_t next_{0};
  std::atomic<int> cmd_{0}, ms_{0};
  std::atomic<bool> on_{false};
};

}  // namespace dashboard
}  // namespace esphome
