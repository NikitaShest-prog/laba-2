#ifndef BACKPACK_H
#define BACKPACK_H

#include "utils.h"

// Задаёт исходную грузоподъёмность рюкзака в условных единицах веса.
#define START_BACKPACK_CAPACITY 20.0
#define LIGHT_LOAD_PERCENT 50 // Порог состояния «налегке» в процентах от вместимости.
#define POUCH_COST 50 // Стоимость одного подсумка в золотых монетах.
#define POUCH_CAPACITY_BONUS 10.0 // Прибавка к грузоподъёмности за один подсумок.
#define NORMAL_STEP_STAMINA_COST 1 // Расход выносливости за обычный успешный шаг.
#define OVERLOADED_STEP_STAMINA_COST 3 // Расход выносливости за успешный шаг при перегрузе.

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

// Инициализирует рюкзак начальными слотами и пересчитывает его вес.
void backpack_init(Backpack *backpack, const int initial_slots[INVENTORY_SIZE]); // Настраивает новое состояние рюкзака.

// Пересчитывает общий вес и состояние загрузки рюкзака.
void backpack_recalculate(Backpack *backpack); // Обновляет производные данные после изменения слотов.
int backpack_step_cost(const Backpack *backpack); // Возвращает расход выносливости для одного шага.
int backpack_add_item(Backpack *backpack, int item_id); // Кладёт предмет в первый свободный слот и обновляет вес.

// Операции со слотами рюкзака и отображение предметов.
void show_inventory(const Backpack *backpack, const char item_names[][MAX_NAME_LEN]); // Показывает слоты и сведения о весе.
void menu_put_item(Backpack *backpack); // Запрашивает слот и ID предмета для размещения.
void menu_remove_item(Backpack *backpack); // Удаляет предмет из выбранного слота.
void menu_buy_pouch(Backpack *backpack, int *gold); // Покупает подсумок и увеличивает грузоподъёмность.
void menu_find_neighbors(const Backpack *backpack); // Ищет соседние слоты с предметами.
void menu_search_item(const Backpack *backpack, const char item_names[][MAX_NAME_LEN]); // Ищет предмет по названию.

// Запись состояния инвентаря в дневник и показ доски объявлений.
void menu_write_diary(const char farmer_name[], int day, int hour,
                      // Продолжает объявление функции параметрами рюкзака и каталога предметов.
                      const Backpack *backpack, const char item_names[][MAX_NAME_LEN]); // Записывает состояние рюкзака в дневник.
void menu_bulletin_board(const Backpack *backpack, const char item_names[][MAX_NAME_LEN], int current_day); // Показывает заказы и статусы предметов.

#endif
