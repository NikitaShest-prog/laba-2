#ifndef MAP_H
#define MAP_H

#include <stdbool.h>                       // Подключает тип bool для будущих операций с картой.
#include "player.h"                        // Подключает характеристики игрока для приключения.

// Константы генерации и отображения карты приключения.
#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define MIN_OBSTACLE_PERCENT 15
#define MAX_OBSTACLE_PERCENT 30
#define COLLAPSE_INTERVAL 5
#define START_FLOOR 1
#define WALL_CELL '#'
#define FLOOR_CELL '.'
#define TREE_CELL 'T'
#define ROCK_CELL 'R'
#define HERO_CELL '@'
#define UP_STAIRS_CELL 'U'
#define DOWN_STAIRS_CELL 'D'
#define ABYSS_CELL ' '
#define OBSTACLE_TYPES 2
#define BORDER_SIZE 1

// Хранит динамическую карту и её размеры.
typedef struct Map {                       // Объявляет структуру игрового уровня.
    char **cells;                          // Указатель на динамический двумерный массив клеток.
    int width;                             // Ширина карты в клетках.
    int height;                            // Высота карты в клетках.
    int floors_count;                      // Номер или количество пройденных этажей.
} Map;                                      // Позволяет писать Map вместо struct Map.

// Запускает приключение с генерацией и освобождением этажей карты.
void menu_adventure(Player *player, const char item_names[][MAX_NAME_LEN], int day); // Запускает приключение, передаёт каталог предметов и день.

#endif
