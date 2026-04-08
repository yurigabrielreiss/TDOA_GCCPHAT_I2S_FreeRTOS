#include <stdio.h>
#include <stdlib.h>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"

#define BUFFER_SIZE 1024
#define FREQ_SAMPLE 16000 // testar com valores menores

#define I2S_STD_BCLK_PIN GPIO_NUM_26
#define I2S_STD_WS_PIN GPIO_NUM_25
#define I2S_STD_SD_PIN GPIO_NUM_33

static i2s_chan_handle_t rx_chan0;
static i2s_chan_handle_t rx_chan1;

static void i2s_init_std_simplex(void){
    i2s_chan_config_t rx_chan0_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    i2s_chan_config_t rx_chan1_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_SLAVE);
    
    ESP_ERROR_CHECK(i2s_new_channel(&rx_chan0_cfg, NULL, &rx_chan0));
    ESP_LOGI("I2S", "rx_chan0 - CANAL CRIADO");

    ESP_ERROR_CHECK(i2s_new_channel(&rx_chan1_cfg, NULL, &rx_chan1));
    ESP_LOGI("I2S", "rx_chan1 - CANAL CRIADO");

    // slot - rx_chan0/rx_chan1
    i2s_std_slot_config_t slot_cfg = {
        .data_bit_width = I2S_DATA_BIT_WIDTH_24BIT,
        .slot_bit_width = I2S_DATA_BIT_WIDTH_32BIT,
        .slot_mode = I2S_SLOT_MODE_STEREO,
        .slot_mask = I2S_STD_SLOT_BOTH, // lê L/R
        .ws_width = I2S_DATA_BIT_WIDTH_32BIT,
        .ws_pol = false, // WS ativo baixo
        .bit_shift = true,
        .msb_right = false, // alinha à esquerda
    };

    // clock - rx_chan0/rx_chan1
    i2s_std_clk_config_t clk_cfg = {
        .sample_rate_hz = FREQ_SAMPLE,
        .clk_src = I2S_CLK_SRC_DEFAULT,
        .mclk_multiple = I2S_MCLK_MULTIPLE_256, // sample_rate * 256
    };

    // pins - rx_chan0/rx_chan1
    i2s_std_gpio_config_t gpio_cfg = {
        .mclk = I2S_GPIO_UNUSED,
        .bclk = I2S_STD_BCLK_PIN,
        .ws = I2S_STD_WS_PIN,
        .din = I2S_STD_SD_PIN,
        .dout = I2S_GPIO_UNUSED,
        .invert_flags = {
            .mclk_inv = false,
            .bclk_inv = false,
            .ws_inv = false,
        },
    };

    // config - rx_chan0/rx_chan1
    i2s_std_config_t rx_std_cfg = {
        .clk_cfg = clk_cfg,
        .slot_cfg = slot_cfg,
        .gpio_cfg = gpio_cfg,
    };

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_chan0, &rx_std_cfg));
    ESP_LOGI("I2S", "rx_chan0 - CANAL CONFIGURADO");

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_chan1, &rx_std_cfg));
    ESP_LOGI("I2S", "rx_chan1 - CANAL CONFIGURADO");
}

static void i2s_read_task(void * args){
    // MALLOC_CAP_DMA = memória alocada pode ser acessada por DMA
    // MALLOC_CAP_INTERNAL = força alocação na SRAM interna (que é mais rápida)
    uint32_t *buffer = heap_caps_malloc(BUFFER_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if(buffer == NULL){
        ESP_LOGE("MEMORIA", "Falha ao alocar buffer para leitura do I2S");
        esp_restart();
    }
    size_t read_bytes = 0;

    ESP_ERROR_CHECK(i2s_channel_enable(rx_chan0));

    while(1){
        if(i2s_channel_read(rx_chan0, buffer, BUFFER_SIZE, &read_bytes, 1000))
            ESP_LOGI("I2S", "Lidos %d bytes", read_bytes);
        else
            ESP_LOGE("I2S", "Erro ao ler dados do I2S");
        vTaskDelay(pdMS_TO_TICKS(1000)); // Delay de 1 segundo
    }
}

void app_main(void){
    printf("Chamando a execução das Tasks\n");

    i2s_init_std_simplex();

    xTaskCreate(i2s_read_task, "I2S Read Task", 4096, NULL, 5, NULL);
}