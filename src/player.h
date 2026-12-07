#ifndef PLAYER_H
#define PLAYER_H

#include "backpack.h"                     // Подключает тип рюкзака, который будет частью игрока.
#include "utils.h"                         // Подключает именованные константы для размера имени.

#define STARTING_GOLD 100                   // Даёт фермеру стартовое золото для покупки первого подсумка.
#define STARTING_HP 100                     // Задаёт начальное и максимальное здоровье фермера.
#define STARTING_STAMINA 50                 // Задаёт начальную и максимальную выносливость фермера.
#define STARTING_ATTACK 5                   // Задаёт базовую силу удара и добычи фермера.
#define STARTING_DEFENSE 2                  // Задаёт базовую защиту фермера.
#define DATE_TIME_BUFFER_SIZE 64             // Выделяет достаточно байтов для даты, времени и запасной русской надписи.

// Хранит имя, характеристики, положение и рюкзак фермера.
typedef struct Player {                    // Объявляет структуру персонажа.
    char name[MAX_FARMER_NAME_LEN * MAX_BYTES_PER_CHAR + 1]; // Имя с запасом байтов для UTF-8 и завершающего нуля.
    int hp;                                // Текущее здоровье персонажа.
    int max_hp;                            // Максимальное здоровье персонажа.
    int stamina;                           // Текущая выносливость персонажа.
    int max_stamina;                       // Максимальная выносливость персонажа.
    int attack;                            // Базовая сила удара и добычи персонажа.
    int defense;                           // Защита персонажа от ударов противников.
    int gold;                              // Количество золота персонажа.
    int x;                                 // Координата персонажа по горизонтали на карте.
    int y;                                 // Координата персонажа по вертикали на карте.
    Backpack backpack;                     // Рюкзак персонажа со слотами, весом и состоянием загрузки.
} Player;                                   // Позволяет писать Player вместо struct Player.

// Функции игрового времени, пока работающие с отдельными значениями дня и часа.
void work_through(int *current_day, int *current_hour, int hours);
void current_time(int day, int hour);

// Функции создания, отображения и освобождения динамического персонажа.
Player *player_create(void); // Выделяет память и заполняет начальные данные персонажа.
void player_free(Player **player); // Освобождает память персонажа и обнуляет указатель.
void player_show_card(const Player *player, int day, int hour, const char item_names[][MAX_NAME_LEN]); // Показывает карточку персонажа и рюкзак.
void menu_sleep(Player *player, int *current_day, int *current_hour); // Переводит время на утро и восстанавливает игрока.

#endif
