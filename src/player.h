#ifndef PLAYER_H
#define PLAYER_H

#include "backpack.h"                     // Подключает тип рюкзака, который будет частью игрока.
#include "utils.h"                         // Подключает именованные константы для размера имени.

// Хранит имя, характеристики, положение и рюкзак фермера.
typedef struct Player {                    // Объявляет структуру персонажа.
    char name[MAX_FARMER_NAME_LEN * MAX_BYTES_PER_CHAR + 1]; // Имя с запасом байтов для UTF-8 и завершающего нуля.
    int hp;                                // Текущее здоровье персонажа.
    int max_hp;                            // Максимальное здоровье персонажа.
    int stamina;                           // Текущая выносливость персонажа.
    int max_stamina;                       // Максимальная выносливость персонажа.
    int gold;                              // Количество золота персонажа.
    int x;                                 // Координата персонажа по горизонтали на карте.
    int y;                                 // Координата персонажа по вертикали на карте.
    Backpack backpack;                     // Рюкзак персонажа со слотами, весом и состоянием загрузки.
} Player;                                   // Позволяет писать Player вместо struct Player.

// Функции игрового времени, пока работающие с отдельными значениями дня и часа.
void work_through(int *current_day, int *current_hour, int hours);
void current_time(int day, int hour);
void menu_work_through(int *current_day, int *current_hour);

#endif
