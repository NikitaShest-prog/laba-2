#ifndef BACKPACK_H
#define BACKPACK_H

#include "utils.h"

// Описывает три возможных состояния загрузки рюкзака.
typedef enum LoadState {                  // Объявляет перечисление для состояния веса.
    LOAD_LIGHT = 0,                        // Рюкзак загружен легко.
    LOAD_NORMAL,                           // Вес находится в пределах нормы.
    LOAD_OVERLOADED                        // Вес выше грузоподъёмности.
} LoadState;                               // Даёт типу перечисления короткое имя LoadState.

// Хранит предметы и данные о суммарном весе рюкзака.
typedef struct Backpack {                  // Объявляет составной тип рюкзака.
    int slots[INVENTORY_SIZE];             // ID предмета в каждом слоте; 0 означает пустой слот.
    double current_weight;                 // Текущий суммарный вес всех предметов.
    double max_capacity;                   // Максимальный вес без перегрузки.
    LoadState load_state;                  // Текущее состояние веса из перечисления LoadState.
} Backpack;                                // Позволяет писать Backpack вместо struct Backpack.

// Операции со слотами рюкзака и отображение предметов.
void show_inventory(const int inventory[], const char item_names[][MAX_NAME_LEN]);
void menu_put_item(int inventory[]);
void menu_remove_item(int inventory[]);
void menu_find_neighbors(const int inventory[]);
void menu_search_item(const int inventory[], const char item_names[][MAX_NAME_LEN]);

// Запись состояния инвентаря в дневник и показ доски объявлений.
void menu_write_diary(const char farmer_name[], int day, int hour,
                      const int inventory[], const char item_names[][MAX_NAME_LEN]);
void menu_bulletin_board(const int inventory[], const char item_names[][MAX_NAME_LEN], int current_day);

#endif
