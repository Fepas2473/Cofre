#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"

// Definição dos pinos UART
#define TXD_PIN 17 // Pino que envia dados
#define RXD_PIN 16 // Pino que recebe dados

void app_main() {

    // Configuração da UART
    uart_config_t uart_config = {

        .baud_rate = 115200, // Velocidade da comunicação

        .data_bits = UART_DATA_8_BITS, // 8 bits de dados

        .parity = UART_PARITY_DISABLE, // Sem paridade

        .stop_bits = UART_STOP_BITS_1, // 1 stop bit

        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE // Desabilita RTS/CTS
    };

    // Aplica configuração na UART2
    uart_param_config(
        UART_NUM_2,
        &uart_config
    );

    // Define os pinos TX e RX
    uart_set_pin(

        UART_NUM_2, // UART utilizado

        TXD_PIN, // TX do ESP32

        RXD_PIN, // RX do ESP32

        UART_PIN_NO_CHANGE, // Ignora RTS

        UART_PIN_NO_CHANGE // Ignora CTS
    );

    // Instala o driver UART
    uart_driver_install(

        UART_NUM_2, // UART utilizada

        2048, // Tamanho do buffer RX

        0, // Sem buffer TX

        0, // Sem fila de eventos

        NULL,

        0
    );

    printf("UART iniciada!\n");

    // Buffer de recepção
    uint8_t rx_buffer[256];

    while (1) {

        // Pacote enviado ao SFM5020
        uint8_t cmd[] = {

            0x40,
            0x02,
            0x00,
            0x00
        };

        // Envia os bytes pela UART
        uart_write_bytes(

            UART_NUM_2,

            (const char*)cmd,

            sizeof(cmd)
        );

        printf("Comando enviado\n");

        // Lê os dados recebidos
        int len = uart_read_bytes(

            UART_NUM_2,

            rx_buffer,

            sizeof(rx_buffer),

            1000 / portTICK_PERIOD_MS // Timeout de 1 segundo
        );

        // Verifica se recebeu algo
        if (len > 0) {

            printf("Recebido %d bytes:\n", len);

            // Mostra os bytes recebidos
            for (int i = 0; i < len; i++) {

                printf("%02X ", rx_buffer[i]);
            }

            printf("\n");
        }
        else {

            printf("Nenhuma resposta\n");
        }

        // Pequena pausa
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}