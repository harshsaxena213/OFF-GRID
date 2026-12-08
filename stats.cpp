#include "stats.h"
#include "types.h"
#include "state.h"
#include "tx_queue.h"
#include "mesh_nodes.h"
#include <WiFi.h>

void printStats() {
  uint32_t now = millis();
  Serial.println();
  Serial.printf("===== NETWORK STATS  node #%06X '%s'  uptime %lu s =====\n",
                (unsigned)nodeId, NODE_NAME, (unsigned long)(now / 1000));
  Serial.printf("adverts heard %lu (mesh %lu) | chat fragments new %lu dup %lu | relays queued %lu dropped %lu\n",
                (unsigned long)cAllAdverts, (unsigned long)cRxAdverts,
                (unsigned long)cUniqFrags, (unsigned long)cDupFrags,
                (unsigned long)cRelayQueued, (unsigned long)cRelayDropped);
  Serial.printf("adverts sent %lu | tx queue %u | messages sent %lu received %lu | nodes online %u | wifi clients %d\n",
                (unsigned long)cTxStarted, (unsigned)txCount,
                (unsigned long)cMsgSent, (unsigned long)cMsgRecv,
                (unsigned)countOnline(), WiFi.softAPgetStationNum());
  Serial.println("DEVICES (direct neighbours):");

  bool any = false;
  for (auto& n : nodes) {
    if (!n.used) continue;
    any = true;
    bool on = (now - n.last) < NODE_TIMEOUT_MS;
    uint32_t tot = n.uniq + n.lost;
    uint32_t lossPct = tot ? (n.lost * 100 / tot) : 0;
    float dist = powf(10.0f, (-59.0f - n.rssiAvg) / 25.0f);
    Serial.printf(" %s %-12s #%06X %-5s RSSI %d (avg %d, %d..%d) %s ~%.0f m | beacons %lu loss %lu%% | it hears %u, queue %u | seen %lu s ago\n",
                  on ? "*" : "-", n.name, (unsigned)n.id, n.kind == 0 ? "esp32" : "phone",
                  (int)n.rssiLast, (int)n.rssiAvg, (int)n.rssiMin, (int)n.rssiMax,
                  quality(n.rssiAvg), dist,
                  (unsigned long)n.uniq, (unsigned long)lossPct,
                  (unsigned)n.nb, (unsigned)n.q,
                  (unsigned long)((now - n.last) / 1000));
  }
  if (!any) Serial.println(" (none heard yet)");
  Serial.println();
}
