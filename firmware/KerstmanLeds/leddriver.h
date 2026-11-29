// Eigen led-driver: WS2812B versturen met de RMT van de ESP32-C3 (ESP-IDF 5, driver/rmt_tx.h).
//
// Waarom niet strip.show() van Adafruit? Die blokkeert tot het hele beeld weg is (~30 us per
// led, 516 leds = 15 ms) en vraagt per led ~96 bytes werkgeheugen. Deze driver:
//   - kopieert het beeld (GRB, 3 bytes per led) naar een eigen zendbuffer (één keer voor
//     MAX_LEDS gereserveerd) en verstuurt het op de achtergrond;
//   - de hoofdlus rekent intussen het volgende beeld uit;
//   - de volgende show wacht alleen als het vorige beeld nog onderweg is, plus de
//     reset-pauze (LED_RESET_US laag) die de leds nodig hebben om het beeld over te nemen.
//
// Gebruik: ledInit(pin, maxLeds) één keer, daarna ledShow(strip.getPixels(), NUM_LEDS).
// Wie het beeld nog wil bewerken zonder de pixelbuffer te veranderen: ledBegin() geeft de
// zendbuffer (na wachten), daarin schrijven, dan ledSend(n).
#pragma once
#include <driver/rmt_tx.h>
#include <esp_timer.h>

#define LED_RMT_HZ     10000000   // 10 MHz: 1 tik = 0,1 us
#define LED_RESET_US   300        // pauze tussen beelden: oude WS2812B > 50 us, nieuwere (V5) > 280 us
                                  // (Adafruit wachtte ook 300 us); kost per beeld bijna niets
#define LED_WAIT_MS    100        // langer wachten op het vorige beeld = er is iets mis

static rmt_channel_handle_t ledChan = nullptr;
static rmt_encoder_handle_t ledEnc = nullptr;
static uint8_t  *ledTx = nullptr;          // zendbuffer, 3 bytes per led (GRB)
static uint16_t  ledMax = 0;               // zoveel leds past in de zendbuffer
static int8_t    ledPin = -1;
static volatile bool    ledBusy = false;   // er is een beeld onderweg
static volatile int64_t ledDoneAt = 0;     // esp_timer-tijd (us) waarop het laatste beeld klaar was
static volatile uint32_t ledTxUs = 0;      // hoe lang het laatste beeld onderweg was (us)
static int64_t  ledStartAt = 0;
static uint32_t ledErrors = 0;             // mislukte of te lang durende zendingen

// Wordt aangeroepen (in de interrupt) als het hele beeld verstuurd is
static bool IRAM_ATTR ledOnDone(rmt_channel_handle_t, const rmt_tx_done_event_data_t *, void *) {
  int64_t now = esp_timer_get_time();
  ledTxUs = (uint32_t)(now - ledStartAt);
  ledDoneAt = now;
  ledBusy = false;
  return false;                                         // geen taak wakker te maken
}

static bool ledMakeChannel(uint8_t pin) {
  rmt_tx_channel_config_t cfg = {};
  cfg.gpio_num = (gpio_num_t)pin;
  cfg.clk_src = RMT_CLK_SRC_DEFAULT;
  cfg.resolution_hz = LED_RMT_HZ;
  cfg.trans_queue_depth = 2;
  // 96 symbolen = beide zendblokken van de C3: minder vaak bijvullen (elke 6 bytes i.p.v. 3),
  // dus minder kans op haperingen als wifi even de processor bezet. Lukt dat niet: 48.
  cfg.mem_block_symbols = 96;
  esp_err_t e = rmt_new_tx_channel(&cfg, &ledChan);
  if (e != ESP_OK) { cfg.mem_block_symbols = 48; e = rmt_new_tx_channel(&cfg, &ledChan); }
  if (e != ESP_OK) { ledChan = nullptr; LOG("leds: RMT-kanaal op GPIO%u mislukt (%s)\n", pin, esp_err_to_name(e)); return false; }
  rmt_tx_event_callbacks_t cbs = {};
  cbs.on_trans_done = ledOnDone;
  rmt_tx_register_event_callbacks(ledChan, &cbs, nullptr);
  e = rmt_enable(ledChan);
  if (e != ESP_OK) { rmt_del_channel(ledChan); ledChan = nullptr; LOG("leds: RMT aanzetten mislukt (%s)\n", esp_err_to_name(e)); return false; }
  ledPin = pin; ledBusy = false; ledDoneAt = esp_timer_get_time();
  return true;
}

static void ledDropChannel() {
  if (!ledChan) return;
  if (ledBusy) rmt_tx_wait_all_done(ledChan, LED_WAIT_MS);
  rmt_disable(ledChan);
  rmt_del_channel(ledChan);
  ledChan = nullptr; ledBusy = false; ledPin = -1;
}

// Eén keer bij het opstarten: zendbuffer voor maxLeds leds, encoder en kanaal op deze pin
static bool ledInit(uint8_t pin, uint16_t maxLeds) {
  if (!ledTx) {
    ledTx = (uint8_t *)heap_caps_calloc((size_t)maxLeds * 3, 1, MALLOC_CAP_8BIT);
    if (!ledTx) { LOG("leds: geen geheugen voor de zendbuffer\n"); return false; }
    ledMax = maxLeds;
  }
  if (!ledEnc) {
    // WS2812B: 0 = 0,3 us hoog + 0,9 us laag, 1 = 0,9 us hoog + 0,3 us laag, hoogste bit eerst
    rmt_bytes_encoder_config_t ec = {};
    ec.bit0.level0 = 1; ec.bit0.duration0 = 3; ec.bit0.level1 = 0; ec.bit0.duration1 = 9;
    ec.bit1.level0 = 1; ec.bit1.duration0 = 9; ec.bit1.level1 = 0; ec.bit1.duration1 = 3;
    ec.flags.msb_first = 1;
    if (rmt_new_bytes_encoder(&ec, &ledEnc) != ESP_OK) { ledEnc = nullptr; LOG("leds: encoder mislukt\n"); return false; }
  }
  ledDropChannel();
  return ledMakeChannel(pin);
}

// Andere datapin: kanaal weggooien en op de nieuwe GPIO opnieuw maken
static bool ledReconfigure(uint8_t pin) {
  if (ledChan && pin == ledPin) return true;
  ledDropChannel();
  return ledMakeChannel(pin);
}

// Wachten tot het vorige beeld helemaal weg is (true = gelukt)
static bool ledWait() {
  if (!ledChan) return false;
  if (!ledBusy) return true;
  if (rmt_tx_wait_all_done(ledChan, LED_WAIT_MS) != ESP_OK) { ledErrors++; return false; }
  ledBusy = false;
  return true;
}

// Zendbuffer om het volgende beeld in te schrijven; wacht op het vorige beeld + reset-pauze.
// nullptr = driver werkt niet (beeld overslaan).
static uint8_t *ledBegin() {
  if (!ledChan || !ledTx || !ledWait()) return nullptr;
  while (esp_timer_get_time() - ledDoneAt < LED_RESET_US) { }   // hooguit LED_RESET_US
  return ledTx;
}

// Zendbuffer (de eerste n leds) op de achtergrond versturen
static bool ledSend(uint16_t n) {
  if (!ledChan || !ledTx) return false;
  if (n > ledMax) n = ledMax;
  if (!n) return true;
  rmt_transmit_config_t tc = {};
  tc.loop_count = 0;
  tc.flags.eot_level = 0;                               // daarna laag = reset
  ledStartAt = esp_timer_get_time();
  ledBusy = true;
  esp_err_t e = rmt_transmit(ledChan, ledEnc, ledTx, (size_t)n * 3, &tc);
  if (e != ESP_OK) { ledBusy = false; ledErrors++; return false; }
  return true;
}

// Beeld (GRB, 3 bytes per led) kopiëren en asynchroon versturen
static bool ledShow(const uint8_t *grb, uint16_t n) {
  uint8_t *out = ledBegin();
  if (!out || !grb) return false;
  if (n > ledMax) n = ledMax;
  memcpy(out, grb, (size_t)n * 3);
  return ledSend(n);
}

static uint32_t ledFrameUs() { return ledTxUs; }        // verzendtijd van het laatste beeld
