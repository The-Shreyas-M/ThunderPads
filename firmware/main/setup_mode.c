#include "setup_mode.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "tp_config.h"
#include "drum_synth.h"

static const char *TAG = "setup";
static tp_config_t s_cfg;

extern const char page_start[] asm("_binary_setup_page_html_start");
extern const char page_end[]   asm("_binary_setup_page_html_end");

typedef struct { const char *name; uint8_t s[TP_PADS]; } preset_t;
static const preset_t PRESETS[] = {
    { "Acoustic",   { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "808",        { 8, 9, 13, 13, 10, 10, 11, 12 } },
    { "909",        { 14, 15, 2, 3, 16, 17, 18, 19 } },
    { "Retro chip", { 20, 21, 22, 23, 22, 23, 21, 20 } },
    { "Tabla",      { 24, 25, 26, 27, 28, 24, 25, 27 } },
    { "Dholak",     { 29, 30, 29, 30, 31, 32, 33, 31 } },
    { "Electro mix",{ 14, 9, 13, 12, 10, 17, 11, 19 } },
    { "Latin",      { 32, 33, 32, 33, 31, 12, 7, 30 } },
};
#define NUM_PRESETS ((int)(sizeof(PRESETS) / sizeof(PRESETS[0])))

static void send_arr(httpd_req_t *req, const uint8_t *a)
{
    char t[48]; int n = 0;
    t[n++] = '[';
    for (int i = 0; i < TP_PADS; i++) n += snprintf(t + n, sizeof(t) - n, "%s%d", i ? "," : "", a[i]);
    t[n++] = ']';
    httpd_resp_send_chunk(req, t, n);
}

static esp_err_t page_get(httpd_req_t *req)
{
    const char *marker = strstr(page_start, "/*DATA*/");
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send_chunk(req, page_start, marker - page_start);
    httpd_resp_sendstr_chunk(req, "var D={names:[");
    for (int v = 0; v < NUM_VOICES; v++) {
        httpd_resp_sendstr_chunk(req, v ? ",'" : "'");
        httpd_resp_sendstr_chunk(req, voice_def(v)->name);
        httpd_resp_sendstr_chunk(req, "'");
    }
    httpd_resp_sendstr_chunk(req, "],presets:[");
    for (int i = 0; i < NUM_PRESETS; i++) {
        httpd_resp_sendstr_chunk(req, i ? ",{n:'" : "{n:'");
        httpd_resp_sendstr_chunk(req, PRESETS[i].name);
        httpd_resp_sendstr_chunk(req, "',s:");
        send_arr(req, PRESETS[i].s);
        httpd_resp_sendstr_chunk(req, "}");
    }
    httpd_resp_sendstr_chunk(req, "],slots:[");
    for (int i = 0; i < TP_SLOTS; i++) {
        uint8_t a[TP_PADS];
        if (i) httpd_resp_sendstr_chunk(req, ",");
        if (tp_slot_load(i, a)) send_arr(req, a); else httpd_resp_sendstr_chunk(req, "null");
    }
    httpd_resp_sendstr_chunk(req, "],cur:");
    send_arr(req, s_cfg.sound);
    char t[24]; int n = snprintf(t, sizeof(t), ",vol:%d};", s_cfg.volume);
    httpd_resp_send_chunk(req, t, n);
    const char *rest = marker + strlen("/*DATA*/");
    httpd_resp_send_chunk(req, rest, (page_end - 1) - rest);   // embedded text ends with a 0 byte
    return httpd_resp_send_chunk(req, NULL, 0);
}

static int get_val(const char *body, const char *key)
{
    size_t kl = strlen(key);
    for (const char *p = body; (p = strstr(p, key)) != NULL; p += kl) {
        if ((p == body || p[-1] == '&') && p[kl] == '=') return atoi(p + kl + 1);
    }
    return -1;
}

static bool read_body(httpd_req_t *req, char *body, size_t cap)
{
    int len = req->content_len < (int)cap - 1 ? req->content_len : (int)cap - 1;
    int got = 0;
    while (got < len) {
        int r = httpd_req_recv(req, body + got, len - got);
        if (r <= 0) return false;
        got += r;
    }
    body[got] = 0;
    return true;
}

static void parse_sounds(const char *body, uint8_t out[TP_PADS])
{
    for (int p = 0; p < TP_PADS; p++) {
        char key[4] = { 'p', (char)('0' + p), 0 };
        int v = get_val(body, key);
        if (v >= 0 && v < NUM_VOICES) out[p] = (uint8_t)v;
    }
}

static esp_err_t slot_post(httpd_req_t *req)
{
    char body[200];
    if (!read_body(req, body, sizeof(body))) return ESP_FAIL;
    int n = get_val(body, "n");
    uint8_t s[TP_PADS];
    memcpy(s, s_cfg.sound, sizeof(s));
    parse_sounds(body, s);
    if (n >= 0 && n < TP_SLOTS) tp_slot_save(n, s);
    return httpd_resp_sendstr(req, "ok");
}

static esp_err_t save_post(httpd_req_t *req)
{
    char body[200];
    if (!read_body(req, body, sizeof(body))) return ESP_FAIL;
    parse_sounds(body, s_cfg.sound);
    int vol = get_val(body, "vol");
    if (vol >= 1 && vol <= TP_VOL_MAX) s_cfg.volume = (uint8_t)vol;
    tp_config_save(&s_cfg);
    httpd_resp_sendstr(req, "ok");
    vTaskDelay(pdMS_TO_TICKS(800));
    esp_restart();
    return ESP_OK;
}

void setup_mode_run(void)
{
    tp_config_load(&s_cfg);
    gpio_reset_pin(2);
    gpio_set_direction(2, GPIO_MODE_OUTPUT);
    gpio_set_level(2, 1);   // LED on = setup mode

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t wic = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wic));
    wifi_config_t wc = { 0 };
    strcpy((char *)wc.ap.ssid, "ThunderPads");
    wc.ap.ssid_len = strlen("ThunderPads");
    wc.ap.channel = 6;
    wc.ap.max_connection = 2;
    wc.ap.authmode = WIFI_AUTH_OPEN;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());

    httpd_handle_t srv = NULL;
    httpd_config_t hc = HTTPD_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(httpd_start(&srv, &hc));
    httpd_uri_t g = { .uri = "/", .method = HTTP_GET, .handler = page_get };
    httpd_uri_t p = { .uri = "/save", .method = HTTP_POST, .handler = save_post };
    httpd_uri_t q = { .uri = "/slot", .method = HTTP_POST, .handler = slot_post };
    httpd_register_uri_handler(srv, &g);
    httpd_register_uri_handler(srv, &p);
    httpd_register_uri_handler(srv, &q);
    ESP_LOGI(TAG, "SETUP MODE: join Wi-Fi 'ThunderPads' (open), browse to http://192.168.4.1");

    // the switch (D14 to GND) leaves setup without saving
    gpio_reset_pin(14);
    gpio_set_direction(14, GPIO_MODE_INPUT);
    gpio_set_pull_mode(14, GPIO_PULLUP_ONLY);
    int held = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(50));
        held = gpio_get_level(14) == 0 ? held + 1 : 0;
        if (held == 1) vTaskDelay(pdMS_TO_TICKS(600));   // ignore the press that got us here
        if (held >= 20) { ESP_LOGI(TAG, "switch held: leaving setup"); esp_restart(); }
    }
}
