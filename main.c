#include <stdio.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"   

#define UART_SENSOR UART_NUM_2
#define LED_OK   2
#define LED_FAIL 4
#define TXD_PIN 17
#define RXD_PIN 16

static void send_packet(uint8_t cmd, uint32_t param)
{
    uint8_t pkt[13];

    pkt[0] = 0x40;
    pkt[1] = cmd;

    pkt[2] = param & 0xFF;
    pkt[3] = (param >> 8) & 0xFF;
    pkt[4] = (param >> 16) & 0xFF;
    pkt[5] = (param >> 24) & 0xFF;

    pkt[6] = 0;
    pkt[7] = 0;
    pkt[8] = 0;
    pkt[9] = 0;
    pkt[10] = 0;

    uint16_t checksum = 0;

    for(int i = 0; i < 11; i++)
        checksum += pkt[i];

    pkt[11] = checksum & 0xFF;
    pkt[12] = 0x0A;

    printf("\nTX: ");

    for(int i = 0; i < 13; i++)
        printf("%02X ", pkt[i]);

    printf("\n");

    uart_write_bytes(UART_SENSOR, (char *)pkt, 13);
}

static void monitor_uart(uint32_t tempo_ms)
{
    uint8_t rx[256];

    TickType_t start = xTaskGetTickCount();

    while((xTaskGetTickCount() - start) < pdMS_TO_TICKS(tempo_ms))
    {
        int len = uart_read_bytes(
            UART_SENSOR,
            rx,
            sizeof(rx),
            pdMS_TO_TICKS(100)
        );

        if(len > 0)
        {
            printf("\nRX (%d): ", len);

            for(int i = 0; i < len; i++)
                printf("%02X ", rx[i]);

            printf("\n");

            if(len >= 13)
            {
                printf("CMD  = 0x%02X\n", rx[1]);
                printf("FLAG = 0x%02X\n", rx[10]);

                switch(rx[10])
                {
                    case 0x61:
                        printf("STATUS: SUCESSO\n");
                        break;

                    case 0x62:
                        printf("STATUS: DIGITAL DETECTADA\n");
                        break;

                    case 0x69:
                        printf("STATUS: NAO ENCONTRADA\n");
                        break;

                    case 0x6C:
                        printf("STATUS: CADASTRO CONCLUIDO\n");
                        break;

                    case 0x80:
                        printf("STATUS: AGUARDANDO DEDO\n");
                        break;

                    default:
                        printf("STATUS: DESCONHECIDO\n");
                        break;
                }

                printf("------------------------\n");
            }
        }
    }
}

void app_main(void)
{
    // 🔥 FIX: GPIO dentro da função
    gpio_set_direction(LED_OK, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED_FAIL, GPIO_MODE_OUTPUT);

    gpio_set_level(LED_OK, 0);
    gpio_set_level(LED_FAIL, 0);

    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    uart_driver_install(UART_SENSOR, 4096, 4096, 0, NULL, 0);
    uart_param_config(UART_SENSOR, &uart_config);

    uart_set_pin(
        UART_SENSOR,
        TXD_PIN,
        RXD_PIN,
        UART_PIN_NO_CHANGE,
        UART_PIN_NO_CHANGE
    );

    printf("\n=========================\n");
    printf("SFM5020 TESTE COMPLETO\n");
    printf("=========================\n");

    vTaskDelay(pdMS_TO_TICKS(2000));

    // APAGAR TUDO
    printf("\n[1] APAGAR TUDO\n");
    send_packet(0x17, 0);
    monitor_uart(5000);

    // CADASTRAR
    printf("\n[2] CADASTRAR ID 1\n");
    printf("COLOQUE O DEDO NO SENSOR\n");

    send_packet(0x05, 1);
    monitor_uart(20000);

    vTaskDelay(pdMS_TO_TICKS(5000));

    // LISTAR IDS
    printf("\n[3] LISTAR IDS\n");
    send_packet(0x18, 0);
    monitor_uart(10000);

    vTaskDelay(pdMS_TO_TICKS(2000));

    // CHECK ID 1
    printf("\n[4] CHECK ID 1\n");
    send_packet(0x19, 1);
    monitor_uart(10000);

    vTaskDelay(pdMS_TO_TICKS(2000));

    // IDENTIFICAR
    printf("\n[5] IDENTIFICAR\n");
    printf("COLOQUE O DEDO CADASTRADO\n");

    send_packet(0x11, 0);
    monitor_uart(10000);

    printf("\n=========================\n");
    printf("FIM DO TESTE\n");
    printf("=========================\n");

    // 🔥 SEU WHILE CONTINUA IGUAL
    while (1)
    {
        printf("\nCOLOQUE O DEDO...\n");

        send_packet(0x11, 0);

        uint8_t rx[256];

        int len = uart_read_bytes(
            UART_SENSOR,
            rx,
            sizeof(rx),
            pdMS_TO_TICKS(2000)
        );

        if (len > 0)
        {
            uint8_t status = rx[10];

            if (status == 0x61)
            {
                printf("✔ DIGITAL RECONHECIDA\n");

                gpio_set_level(LED_OK, 1);
                gpio_set_level(LED_FAIL, 0);

                vTaskDelay(pdMS_TO_TICKS(1000));

                gpio_set_level(LED_OK, 0);
            }
            else if (status == 0x69)
            {
                printf("❌ DIGITAL RECUSADA\n");

                gpio_set_level(LED_FAIL, 1);
                gpio_set_level(LED_OK, 0);

                vTaskDelay(pdMS_TO_TICKS(1000));

                gpio_set_level(LED_FAIL, 0);
            }
            else
            {
                printf("⚠ STATUS DESCONHECIDO\n");
            }
        }
        else
        {
            printf("Aguardando leitura...\n");
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
