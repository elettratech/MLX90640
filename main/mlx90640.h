#include <stdbool.h>

#ifndef MLX90640_H
#define MLX90640_H


void mlx90640_iniciar(void);
void mlx90640_capturar(void);

bool mlx90640_obter_temperaturas(float temperaturas[768]);

#endif
