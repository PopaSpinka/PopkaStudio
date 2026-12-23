// agentnet.h — the Agent on a board on Wi-Fi (the square 4B on the wall). 7 Dec 2026, the user: "the 4B is not a
// watch, it hangs on the wall — over Wi-Fi, the same experiment as the watch's Agent: ask, get the answer, and the
// answer spoken in the agent's voice, live as it is generated". The look is the watch's, one to one (talk.h).
//
// The other end: tools/agent_relay.py on the Mac (the same Wi-Fi) — Soniox's ear, the model (Ollama), Soniox's voice.
// The board finds it by its call (UDP 8791, "POPKA-AGENT <port>" every 2 s) or the command `agent host <ip> [port]`.
// Frames both ways: [kind u8][length u16 LE][payload] (the relay's file says each kind).
//
// talk.h calls the same functions as the watch's phone voice (voice.h): wxv_arm at the press (0.12 s) — the
// microphones on, the relay told 'P' (Soniox opens); wxv_start at the hold — 'S' and the voice from the press; let go —
// 'E'; the question's words come as they are guessed, then the answer's, and its voice into the speaker as it comes.
// While the Agent is on the screen the board keeps Wi-Fi and the relay's link up (like the watch's standing link);
// 5 s after it left — both go (Wi-Fi off, unless the clock or another holder wants it).
// Memory: the microphones' ring and the voice's are PSRAM; Wi-Fi and the speaker's bus — internal (as the Radio).
// Included from PopkaWatch.ino (HAS_AGENT_NET: face.h).
#pragma once
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Preferences.h>

#define AN_CALL_PORT 8791
#define AN_RING (1 << 17)  // the microphones' samples kept (8 s at 16 kHz): the voice while the relay comes
#define AN_SPK (1 << 19)   // the answer's voice kept (32 s at 16 kHz, 1 MB of PSRAM)
#define AN_Q_MAX 640
#define AN_A_MAX 1400
#define AN_TAIL_S 30       // after letting go: the answer at most this long

struct AnText {
  char q[AN_Q_MAX + 1], a[AN_A_MAX + 1];
  uint16_t qn, an, qseq, aseq;
  bool qdone, adone;
  char err[96];
};
static AnText *an_tx;
static portMUX_TYPE an_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool an_want, an_mic, an_commit, an_answered, an_task_on, an_flush;
static volatile bool an_hush;  // the last answer was stopped: its voice still coming is thrown away, up to this question's end
static volatile int8_t an_fail;  // 1 — no Wi-Fi or no relay, 2 — the link was lost, 4 — no microphones
static volatile int an_rate = 16000;
static int16_t *an_ring, *an_spk;
static volatile uint32_t an_w, an_r, an_sw, an_sr;  // microphones written / sent; voice come / played
static volatile uint32_t an_agent_ms;               // the Agent last on the screen (talk.h, every frame it is there)
static volatile uint32_t an_t0, an_up_ms;
static uint32_t an_commit_ms, an_link_ms, an_first_ms, an_final_ms, an_answer_ms, an_voice_ms;
static char an_host[40];
static uint16_t an_tport = 8790;
static bool an_host_fixed;  // `agent host`: not by the call

// ---------- the speaker: the answer's voice (sound.h snd_fill, the audio task) ----------
static int an_play(int16_t *buf, int n) {
  if (an_flush) return an_sr = an_sw, 0;
  const uint32_t have = an_sw - an_sr;
  const int k = (int)min<uint32_t>(have, (uint32_t)n);
  for (int i = 0; i < k; i++) buf[i] = an_spk[(an_sr + i) & (AN_SPK - 1)];
  an_sr += k;
  return k;
}

// ---------- the relay's messages ----------
static void an_took(char kind, const uint8_t *m, int n) {
  if (!an_tx) return;
  AnText &T = *an_tx;
  const uint32_t ms = millis() - an_t0;
  portENTER_CRITICAL(&an_mux);
  switch (kind) {
    case 'Q':
      if (n >= 2) {
        const int k = min(n - 2, AN_Q_MAX);
        memcpy(T.q, m + 2, k), T.q[k] = 0, T.qn = k, T.qseq++;
        if (!an_first_ms && k) an_first_ms = ms;
      }
      break;
    case 'F': T.qdone = true, T.qseq++, an_final_ms = ms; break;
    case 'A': {
      const int k = min(n, AN_A_MAX - T.an);
      if (k > 0) memcpy(T.a + T.an, m, k), T.an += k, T.a[T.an] = 0, T.aseq++;
      if (!an_answer_ms) an_answer_ms = ms;
      break;
    }
    case 'Z': T.adone = true, T.aseq++; break;
    case 'X': {
      const int k = min(n, (int)sizeof T.err - 1);
      memcpy(T.err, m, k), T.err[k] = 0, T.adone = T.qdone = true, T.aseq++, T.qseq++;
      break;
    }
  }
  portEXIT_CRITICAL(&an_mux);
  if (kind == 'Z' || kind == 'X') an_answered = true;
}

// ---------- the task: Wi-Fi, the relay, the microphones, the voice ----------
// The standing link (Wi-Fi and the relay up while the Agent is on the screen) — not on a board that is a room's receiver
// (receiver.h): its Bluetooth and Wi-Fi don't fit together, and the 4B shows the home — the Agent's place — all day:
// Wi-Fi stood for good and the receiver never started (9 Dec 2026, "the 4B lost the watch"). There Wi-Fi comes with the
// press (the microphones keep 8 s meanwhile) and goes 5 s after the answer
#if defined(FN_RECEIVER) && FN_RECEIVER
#define AN_STANDING 0
#else
#define AN_STANDING 1
#endif
static bool an_standby() { return AN_STANDING && an_agent_ms && millis() - an_agent_ms < 1500; }
static bool an_send(WiFiClient &c, char kind, const void *b = nullptr, int n = 0) {
  uint8_t h[3] = {(uint8_t)kind, (uint8_t)n, (uint8_t)(n >> 8)};
  if (c.write(h, 3) == 3 && (!n || c.write((const uint8_t *)b, n) == (size_t)n)) return true;
  c.stop();  // (half a frame went: the relay would read sound as a frame's head — the link anew)
  return false;
}
static void an_run() {
  an_task_on = true;
  static WiFiClient cli;
  static WiFiUDP udp;
  static uint8_t *msg = (uint8_t *)heap_caps_malloc(4100, MALLOC_CAP_SPIRAM);  // (internal memory: the receiver's)
  if (!msg) msg = (uint8_t *)malloc(4100);
  static int16_t chunk[320];
  bool held = false, udp_on = false, mic = false, told = false, began = false, ended = false, spk = false;
  uint32_t idle_since = 0, join_at = 0, conn_at = 0, sess_t0 = 0;
  int head = -1, need = 0, got = 0;  // a frame coming: its kind, its length, what is in
  for (;;) {
    const uint32_t now = millis();
    const bool want = an_want || an_standby();
    if (!want) {
      if (!idle_since) idle_since = now;
      if (now - idle_since > 5000) break;  // (the Agent left: Wi-Fi and the link go)
    } else idle_since = 0;
    // a new session (the press): its flags fresh
    if (an_want && an_t0 != sess_t0) sess_t0 = an_t0, told = began = ended = false;
    // Wi-Fi: held while the Agent is here
    if (want && !held) held = true, hclk_holds |= HCLK_HOLD_AGENT, halo_stay_awake(true);
    if (want && WiFi.status() != WL_CONNECTED && (!join_at || now - join_at > 12000)) {
      join_at = now;
      hclk_room();  // (the room receiver's Bluetooth steps aside first: HaloClock.h)
      WiFi.mode(WIFI_STA), WiFi.setSleep(false);
      halo_clock_join(true);
      LOG("agent: joining Wi-Fi\n");
    }
    const bool net = WiFi.status() == WL_CONNECTED;
    if (an_want && !net && join_at && now - join_at > 11000 && !an_fail) an_fail = 1, LOG("agent: no Wi-Fi\n");
    // the relay's call
    if (net && !an_host_fixed && !cli.connected()) {
      if (!udp_on) udp_on = udp.begin(AN_CALL_PORT);
      while (udp_on && udp.parsePacket() > 0) {
        char b[48];
        const int k = udp.read(b, sizeof b - 1);
        b[k > 0 ? k : 0] = 0;
        if (!strncmp(b, "POPKA-AGENT ", 12)) {
          const String ip = udp.remoteIP().toString();
          if (strcmp(an_host, ip.c_str())) LOG("agent: the relay at %s:%d\n", ip.c_str(), atoi(b + 12));
          strlcpy(an_host, ip.c_str(), sizeof an_host), an_tport = atoi(b + 12);
        }
      }
    }
    // the link
    if (net && an_host[0] && !cli.connected() && (!conn_at || now - conn_at > 2000)) {
      conn_at = now, head = -1;
      if (cli.connect(an_host, an_tport, 1500)) {
        cli.setNoDelay(true);
        if (!an_link_ms && an_want) an_link_ms = max<uint32_t>(1, now - an_t0);
        LOG("agent: linked to %s:%u\n", an_host, an_tport);
        told = false;
      }
    }
    if (an_want && !an_link_ms && cli.connected()) an_link_ms = max<uint32_t>(1, now - an_t0);
    if (an_want && !cli.connected() && !an_fail && now - an_t0 > 6000 && !an_link_ms) an_fail = 1, LOG("agent: no relay\n");
    if (an_want && began && !cli.connected() && !an_fail) an_fail = 2, LOG("agent: the relay went away\n");
    // the microphones: from the press till let go
    if (an_mic && !mic && !an_fail) {
      const int r = halo_mic_begin(16000);
      if (r > 0) {
        mic = true, an_rate = r;
        snd_begin(r);  // (the speaker on the same bus: its voice later)
        if (!spk) spk = true, snd_agent = an_play;
      } else an_fail = 4, LOG("agent: no microphones\n");
    }
    if (mic) {
      int k;
      while ((k = halo_mic_read(chunk, 320)) > 0)
        for (int i = 0; i < k; i++) an_ring[an_w++ & (AN_RING - 1)] = chunk[i];
      if (an_w - an_r > AN_RING) an_r = an_w - AN_RING;
      if (!an_mic) halo_mic_end(), mic = false, LOG("agent: let go — %.1f s of voice\n", an_w / (float)an_rate);
    }
    // to the relay
    if (cli.connected() && an_want) {
      if (!told) {
        const uint16_t r = an_rate;
        told = an_send(cli, 'P', &r, 2);
      }
      if (told && an_commit && !began) {
        const uint16_t r = an_rate;
        began = an_send(cli, 'S', &r, 2);
      }
      for (int k = 0; began && k < 6; k++) {  // (20 ms a frame, up to 6 a round: the voice kept while linking catches up)
        const uint32_t have = an_w - an_r;
        if (!have || (have < 320 && mic)) break;
        const int ns = (int)min<uint32_t>(have, 320);
        for (int i = 0; i < ns; i++) chunk[i] = an_ring[(an_r + i) & (AN_RING - 1)];
        if (!an_send(cli, 'a', chunk, ns * 2)) break;
        an_r += ns;
      }
      if (began && !ended && !mic && !an_mic && an_w == an_r) {
        an_hush = false;  // (the next voice is this question's)
        ended = an_send(cli, 'E'), an_up_ms = millis();
      }
    }
    if (cli.connected() && told && !an_want && (!an_answered || an_hush)) an_send(cli, 'C'), told = false;  // (dropped)
    // from the relay: whole frames; the voice only while its ring has room (the relay waits — TCP)
    while (cli.connected() && cli.available()) {
      if (head < 0) {
        if (cli.available() < 3) break;
        uint8_t h[3];
        cli.read(h, 3);
        head = h[0], need = h[1] | h[2] << 8, got = 0;
        if (need > 4100) need = 4100;
      }
      if (head == 'V' && !an_hush && AN_SPK - (an_sw - an_sr) < (uint32_t)need / 2 + 64) break;
      if (got < need) got += cli.read(msg + got, need - got);
      if (got < need) break;
      if (head == 'V') {
        if (an_hush) {  // (the answer that was stopped: what is still on its way)
          head = -1;
          continue;
        }
        an_flush = false;
        const int ns = need / 2;
        const int16_t *s = (const int16_t *)msg;
        for (int i = 0; i < ns; i++) an_spk[(an_sw + i) & (AN_SPK - 1)] = s[i];
        an_sw += ns;
        if (!an_voice_ms) an_voice_ms = millis() - an_t0, LOG("agent: the voice — %lu ms after the press\n", (unsigned long)an_voice_ms);
        if (!spk) spk = true, snd_agent = an_play, snd_begin(an_rate);
      } else if (head != 'W') {
        an_took((char)head, msg, need);
      }
      head = -1;
    }
    if (an_want && an_answered) an_want = false;
    if (an_want && !an_mic && an_up_ms && millis() - an_up_ms > AN_TAIL_S * 1000) an_want = false, LOG("agent: no answer in %d s\n", AN_TAIL_S);
    if (an_want && an_fail && !an_mic) an_want = false;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (mic) halo_mic_end();
  cli.stop();
  if (udp_on) udp.stop();
  if (held) {
    hclk_holds &= ~HCLK_HOLD_AGENT;
    if (!hclk_busy && !hclk_holds) WiFi.disconnect(true), WiFi.mode(WIFI_OFF);
    halo_stay_awake(false);
  }
  LOG("agent: Wi-Fi off — the Agent left\n");
  an_task_on = false;
}
// Parked between calls, woken by a notify: a task deleting itself with caps can hang IDF (voice.h, 9 Dec 2026)
static TaskHandle_t an_th;
static void an_task(void *) {
  for (;;) {
    an_run();
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  }
}
static bool an_task_up() {
  if (an_task_on) return true;
  if (!an_ring) an_ring = (int16_t *)heap_caps_malloc(AN_RING * 2, MALLOC_CAP_SPIRAM);
  if (!an_spk) an_spk = (int16_t *)heap_caps_malloc(AN_SPK * 2, MALLOC_CAP_SPIRAM);
  if (!an_tx) an_tx = (AnText *)heap_caps_calloc(1, sizeof(AnText), MALLOC_CAP_SPIRAM);
  if (!an_ring || !an_spk || !an_tx) return LOG("agent: no PSRAM\n"), false;
  an_task_on = true;  // (before it runs: no second one)
  if (an_th) xTaskNotifyGive(an_th);
  else if (xTaskCreatePinnedToCoreWithCaps(an_task, "agent", 6144, nullptr, 3, &an_th, 0, MALLOC_CAP_SPIRAM) != pdPASS)
    return an_th = nullptr, an_task_on = false, LOG("agent: no task\n"), false;
  return true;
}

// ---------- talk.h's side (the same names as the watch's voice.h) ----------
static void wxv_agent() {  // every frame the Agent is on the screen: Wi-Fi and the relay kept ready
  an_agent_ms = millis();
  if (AN_STANDING && !an_task_on) an_task_up();
}
static bool wxv_arm() {
  if (!an_task_up()) return false;
  an_flush = an_hush = true;  // (a new question: the last answer's voice stops)
  portENTER_CRITICAL(&an_mux);
  const uint16_t qs = an_tx->qseq + 1, as = an_tx->aseq + 1;
  memset(an_tx, 0, sizeof *an_tx);
  an_tx->qseq = qs, an_tx->aseq = as;
  portEXIT_CRITICAL(&an_mux);
  an_w = an_r = 0, an_fail = 0, an_up_ms = 0, an_answered = false, an_commit = false;
  an_commit_ms = an_link_ms = an_first_ms = an_final_ms = an_answer_ms = an_voice_ms = 0;
  an_t0 = millis();
  an_mic = true, an_want = true;
  LOG("agent: armed\n");
  return true;
}
static bool wxv_start() {
  if (!(an_want && an_mic && !an_commit) && !wxv_arm()) return false;
  an_commit_ms = max<uint32_t>(1, millis() - an_t0), an_commit = true;
  LOG("agent: listening — held %lu ms after the press%s\n", (unsigned long)an_commit_ms, an_link_ms ? ", the relay here" : "");
  return true;
}
static void wxv_disarm() {
  if (!an_commit) an_mic = false, an_want = false;
}
static void wxv_letgo() {
  if (an_mic) an_mic = false;
}
static void wxv_stop() {  // the Agent left (a tap, another screen): no more of it, its voice too
  an_mic = false, an_want = false, an_flush = an_hush = true;
}
static int wxv_failed() { return an_fail; }
static bool wxv_linked() { return an_link_ms != 0; }
static bool wxv_read(uint16_t &qseq, char *q, int &qn, bool &qdone, uint16_t &aseq, char *a, int &an, bool &adone) {
  if (!an_tx) return false;
  bool changed = false;
  portENTER_CRITICAL(&an_mux);
  const AnText &T = *an_tx;
  if (T.qseq != qseq) qseq = T.qseq, memcpy(q, T.q, T.qn + 1), qn = T.qn, qdone = T.qdone, changed = true;
  if (T.aseq != aseq) {
    aseq = T.aseq, adone = T.adone, changed = true;
    if (T.err[0]) {
      const int k = strlen(T.err);
      memcpy(a, T.err, k + 1), an = k;
    } else memcpy(a, T.a, T.an + 1), an = T.an;
  }
  portEXIT_CRITICAL(&an_mux);
  return changed;
}

static void agentnet_build() {
  Preferences p;
  if (p.begin("agent", true)) {
    p.getString("host", an_host, sizeof an_host), an_tport = p.getUShort("port", 8790), p.end();
    an_host_fixed = an_host[0] != 0;
  }
  halo_command("agent", [](const char *a) {
    while (*a == ' ') a++;
    if (!strncmp(a, "host", 4)) {
      char h[40] = "";
      int port = 8790;
      sscanf(a + 4, " %39s %d", h, &port);
      strlcpy(an_host, h, sizeof an_host), an_tport = port, an_host_fixed = h[0] != 0;
      Preferences p;
      if (p.begin("agent", false)) p.putString("host", an_host), p.putUShort("port", an_tport), p.end();
      return (void)LOG("agent: the relay %s\n", an_host_fixed ? an_host : "by its call");
    }
    LOG("agent: %s, relay %s:%u%s, Wi-Fi %s — held at %lu ms, relay at %lu, first words %lu, final %lu, answer %lu, "
        "voice %lu; fail %d; internal %u KB free (largest %u)\n",
        an_want ? "on" : an_task_on ? "ready" : "idle", an_host[0] ? an_host : "?", an_tport, an_host_fixed ? "" : " (by its call)",
        WiFi.status() == WL_CONNECTED ? "on" : "off", (unsigned long)an_commit_ms, (unsigned long)an_link_ms,
        (unsigned long)an_first_ms, (unsigned long)an_final_ms, (unsigned long)an_answer_ms, (unsigned long)an_voice_ms, an_fail,
        (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
        (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024));
  });
}
