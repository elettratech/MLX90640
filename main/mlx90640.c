#include "mlx90640.h"
#include "config.h"

#include "MLX90640_API.h"
#include "MLX90640_I2C_Driver.h"

#include <stdio.h>
#include <stdint.h>
#include <math.h>


static uint16_t eeData[832];
static paramsMLX90640 mlx_params;

static int mlx_pronto = 0;

static float temperaturas[768];

static bool captura_valida = false;

void mlx90640_iniciar()
{
    printf("INICIANDO MLX90640...\n");

    MLX90640_I2CInit();

    printf("LENDO EEPROM...\n");

    int resultado = MLX90640_DumpEE(
        MLX90640_ADDR,
        eeData
    );

    if (resultado != MLX90640_NO_ERROR)
    {
        printf("ERRO AO LER EEPROM: %d\n", resultado);
        return;
    }

    printf("EEPROM OK!\n");

    resultado = MLX90640_ExtractParameters(
        eeData,
        &mlx_params
    );

    if (resultado != MLX90640_NO_ERROR)
    {
        printf("ERRO NA CALIBRACAO: %d\n", resultado);
        return;
    }

    printf("CALIBRACAO OK!\n");
    printf("MLX90640 PRONTO!\n");

    mlx_pronto = 1;
}

void mlx90640_capturar()
{
    if (!mlx_pronto)
    {
        printf("MLX90640 NAO ESTA PRONTO!\n");
        return;
    }

    static uint16_t frameData[834];
    captura_valida = false;

    printf("\n");
    printf("====================================\n");
    printf("CAPTURANDO FRAME TERMICO...\n");
    printf("====================================\n");

    for (int i = 0; i < 768; i++)
    {
        temperaturas[i] = NAN;
    }

    int resultado = MLX90640_GetFrameData(
        MLX90640_ADDR,
        frameData
    );

    if (resultado < 0)
    {
        printf("ERRO AO CAPTURAR FRAME: %d\n", resultado);
        return;
    }

    int subpage = MLX90640_GetSubPageNumber(frameData);

    printf("SUBPAGE=%d\n", subpage);

    float temperatura_ambiente =
        MLX90640_GetTa(
            frameData,
            &mlx_params
        );

    float temperatura_reflexao =
        temperatura_ambiente - 8.0f;

    MLX90640_CalculateTo(
        frameData,
        &mlx_params,
        0.95f,
        temperatura_reflexao,
        temperaturas
    );

    captura_valida = true;
    
    float menor = 1000.0f;
    float maior = -1000.0f;

    for (int i = 0; i < 768; i++)
    {
        if (isfinite(temperaturas[i]))
        {
            if (temperaturas[i] < menor)
            {
                menor = temperaturas[i];
            }

            if (temperaturas[i] > maior)
            {
                maior = temperaturas[i];
            }
        }
    }

    printf(
        "TEMPERATURA AMBIENTE: %.2f C\n",
        temperatura_ambiente
    );

    printf(
        "TEMPERATURA MINIMA: %.2f C\n",
        menor
    );

    printf(
        "TEMPERATURA MAXIMA: %.2f C\n",
        maior
    );

    printf("FRAME_INICIO\n");

    for (int linha = 0; linha < 24; linha++)
    {
        for (int coluna = 0; coluna < 32; coluna++)
        {
            int indice = linha * 32 + coluna;

            if (isfinite(temperaturas[indice]))
            {
                printf(
                    "%.2f",
                    temperaturas[indice]
                );
            }
            else
            {
                printf("nan");
            }

            if (coluna < 31)
            {
                printf(",");
            }
        }

        printf("\n");
    }

    printf("FRAME_FIM\n");

    printf("IMAGEM TERMICA PRONTA!\n");
    printf("====================================\n");
}

bool mlx90640_obter_temperaturas(float destino[768])
{
    if (!captura_valida)
    {
        return false;
    }

    for (int i = 0; i < 768; i++)
    {
        destino[i] = temperaturas[i];
    }

    return true;
}
