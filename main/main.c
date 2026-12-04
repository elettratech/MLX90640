#include "esp_http_server.h"
#include "esp_log.h"

static httpd_handle_t iniciar_servidor_http(void);

#include <stdio.h>
#include <stdbool.h>

#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"

#include "i2c.h"
#include "mlx90640.h"
#include "HCF_WIFI.h"

#include "esp_system.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#define WIFI_SSID "coqueiro"
#define WIFI_PASSWORD "amigos12"

// BOTAO DE CAPTURA
#define BOTAO_FOTO_GPIO GPIO_NUM_25
#define TEMPO_DEBOUNCE_MS 50

#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static const char *TAG_HTTP = "ELETTRA_HTTP";
static float foto_publicada[768];
static uint32_t id_foto = 0;
static bool foto_disponivel = false;

static portMUX_TYPE foto_mux = portMUX_INITIALIZER_UNLOCKED;

/*static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT)
    {
        if (event_id == WIFI_EVENT_STA_START)
        {
            printf("WIFI INICIADO! CONECTANDO...\n");
        }

        else if (event_id == WIFI_EVENT_STA_CONNECTED)
        {
            printf("ELETTRA CONECTADA AO WIFI!\n");
        }

        else if (event_id == WIFI_EVENT_STA_DISCONNECTED)
        {
            wifi_event_sta_disconnected_t *info =
                (wifi_event_sta_disconnected_t *) event_data;

            printf("WIFI DESCONECTADO! MOTIVO: %d\n", info->reason);

            esp_wifi_connect();
        }
    }

    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *) event_data;

        printf("ELETTRA RECEBEU IP!\n");
        printf("IP: " IPSTR "\n", IP2STR(&event->ip_info.ip));
    }
}

// Função para conectar ao Wifi
 void conectar_wifi(void)
{

    ESP_ERROR_CHECK(nvs_flash_init());

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(
    WIFI_EVENT,
    ESP_EVENT_ANY_ID,
    wifi_event_handler,
    NULL
));

    ESP_ERROR_CHECK(esp_event_handler_register(
    IP_EVENT,
    IP_EVENT_STA_GOT_IP,
    wifi_event_handler,
    NULL
));
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));

    ESP_ERROR_CHECK(esp_wifi_start());

    printf("WIFI INICIADO COM SUCESSO!\n");

    ESP_ERROR_CHECK(esp_wifi_connect());

    printf("TENTATIVA DE CONEXAO ENVIADA \n");

    printf("ELETTRA CONECTANDO AO WIFI...\n");
}*/
static void publicar_foto(float temperaturas[768])
{
    portENTER_CRITICAL(&foto_mux);

    for (int i = 0; i < 768; i++)
    {
        foto_publicada[i] = temperaturas[i];
    }

    id_foto++;
    foto_disponivel = true;

    portEXIT_CRITICAL(&foto_mux);

    printf("FOTO DISPONIVEL PARA O APPTESTE! ID: %lu\n",
           (unsigned long)id_foto);
}
void app_main(void)
{
    printf("ELETTRA INICIANDO...\n");

   static float foto_termica[768];

     //Iniciar wifi
    nvs_flash_init();
    //tcpip_adapter_init();
    wifi_init();
    wifi_connect_sta(WIFI_SSID, WIFI_PASSWORD, 10000);

    iniciar_servidor_http();
    // Inicializa I2C
    i2c_iniciar();
    printf("I2C INICIADO!\n");

    // Inicializa sensor
    mlx90640_iniciar();
    printf("SENSOR INICIALIZADO!\n");

    // Configura botao de captura
    gpio_config_t config_botao = {
        .pin_bit_mask = (1ULL << BOTAO_FOTO_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
   
    gpio_config(&config_botao);

    printf("BOTAO DE CAPTURA INICIADO!\n");
    printf("ELETTRA FUNCIONANDO!\n");

    // Variaveis do botao
    int estado_foto = 1;
    int leitura_foto_anterior = 1;
    TickType_t tempo_foto = xTaskGetTickCount();

    while (1)
    {
        TickType_t agora = xTaskGetTickCount();

        // LEITURA DO BOTAO DE CAPTURA
        int leitura_foto = gpio_get_level(BOTAO_FOTO_GPIO);

        if (leitura_foto != leitura_foto_anterior)
        {
            leitura_foto_anterior = leitura_foto;
            tempo_foto = agora;
        }

        // DEBOUNCE
        if ((agora - tempo_foto) >= pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS))
        {
            if (leitura_foto != estado_foto)
            {
                estado_foto = leitura_foto;

                // BOTAO PRESSIONADO
                if (estado_foto == 0)
            printf("CAPTURAR_FOTO\n");

mlx90640_capturar();

if (mlx90640_obter_temperaturas(foto_termica))
{
    publicar_foto(foto_termica);

    printf("CAPTURA ARMAZENADA COM SUCESSO!\n");
}
else
{
    printf("ERRO AO ARMAZENAR CAPTURA!\n");
}
            }
        }

        // AQUISICAO TERMICA
        mlx90640_capturar();

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static esp_err_t frame_handler(httpd_req_t *req)
{
    char query[64] = {0};
    char valor_desde[16] = {0};

    uint32_t desde = 0;

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK)
    {
        httpd_query_key_value(
            query, "desde",
            valor_desde, sizeof(valor_desde)
        );

        desde = (uint32_t)strtoul(valor_desde, NULL, 10);
    }

    float temperaturas[768];
    uint32_t id_atual;
    bool disponivel;

    portENTER_CRITICAL(&foto_mux);

    id_atual = id_foto;
    disponivel = foto_disponivel;

    if (disponivel && desde < id_atual)
    {
        for (int i = 0; i < 768; i++)
        {
            temperaturas[i] = foto_publicada[i];
        }
    }

    portEXIT_CRITICAL(&foto_mux);

    char *resposta = malloc(16000);

    if (resposta == NULL)
    {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    int posicao = 0;

    if (!disponivel || desde >= id_atual)
    {
        posicao = snprintf(
            resposta, 16000,
            "{\"nova\":false,\"id\":%lu,\"temperaturas\":[]}",
            (unsigned long)id_atual
        );
    }
    else
    {
        posicao = snprintf(
            resposta, 16000,
            "{\"nova\":true,\"id\":%lu,\"temperaturas\":[",
            (unsigned long)id_atual
        );

        for (int i = 0; i < 768; i++)
        {
            if (isfinite(temperaturas[i]))
            {
                posicao += snprintf(
                    resposta + posicao,
                    16000 - posicao,
                    "%.2f",
                    temperaturas[i]
                );
            }
            else
            {
                posicao += snprintf(
                    resposta + posicao,
                    16000 - posicao,
                    "0.0"
                );
            }

            if (i < 767)
            {
                resposta[posicao++] = ',';
                resposta[posicao] = '\0';
            }
        }

        posicao += snprintf(
            resposta + posicao,
            16000 - posicao,
            "]}"
        );
    }

    httpd_resp_set_type(req, "application/json");

    httpd_resp_send(req, resposta, posicao);

    free(resposta);

    return ESP_OK;
}

// Inicialização do servidor
static httpd_handle_t iniciar_servidor_http(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    httpd_handle_t servidor = NULL;

    if (httpd_start(&servidor, &config) == ESP_OK)
    {
       httpd_uri_t rota_frame = {
    .uri = "/frame",
    .method = HTTP_GET,
    .handler = frame_handler,
    .user_ctx = NULL
};

        httpd_register_uri_handler(servidor, &rota_frame);
        ESP_LOGI(TAG_HTTP, "SERVIDOR HTTP INICIADO!");

        return servidor;
    }

    ESP_LOGE(TAG_HTTP, "ERRO AO INICIAR SERVIDOR HTTP!");

    return NULL;
}
