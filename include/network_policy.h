#pragma once
#include <stdint.h>

namespace rc {
// Addresses are supplied in network byte order, independent of IPAddress's cast.
inline bool usableAddress(uint32_t ip) {
  return (ip >> 24) != 0 && (ip >> 24) != 127 && (ip >> 24) < 224
      && (ip >> 16) != 0xa9fe;
}
inline bool usableLease(uint32_t ip, uint32_t mask, uint32_t gateway) {
  uint32_t hostBits = ~mask;
  return usableAddress(ip) && usableAddress(gateway) && mask && hostBits
      && (hostBits & (hostBits + 1)) == 0
      && (ip & hostBits) != 0 && (ip & hostBits) != hostBits
      && gateway != ip && (gateway & mask) == (ip & mask)
      && (gateway & hostBits) != 0 && (gateway & hostBits) != hostBits;
}

struct NetworkDecision { bool retry=false, resetStation=false, openPortal=false, closePortal=false; };
class ReconnectPolicy {
 public:
  static constexpr uint32_t ATTEMPT_MS=60000, SLOW_ATTEMPT_MS=90000, PORTAL_MS=60000, STABLE_MS=5000;
  uint32_t attempts=0, totalAttempts=0;
  void start(uint32_t now) {
    online=false; offlineAt=attemptAt=now; attempts=1; ++totalAttempts;
  }
  uint32_t retryIn(uint32_t now) const {
    if(online) return 0;
    uint32_t interval=attempts>=4 ? SLOW_ATTEMPT_MS : ATTEMPT_MS;
    uint32_t elapsed=now-attemptAt;
    return elapsed>=interval ? 0 : interval-elapsed;
  }
  NetworkDecision tick(uint32_t now, bool ready, bool portalActive, bool automaticPortal, bool blocked) {
    NetworkDecision d;
    if(ready) {
      if(!online) { online=true; onlineAt=now; }
      if(now-onlineAt>=STABLE_MS) {
        attempts=0;
        d.closePortal=portalActive && automaticPortal && !blocked;
      }
      return d;
    }
    if(online) { online=false; offlineAt=now; attemptAt=now-ATTEMPT_MS; }
    if(blocked) return d;
    d.openPortal=!portalActive && now-offlineAt>=PORTAL_MS;
    if(retryIn(now)==0) {
      d.retry=true; ++attempts; ++totalAttempts; attemptAt=now;
      d.resetStation=true;
    }
    return d;
  }
 private:
  bool online=false;
  uint32_t offlineAt=0, attemptAt=0, onlineAt=0;
};
} // namespace rc
