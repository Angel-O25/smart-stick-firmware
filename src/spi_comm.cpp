#include "spi_comm.h"
#include "config.h"
#include <Arduino.h>
#include <driver/spi_slave.h>
#include <string.h>

WORD_ALIGNED_ATTR static uint8_t tx_buf[SPI_RX_SIZE];
WORD_ALIGNED_ATTR static uint8_t rx_buf[SPI_RX_SIZE];

static spi_slave_transaction_t trans;

static volatile bool   new_cmd = false;
static rpi_to_esp_t    last_cmd;
static portMUX_TYPE    mux = portMUX_INITIALIZER_UNLOCKED;

static void IRAM_ATTR post_trans_cb(spi_slave_transaction_t *t) {
    if (t->trans_len >= sizeof(rpi_to_esp_t) * 8) {
        rpi_to_esp_t incoming;
        memcpy(&incoming, rx_buf, sizeof(rpi_to_esp_t));
        // Only accept if it looks like a real command (not all zeros)
        if (incoming.buzzer_cmd != 0 || incoming.vibrator_cmd != 0) {
            portENTER_CRITICAL_ISR(&mux);
            last_cmd = incoming;
            new_cmd  = true;
            portEXIT_CRITICAL_ISR(&mux);
        }
    }
}

void spi_comm_init(void) {
    pinMode(PIN_ESP_IRQ, OUTPUT);
    digitalWrite(PIN_ESP_IRQ, HIGH);

    spi_bus_config_t buscfg = {};
    buscfg.mosi_io_num    = PIN_SPI_MOSI;
    buscfg.miso_io_num    = PIN_SPI_MISO;
    buscfg.sclk_io_num    = PIN_SPI_SCLK;
    buscfg.quadwp_io_num  = -1;
    buscfg.quadhd_io_num  = -1;
    buscfg.max_transfer_sz = SPI_RX_SIZE;

    spi_slave_interface_config_t slvcfg = {};
    slvcfg.mode          = 0;
    slvcfg.spics_io_num  = PIN_SPI_CS;
    slvcfg.queue_size    = 2;
    slvcfg.post_trans_cb = post_trans_cb;

    esp_err_t ret = spi_slave_initialize(SPI2_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        Serial.printf("[SPI] Init failed: %d\n", ret);
        return;
    }

    memset(tx_buf, 0, sizeof(tx_buf));
    memset(rx_buf, 0, sizeof(rx_buf));
    memset(&trans, 0, sizeof(trans));
    trans.length    = SPI_RX_SIZE * 8;
    trans.tx_buffer = tx_buf;
    trans.rx_buffer = rx_buf;
    spi_slave_queue_trans(SPI2_HOST, &trans, portMAX_DELAY);

    Serial.println("[SPI] Slave ready");
}

void spi_comm_update(const esp_to_rpi_t *pkt) {
    memcpy(tx_buf, pkt, SPI_TX_SIZE);

    digitalWrite(PIN_ESP_IRQ, LOW);

    spi_slave_transaction_t *done;
    if (spi_slave_get_trans_result(SPI2_HOST, &done, 0) == ESP_OK) {
        trans.length    = SPI_RX_SIZE * 8;
        trans.tx_buffer = tx_buf;
        trans.rx_buffer = rx_buf;
        spi_slave_queue_trans(SPI2_HOST, &trans, 0);
    }

    delayMicroseconds(10);
    digitalWrite(PIN_ESP_IRQ, HIGH);
}

bool spi_comm_get_cmd(rpi_to_esp_t *cmd) {
    portENTER_CRITICAL(&mux);
    bool got = new_cmd;
    if (got) { *cmd = last_cmd; new_cmd = false; }
    portEXIT_CRITICAL(&mux);
    return got;
}