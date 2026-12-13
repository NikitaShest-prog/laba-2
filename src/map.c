#include "map.h" // Подключает структуру Map, константы карты и функцию приключения.

#include <ctype.h> // Подключает преобразование команды в верхний регистр.
#include <stdbool.h> // Подключает логический тип и значения true/false.
#include <stdio.h> // Подключает вывод карты и сообщений.
#include <stdlib.h> // Подключает динамическую память и генератор случайных чисел.
#include <string.h> // Подключает копирование текста последнего события.
#include <time.h> // Подключает типы времени, используемые другими модулями игры.

#include "backpack.h" // Подключает расчёт расхода выносливости с учётом перегруза.
#include "entity.h" // Подключает динамический массив сущностей этажа.
#include "utils.h" // Подключает проверку ввода и процентную константу.

// Возвращает случайное целое число в указанном диапазоне включительно.
static int random_between(int min, int max) { // Ограничивает случайное значение диапазоном карты.
    return min + rand() % (max - min + 1); // Сдвигает остаток от деления к нижней границе.
} // Завершает выбор случайного числа.

// Освобождает строки, массив строк и структуру карты.
static void free_map(Map *map, int allocated_rows) { // Принимает число строк, которые успели выделиться.
    if (map == NULL) return; // Завершает работу, если карта не была создана.
    if (map->cells != NULL) { // Проверяет, выделялся ли массив строк карты.
        for (int y = 0; y < allocated_rows; y++) free(map->cells[y]); // Освобождает каждую выделенную строку.
        free(map->cells); // Освобождает массив указателей на строки.
    } // Завершает освобождение динамического массива клеток.
    void *address = (void *)map; // Сохраняет адрес структуры для отладочного сообщения.
    free(map); // Освобождает саму структуру карты.
    printf("Память структуры по адресу %p освобождена\n", address); // Печатает требуемое сообщение с адресом.
} // Завершает полное освобождение карты.

// Создаёт структуру карты и динамически выделяет для неё строки клеток.
static Map *create_map(int width, int height, int floor_number) { // Возвращает указатель на новую карту.
    if (width < MIN_MAP_SIZE || width > MAX_MAP_SIZE || height < MIN_MAP_SIZE || height > MAX_MAP_SIZE) return NULL; // Отклоняет неподдерживаемые размеры.
    Map *map = malloc(sizeof(*map)); // Выделяет память непосредственно под структуру Map.
    if (map == NULL) return NULL; // Возвращает ошибку, если структура не выделилась.
    map->cells = NULL; // Инициализирует указатель клеток до их выделения.
    map->width = width; // Сохраняет ширину карты.
    map->height = height; // Сохраняет высоту карты.
    map->floors_count = floor_number; // Сохраняет номер создаваемого этажа.
    map->cells = calloc((size_t)height, sizeof(*map->cells)); // Выделяет и обнуляет массив указателей на строки.
    if (map->cells == NULL) { // Проверяет результат выделения массива строк.
        free_map(map, 0); // Освобождает структуру, если массив строк создать не удалось.
        return NULL; // Сообщает вызывающей функции об ошибке.
    } // Завершает обработку ошибки массива строк.
    for (int y = 0; y < height; y++) { // Выделяет память под каждую строку клеток.
        map->cells[y] = malloc((size_t)width * sizeof(*map->cells[y])); // Создаёт строку заданной ширины.
        if (map->cells[y] == NULL) { // Проверяет, выделилась ли текущая строка.
            free_map(map, y); // Освобождает предыдущие строки и структуру карты.
            return NULL; // Сообщает вызывающей функции об ошибке.
        } // Завершает обработку ошибки выделения строки.
    } // Завершает выделение всех строк.
    return map; // Передаёт вызывающей функции готовую структуру карты.
} // Завершает создание динамической карты.

// Заполняет этаж стенами, проходом, препятствиями и лестницами.
static void generate_tower(Map *map, int hero_x, int hero_y) { // Меняет клетки существующей карты.
    int obstacle_percent = random_between(MIN_OBSTACLE_PERCENT, MAX_OBSTACLE_PERCENT); // Выбирает долю препятствий для этажа.
    int stairs_x; // Хранит горизонтальную координату верхней лестницы.
    int stairs_y; // Хранит вертикальную координату верхней лестницы.
    do { // Повторяет выбор, пока лестница не окажется подальше от старта.
        stairs_x = random_between(BORDER_SIZE, map->width - BORDER_SIZE - 1); // Выбирает столбец внутри стен.
        stairs_y = random_between(BORDER_SIZE, map->height - BORDER_SIZE - 1); // Выбирает строку внутри стен.
    } while (stairs_x == hero_x && stairs_y == hero_y); // Не ставит лестницы обеих сторон в одну клетку.
    int left = hero_x < stairs_x ? hero_x : stairs_x; // Находит левую границу прохода.
    int right = hero_x > stairs_x ? hero_x : stairs_x; // Находит правую границу прохода.
    int top = hero_y < stairs_y ? hero_y : stairs_y; // Находит верхнюю границу прохода.
    int bottom = hero_y > stairs_y ? hero_y : stairs_y; // Находит нижнюю границу прохода.
    for (int y = 0; y < map->height; y++) { // Перебирает строки карты.
        for (int x = 0; x < map->width; x++) { // Перебирает клетки текущей строки.
            bool border = x == 0 || y == 0 || x == map->width - 1 || y == map->height - 1; // Проверяет, лежит ли клетка на границе.
            bool path = (y == hero_y && x >= left && x <= right) || (x == stairs_x && y >= top && y <= bottom); // Оставляет гарантированный проход.
            if (border) { // Обрабатывает внешнюю стену.
                map->cells[y][x] = WALL_CELL; // Записывает непроходимую стену.
            } else if (!path && random_between(1, PERCENT_SCALE) <= obstacle_percent) { // Случайно размещает препятствия за пределами прохода.
                map->cells[y][x] = random_between(1, OBSTACLE_TYPES) == 1 ? TREE_CELL : ROCK_CELL; // Выбирает дерево или камень.
            } else { // Обрабатывает обычную клетку прохода.
                map->cells[y][x] = FLOOR_CELL; // Записывает свободный пол.
            } // Завершает заполнение текущей клетки.
        } // Завершает заполнение текущей строки.
    } // Завершает заполнение карты.
    map->cells[hero_y][hero_x] = DOWN_STAIRS_CELL; // Ставит лестницу домой под начальной позицией героя.
    map->cells[stairs_y][stairs_x] = UP_STAIRS_CELL; // Ставит лестницу на следующий этаж.
} // Завершает генерацию этажа.

// Показывает карту, рисуя героя поверх клетки под ним.
static void show_map(const Map *map, int hero_x, int hero_y) { // Не меняет карту во время отображения.
    for (int y = 0; y < map->height; y++) { // Перебирает строки от верха к низу.
        for (int x = 0; x < map->width; x++) { // Перебирает клетки слева направо.
            putchar(x == hero_x && y == hero_y ? HERO_CELL : map->cells[y][x]); // Выводит героя или символ клетки.
        } // Завершает вывод одной строки.
        putchar('\n'); // Переходит на следующую строку терминала.
    } // Завершает показ всех строк карты.
} // Завершает отображение карты.

// Читает одну команду приключения и проверяет, что введён ровно один символ.
static int adventure_command(void) { // Возвращает W, A, S, D, Q или EOF.
    while (true) { // Повторяет запрос до допустимой команды.
        printf("W — вверх, A — влево, S — вниз, D — вправо, Q — домой: "); // Показывает доступные команды.
        int command = getchar(); // Читает первый введённый символ.
        if (command == EOF) return EOF; // Передаёт конец ввода вызывающему коду.
        bool clean = command == '\n' ? false : clear_input_line(); // Удаляет остаток строки и проверяет лишние символы.
        command = toupper((unsigned char)command); // Принимает команду и в верхнем, и в нижнем регистре.
        if (clean && (command == 'W' || command == 'A' || command == 'S' || command == 'D' || command == 'Q')) return command; // Возвращает одну корректную команду.
        printf("Введите одну английскую букву W, A, S, D или Q.\n"); // Просит повторить некорректный ввод.
    } // Завершает цикл проверки команды.
} // Завершает чтение команды приключения.

// Передвигает героя, только если целевая клетка карты доступна.
static bool move_hero(const Map *map, int *hero_x, int *hero_y, int command) { // Меняет координаты после допустимого шага.
    int new_x = *hero_x; // Начинает расчёт с текущей координаты X.
    int new_y = *hero_y; // Начинает расчёт с текущей координаты Y.
    switch (command) { // Определяет направление перемещения.
        case 'W': new_y--; break; // Двигает героя вверх.
        case 'A': new_x--; break; // Двигает героя влево.
        case 'S': new_y++; break; // Двигает героя вниз.
        case 'D': new_x++; break; // Двигает героя вправо.
        default: return false; // Отклоняет неизвестную команду движения.
    } // Завершает выбор направления.
    if (new_x < 0 || new_x >= map->width || new_y < 0 || new_y >= map->height) return false; // Не допускает выход за границы карты.
    char cell = map->cells[new_y][new_x]; // Читает тип целевой клетки.
    if (cell != FLOOR_CELL && cell != UP_STAIRS_CELL && cell != DOWN_STAIRS_CELL) return false; // Запрещает проход через препятствия.
    *hero_x = new_x; // Сохраняет новую координату X.
    *hero_y = new_y; // Сохраняет новую координату Y.
    return true; // Сообщает об успешном перемещении.
} // Завершает проверку и изменение координат.

// Обрушивает внешний слой этажа и сообщает, исчезла ли лестница вверх.
static bool collapse_layer(Map *map, int layer) { // Меняет клетки внешнего кольца карты.
    int right = map->width - 1 - layer; // Вычисляет правую границу текущего слоя.
    int bottom = map->height - 1 - layer; // Вычисляет нижнюю границу текущего слоя.
    bool upstairs_lost = false; // Запоминает, была ли лестница наверх на обрушенном слое.
    for (int y = layer; y <= bottom; y++) { // Перебирает строки текущего слоя.
        for (int x = layer; x <= right; x++) { // Перебирает столбцы текущего слоя.
            if (x == layer || x == right || y == layer || y == bottom) { // Выбирает клетки периметра слоя.
                if (map->cells[y][x] == UP_STAIRS_CELL) upstairs_lost = true; // Запоминает исчезновение лестницы наверх.
                map->cells[y][x] = ABYSS_CELL; // Превращает клетку периметра в бездну.
            } // Завершает обработку клетки периметра.
        } // Завершает перебор столбцов слоя.
    } // Завершает перебор строк слоя.
    return upstairs_lost; // Передаёт результат обрушения вызывающему коду.
} // Завершает обрушение слоя.

// Хранит результат обработки одного игрового такта.
typedef enum TurnResult { // Перечисляет возможные итоги фазы Update.
    TURN_CONTINUE, // Такт завершён, игра остаётся на этом этаже.
    TURN_ENTITY, // Игрок выбрал клетку с сущностью, ожидающей взаимодействия.
    TURN_END, // Игрок завершил поход или покинул уровень.
    TURN_NEXT_FLOOR, // Игрок достиг лестницы на следующий этаж.
    TURN_EXHAUSTED // Выносливость игрока закончилась.
} TurnResult; // Даёт типу результата имя TurnResult.

// Рассчитывает клетку назначения для команды движения.
static bool input_target(int x, int y, int command, int *target_x, int *target_y) { // Преобразует команду в координаты без изменения игрока.
    *target_x = x; // Начинает расчёт с текущей координаты X.
    *target_y = y; // Начинает расчёт с текущей координаты Y.
    switch (command) { // Выбирает смещение по символу команды.
        case 'W': (*target_y)--; return true; // Рассчитывает клетку сверху.
        case 'A': (*target_x)--; return true; // Рассчитывает клетку слева.
        case 'S': (*target_y)++; return true; // Рассчитывает клетку снизу.
        case 'D': (*target_x)++; return true; // Рассчитывает клетку справа.
        default: return false; // Отклоняет команды, не являющиеся движением.
    } // Завершает расчёт координат назначения.
} // Завершает перевод команды в координаты.

// Ищет живую сущность в указанной клетке динамического массива.
static int entity_index_at(const Entity entities[], int entity_count, int x, int y) { // Возвращает индекс сущности или -1.
    for (int index = 0; index < entity_count; index++) { // Перебирает все сущности этажа.
        if (entities[index].is_alive && entities[index].x == x && entities[index].y == y) return index; // Возвращает индекс активной сущности на координатах.
    } // Завершает поиск по массиву.
    return -1; // Сообщает, что целевая клетка свободна от сущностей.
} // Завершает поиск сущности по координатам.

// Обрабатывает удар по дереву или камню и выдаёт добычу при разрушении.
static TurnResult mine_resource(Map *map, Player *player, Entity *entity, const char item_names[][MAX_NAME_LEN], char last_event[], size_t event_size, int *resources_gathered) { // Выполняет одну попытку добычи ресурса.
    if (player->stamina > ENTITY_ACTION_STAMINA_COST) player->stamina -= ENTITY_ACTION_STAMINA_COST; // Списывает стоимость действия при наличии запаса.
    else player->stamina = 0; // Обнуляет запас, если выносливости не хватает на действие.
    int remaining_hp = entity_take_damage(entity, player->attack); // Наносит ресурсу урон, равный атаке игрока.
    if (player->attack > player->stats.max_damage_dealt) player->stats.max_damage_dealt = player->attack; // Обновляет рекорд урона игрока по ресурсу.
    snprintf(last_event, event_size, "Удар по объекту: урон %d, осталось прочности %d.", player->attack, remaining_hp); // Запоминает результат удара для HUD.
    printf("Вы ударили %s: урон %d, прочность %d/%d.\n", entity_type_name(entity->type), player->attack, remaining_hp, entity->max_hp); // Показывает результат добывающего удара.
    if (!entity->is_alive) { // Проверяет, разрушен ли ресурс.
        map->cells[entity->y][entity->x] = FLOOR_CELL; // Превращает клетку уничтоженного ресурса в свободный пол.
        if (backpack_add_item(&player->backpack, entity->drop_item_id)) { // Кладёт добычу в первый свободный слот.
            printf("Вы добыли: %s!\n", item_names[entity->drop_item_id]); // Показывает название полученного предмета из каталога.
            snprintf(last_event, event_size, "Ресурс добыт: в рюкзак добавлено «%s».", item_names[entity->drop_item_id]); // Записывает добычу в событие.
            (*resources_gathered)++; // Учитывает добытый ресурс для отчёта похода.
            if (entity->type == ENT_TREE) player->stats.trees_gathered++; // Учитывает успешно добытое дерево в статистике персонажа.
            if (entity->type == ENT_ROCK) player->stats.rocks_gathered++; // Учитывает успешно добытый камень в статистике персонажа.
        } else { // Обрабатывает полностью занятый рюкзак.
            printf("Рюкзак полон! Ресурс уничтожен, но предмет не помещён.\n"); // Сообщает, что предмет пропал из-за нехватки места.
            snprintf(last_event, event_size, "Ресурс разрушен, но рюкзак полон."); // Отмечает потерянную добычу в HUD.
        } // Завершает выдачу добычи.
    } // Завершает обработку разрушенного ресурса.
    if (player->stamina == 0) { // Проверяет, не обессилел ли игрок после действия.
        printf("Выносливость закончилась: спасатели эвакуируют фермера домой.\n"); // Сообщает о срочной эвакуации.
        return TURN_EXHAUSTED; // Прерывает поход для освобождения карты и массива сущностей.
    } // Завершает проверку выносливости.
    return TURN_ENTITY; // Оставляет игрока на прежней клетке и завершает этот такт.
} // Завершает добычу ресурса.

// Использует одноразовый целебный объект и перемещает игрока на его клетку.
static TurnResult use_healing_entity(Map *map, Player *player, Entity *entity, char last_event[], size_t event_size) { // Возвращает результат взаимодействия с лечением.
    player->stamina -= ENTITY_ACTION_STAMINA_COST; // Списывает выносливость за взаимодействие с объектом.
    if (player->stamina < 0) player->stamina = 0; // Не позволяет выносливости стать отрицательной.
    int old_hp = player->hp; // Запоминает здоровье до восстановления.
    int old_stamina = player->stamina; // Запоминает выносливость после оплаты действия.
    player->hp += entity->heal_hp; // Восстанавливает здоровье из запаса объекта.
    if (player->hp > player->max_hp) player->hp = player->max_hp; // Ограничивает здоровье максимумом игрока.
    player->stamina += entity->heal_stamina; // Восстанавливает выносливость из запаса объекта.
    if (player->stamina > player->max_stamina) player->stamina = player->max_stamina; // Ограничивает выносливость максимумом игрока.
    player->x = entity->x; // Перемещает игрока на клетку целебного объекта.
    player->y = entity->y; // Перемещает игрока на клетку целебного объекта.
    map->cells[entity->y][entity->x] = FLOOR_CELL; // Убирает символ использованного объекта с карты.
    entity->is_alive = 0; // Помечает целебный объект использованным.
    player->stats.healing_items_used++; // Учитывает собранный целебный объект в статистике персонажа.
    printf("Целебный объект восстановил %d HP и %d выносливости.\n", player->hp - old_hp, player->stamina - old_stamina); // Показывает фактически восстановленные значения.
    snprintf(last_event, event_size, "Лечение: +%d HP, +%d выносливости.", player->hp - old_hp, player->stamina - old_stamina); // Запоминает восстановленные значения для HUD.
    if (player->stamina == 0) { // Проверяет, осталось ли у игрока хоть немного сил.
        printf("Выносливость закончилась: спасатели эвакуируют фермера домой.\n"); // Сообщает об экстренной эвакуации.
        return TURN_EXHAUSTED; // Завершает поход при полном истощении после лечения.
    } // Завершает проверку истощения.
    return TURN_ENTITY; // Завершает текущий такт после взаимодействия.
} // Завершает использование целебного объекта.

// Выполняет фазу Input: считывает и возвращает команду игрока.
static int input_phase(void) { // Отделяет чтение команды от изменения игрового состояния.
    return adventure_command(); // Возвращает проверенную команду W/A/S/D/Q или EOF.
} // Завершает фазу Input.

// Выполняет фазу Render: выводит HUD, карту и число активных объектов.
static void render_phase(const Map *map, const Player *player, const Entity entities[], int entity_count, const char last_event[]) { // Только отображает состояние этажа.
    int active_entities = 0; // Начинает подсчёт объектов, которые ещё присутствуют на карте.
    for (int index = 0; index < entity_count; index++) { // Перебирает все элементы массива сущностей.
        if (entities[index].is_alive) active_entities++; // Считает только активные сущности.
    } // Завершает подсчёт объектов.
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Объектов: %d\n", player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold, map->floors_count, active_entities); // Рисует строку состояния.
    printf("Последнее событие: %s\n", last_event); // Показывает результат последнего действия игрока.
    show_map(map, player->x, player->y); // Отрисовывает карту с игроком.
} // Завершает фазу Render.

// Выполняет фазу Update: проверяет команду и меняет состояние игрового мира.
static TurnResult update_phase(Map *map, Player *player, Entity entities[], int entity_count, const char item_names[][MAX_NAME_LEN], int command, int *steps, int *layer, bool *emergency_exit, char last_event[], size_t event_size, int *resources_gathered, int *monsters_defeated) { // Обновляет этаж после ввода.
    if (command == EOF) return TURN_END; // Завершает поход при завершении ввода.
    if (command == 'Q') { // Обрабатывает запрос вернуться домой.
        if (*emergency_exit || map->cells[player->y][player->x] == DOWN_STAIRS_CELL) return TURN_END; // Разрешает выход на лестнице D или после её обрушения.
        printf("Чтобы вернуться домой, встаньте на лестницу D.\n"); // Объясняет условие штатного выхода.
        return TURN_CONTINUE; // Оставляет игрока на текущем этаже.
    } // Завершает проверку команды выхода.
    int target_x; // Хранит рассчитанную координату X целевой клетки.
    int target_y; // Хранит рассчитанную координату Y целевой клетки.
    if (!input_target(player->x, player->y, command, &target_x, &target_y)) return TURN_CONTINUE; // Пропускает неизвестную команду движения.
    if (target_x < 0 || target_x >= map->width || target_y < 0 || target_y >= map->height) { // Проверяет, не выходит ли цель за карту.
        printf("Туда пройти нельзя!\n"); // Сообщает о границе карты.
        return TURN_CONTINUE; // Не меняет положение игрока.
    } // Завершает проверку границ.
    int target_entity = entity_index_at(entities, entity_count, target_x, target_y); // Ищет сущность в целевой клетке.
    if (target_entity >= 0) { // Проверяет, занята ли клетка активным объектом.
        Entity *entity = &entities[target_entity]; // Получает изменяемый указатель на найденную сущность.
        if (entity->type == ENT_TREE || entity->type == ENT_ROCK) return mine_resource(map, player, entity, item_names, last_event, event_size, resources_gathered); // Начинает добычу дерева или камня вместо шага.
        if (entity->type == ENT_HEAL) return use_healing_entity(map, player, entity, last_event, event_size); // Заходит на целебную клетку и использует объект.
        if (entity->type == ENT_CHEST) { // Открывает сундук или раскрывает спрятавшегося мимика.
            if (random_between(1, PERCENT_SCALE) <= MIMIC_CHANCE) { // Проверяет, сработал ли шанс мимика.
                entity_reveal_mimic(entity, map->floors_count); // Настраивает мимика по правилам генератора сущностей.
                map->cells[entity->y][entity->x] = entity->symbol; // Обновляет символ клетки на карте.
                snprintf(last_event, event_size, "Сундук оказался мимиком! Он раскрылся и напал."); // Записывает неожиданное событие.
                printf("Сундук оказался мимиком! Теперь атакуйте его.\n"); // Предупреждает игрока о появлении врага.
            } else { // Выдаёт клад, если сундук не оказался мимиком.
                player->gold += CHEST_GOLD_REWARD; // Добавляет найденное золото.
                player->hp += CHEST_HEAL_AMOUNT; // Восстанавливает здоровье после находки.
                if (player->hp > player->max_hp) player->hp = player->max_hp; // Не превышает максимум здоровья.
                if (backpack_add_item(&player->backpack, CHEST_RARE_ITEM_ID)) { // Кладёт редкий предмет в первый свободный слот.
                    snprintf(last_event, event_size, "В сундуке клад: +%d золота, предмет «%s», здоровье восстановлено.", CHEST_GOLD_REWARD, item_names[CHEST_RARE_ITEM_ID]); // Записывает все части клада.
                    printf("В сундуке клад: %d золота и предмет %s!\n", CHEST_GOLD_REWARD, item_names[CHEST_RARE_ITEM_ID]); // Показывает найденные золото и предмет.
                } else { // Обрабатывает заполненный рюкзак.
                    snprintf(last_event, event_size, "В сундуке +%d золота и лечение, но рюкзак полон.", CHEST_GOLD_REWARD); // Записывает содержимое клада без предмета.
                    printf("В сундуке %d золота и лечение, но рюкзак полон: редкий предмет потерян.\n", CHEST_GOLD_REWARD); // Предупреждает о потерянном предмете.
                } // Завершает обработку места в рюкзаке.
                map->cells[entity->y][entity->x] = FLOOR_CELL; // Убирает открытый сундук с карты.
                entity->is_alive = 0; // Помечает сундук открытым.
            } // Завершает выбор между кладом и мимиком.
            return TURN_ENTITY; // Завершает действие после открытия сундука.
        } // Завершает взаимодействие с сундуком.
        if (entity->type == ENT_MONSTER || entity->type == ENT_MIMIC) { // Запускает обмен ударами с монстром или мимиком.
            if (player->stamina > ENTITY_ACTION_STAMINA_COST) player->stamina -= ENTITY_ACTION_STAMINA_COST; // Списывает выносливость за боевое действие.
            else player->stamina = 0; // Обнуляет выносливость, если на действие её не хватило.
            int hero_damage = player->attack - entity->defense / 2; // Рассчитывает удар игрока с учётом половины защиты противника.
            if (hero_damage < 1) hero_damage = 1; // Гарантирует минимум единицу урона игрока.
            int monster_hp = entity_take_damage(entity, hero_damage); // Наносит противнику удар игрока.
            if (entity->is_alive) { // Даёт противнику ответить, если он пережил удар.
                int monster_damage = entity->attack - player->defense / 2; // Рассчитывает удар монстра с учётом половины защиты игрока.
                if (monster_damage < 1) monster_damage = 1; // Гарантирует минимум единицу урона монстра.
                if (hero_damage > player->stats.max_damage_dealt) player->stats.max_damage_dealt = hero_damage; // Обновляет рекорд нанесённого игроком урона.
                if (monster_damage > player->stats.max_damage_received) player->stats.max_damage_received = monster_damage; // Обновляет рекорд полученного игроком урона.
                player->hp -= monster_damage; // Списывает здоровье, полученное от монстра.
                if (player->hp < 0) player->hp = 0; // Не допускает отрицательного здоровья игрока.
                snprintf(last_event, event_size, "Бой: нанесли %d урона, получили %d; у монстра %d HP.", hero_damage, monster_damage, monster_hp); // Запоминает результаты обмена ударами.
            } else { // Обрабатывает победу игрока.
                player->gold += entity->gold_reward; // Выдаёт золото за победу.
                (*monsters_defeated)++; // Учитывает побеждённого противника для отчёта.
                player->stats.monsters_defeated++; // Учитывает победу в общей статистике персонажа.
                if (hero_damage > player->stats.max_damage_dealt) player->stats.max_damage_dealt = hero_damage; // Обновляет рекорд нанесённого урона при победном ударе.
                map->cells[entity->y][entity->x] = FLOOR_CELL; // Убирает побеждённого противника с карты.
                snprintf(last_event, event_size, "Победа: монстр побеждён, получено %d золота.", entity->gold_reward); // Запоминает награду за бой.
            } // Завершает обработку результата удара игрока.
            if (player->hp == 0 || player->stamina == 0) { // Проверяет обморок или полное истощение игрока.
                player->stamina = 0; // Использует существующий механизм эвакуации по истощению.
                snprintf(last_event, event_size, "Обморок или истощение: вызвана экстренная эвакуация."); // Запоминает причину завершения похода.
                return TURN_EXHAUSTED; // Немедленно завершает поход.
            } // Завершает проверку здоровья игрока.
            return TURN_ENTITY; // Завершает текущий такт боя.
        } // Завершает обработку боя.
        printf("На клетке находится %s; пройти нельзя.\n", entity_type_name(entities[target_entity].type)); // Сообщает тип объекта и оставляет игрока на месте.
        return TURN_ENTITY; // Передаёт управление циклу без перемещения и расхода выносливости.
    } // Завершает проверку сущности на целевой клетке.
    if (!move_hero(map, &player->x, &player->y, command)) { // Пытается пройти на свободную клетку или лестницу.
        printf("Туда пройти нельзя!\n"); // Сообщает о стене или ином препятствии.
        return TURN_CONTINUE; // Не тратит выносливость за неудачную попытку.
    } // Завершает обработку неудачного перемещения.
    int step_cost = backpack_step_cost(&player->backpack); // Вычисляет расход по загрузке рюкзака.
    if (player->stamina > step_cost) player->stamina -= step_cost; // Списывает цену шага, если остаётся запас сил.
    else player->stamina = 0; // Обнуляет выносливость, если её не хватает на оплату шага.
    printf("Успешный шаг: -%d выносливости. Осталось %d/%d.\n", step_cost, player->stamina, player->max_stamina); // Показывает списание выносливости.
    if (player->stamina == 0) { // Проверяет, не обессилел ли игрок.
        printf("Выносливость закончилась: спасатели эвакуируют фермера домой.\n"); // Сообщает об экстренной эвакуации.
        return TURN_EXHAUSTED; // Завершает поход с причиной истощения.
    } // Завершает проверку выносливости.
    (*steps)++; // Учитывает успешный ход для механики обрушения.
    player->stats.total_steps++; // Учитывает успешный шаг в статистике персонажа.
    if (*steps == COLLAPSE_INTERVAL) { // Проверяет, пора ли обрушить следующий слой карты.
        *steps = 0; // Сбрасывает счётчик ходов.
        bool upstairs_lost = collapse_layer(map, *layer); // Обрушает слой и проверяет лестницу вверх.
        (*layer)++; // Сдвигает следующий слой ближе к центру.
        printf("Внешний слой пола обрушился!\n"); // Сообщает об изменении этажа.
        if (map->cells[player->y][player->x] == ABYSS_CELL) { // Проверяет, не провалилась ли клетка героя.
            printf("Пол под героем обрушился. Эвакуация на ферму!\n"); // Сообщает об эвакуации после обвала.
            return TURN_END; // Завершает поход без штрафа за истощение.
        } // Завершает проверку клетки героя.
        if (upstairs_lost) { // Проверяет, исчезла ли лестница на следующий этаж.
            *emergency_exit = true; // Разрешает выход с любой клетки по Q.
            printf("Лестница U провалилась. Нажмите Q для срочной эвакуации.\n"); // Показывает команду эвакуации.
        } // Завершает обработку потерянной лестницы.
    } // Завершает обновление обрушения.
    if (map->cells[player->y][player->x] == UP_STAIRS_CELL) return TURN_NEXT_FLOOR; // Передаёт игрока на следующий этаж.
    return TURN_CONTINUE; // Оставляет игру на текущем этаже.
} // Завершает фазу Update.

// Выполняет игровой цикл этажа в порядке Input, Update, Render.
static TurnResult play_floor(Map *map, Player *player, Entity entities[], int entity_count, const char item_names[][MAX_NAME_LEN], char last_event[], size_t event_size, int *resources_gathered, int *monsters_defeated) { // Возвращает итоговый результат этажа.
    int steps = 0; // Считает успешные шаги для обрушения слоёв.
    int layer = BORDER_SIZE; // Выбирает первый слой, который начнёт обрушаться.
    bool emergency_exit = false; // Отмечает, что лестница вверх уже исчезла.
    snprintf(last_event, event_size, "Поход начался."); // Устанавливает начальное событие для HUD.
    render_phase(map, player, entities, entity_count, last_event); // Показывает начальное состояние до первого ввода.
    while (true) { // Повторяет полный игровой такт.
        int command = input_phase(); // Сначала считывает команду игрока.
        TurnResult result = update_phase(map, player, entities, entity_count, item_names, command, &steps, &layer, &emergency_exit, last_event, event_size, resources_gathered, monsters_defeated); // Затем обновляет состояние игры.
        if (result == TURN_END || result == TURN_EXHAUSTED) return result; // Завершает цикл при выходе или обмороке.
        render_phase(map, player, entities, entity_count, last_event); // После обновления показывает новое состояние мира.
        if (result != TURN_CONTINUE && result != TURN_ENTITY) return result; // Завершает этаж после успешного подъёма.
    } // Завершает цикл игровых тактов.
} // Завершает игровой цикл этажа.

// Создаёт динамические структуры этажей и освобождает их после каждого перехода.
void menu_adventure(Player *player, const char item_names[][MAX_NAME_LEN], int day) { // Запускает приключение для существующего персонажа.
    if (player == NULL) { // Защищает функцию от отсутствующего персонажа.
        printf("Сначала создайте персонажа.\n"); // Подсказывает нужный пункт меню.
        return; // Не создаёт карту без игрока.
    } // Завершает проверку указателя игрока.
    if (player->stamina <= 0) { // Проверяет, есть ли запас сил для похода.
        printf("Нельзя отправиться в приключение без выносливости.\n"); // Сообщает причину отказа.
        return; // Завершает функцию до создания карты.
    } // Завершает проверку выносливости.
    time_t adventure_started = time(NULL); // Фиксирует реальное время начала похода.
    int floor_number = START_FLOOR; // Начинает поход с первого этажа.
    int deepest_floor = floor_number; // Запоминает самый глубокий достигнутый этаж этого похода.
    int resources_gathered = 0; // Считает добытые ресурсы для отчёта.
    int monsters_defeated = 0; // Считает побеждённых монстров для отчёта.
    char last_event[256]; // Хранит короткое последнее событие для HUD и журнала.
    while (true) { // Повторяет создание карты после подъёма на лестнице.
        int width = random_between(MIN_MAP_SIZE, MAX_MAP_SIZE); // Случайно выбирает ширину карты.
        int height = random_between(MIN_MAP_SIZE, MAX_MAP_SIZE); // Случайно выбирает высоту карты.
        Map *map = create_map(width, height, floor_number); // Выделяет структуру Map и её динамические клетки.
        if (map == NULL) { // Проверяет успешность создания карты.
            printf("Не удалось выделить память для карты.\n"); // Сообщает о нехватке памяти.
            return; // Возвращается в главное меню.
        } // Завершает проверку выделения памяти.
        player->x = random_between(BORDER_SIZE, map->width - BORDER_SIZE - 1); // Выбирает и сохраняет стартовый столбец игрока.
        player->y = random_between(BORDER_SIZE, map->height - BORDER_SIZE - 1); // Выбирает и сохраняет стартовую строку игрока.
        generate_tower(map, player->x, player->y); // Генерирует клетки, проход и лестницы на этаже.
        int entity_count = 0; // Подготавливает переменную для количества созданных объектов.
        Entity *entities = entity_generate_for_floor(map->cells, map->width, map->height, map->floors_count, player->x, player->y, &entity_count); // Создаёт динамический массив сущностей на этаже.
        if (entities == NULL) { // Проверяет, удалось ли выделить память под массив сущностей.
            int allocated_rows = map->height; // Сохраняет количество строк до освобождения карты.
            free_map(map, allocated_rows); // Освобождает карту, если массив сущностей создать не удалось.
            printf("Не удалось выделить память для сущностей этажа.\n"); // Сообщает об ошибке генерации.
            return; // Возвращается в главное меню без утечки карты.
        } // Завершает обработку ошибки выделения памяти.
        if (floor_number > player->stats.max_floor_reached) player->stats.max_floor_reached = floor_number; // Обновляет рекорд глубины при входе на этаж.
        printf("Создан этаж %d, размер карты %dx%d.\n", map->floors_count, map->width, map->height); // Показывает номер и размер новой карты.
        time_t floor_started = time(NULL); // Фиксирует реальное время входа на этаж.
        TurnResult result = play_floor(map, player, entities, entity_count, item_names, last_event, sizeof(last_event), &resources_gathered, &monsters_defeated); // Запускает игровой цикл с HUD и подсчётом событий.
        if (result == TURN_NEXT_FLOOR) { // Считает время только для этажа, с которого игрок перешёл дальше.
            time_t floor_finished = time(NULL); // Фиксирует реальное время достижения лестницы.
            double floor_elapsed = difftime(floor_finished, floor_started); // Вычисляет длительность прохождения текущего этажа в секундах.
            if (floor_elapsed >= 0.0) { // Отсекает ошибочный отрицательный результат системных часов.
                unsigned long long floor_seconds = (unsigned long long)floor_elapsed; // Преобразует целое число секунд к типу статистики.
                if (floor_seconds > 0 && (player->stats.fastest_floor_seconds == 0 || floor_seconds < player->stats.fastest_floor_seconds)) player->stats.fastest_floor_seconds = floor_seconds; // Сохраняет новый рекорд, если он быстрее предыдущего.
            } // Завершает проверку измеренного времени этажа.
        } // Завершает замер рекорда этажа.
        entity_array_free(&entities); // Освобождает массив сущностей перед переходом или выходом.
        int allocated_rows = map->height; // Сохраняет число строк перед освобождением структуры.
        free_map(map, allocated_rows); // Освобождает все строки и саму структуру карты.
        if (player->stamina == 0) { // Проверяет, закончилась ли выносливость в походе.
            int rescue_fee = player->gold / 2; // Рассчитывает плату спасателям как половину золота.
            player->gold -= rescue_fee; // Списывает плату со счёта игрока.
            printf("Спасатели забрали %d золота. Осталось: %d.\n", rescue_fee, player->gold); // Показывает списанную сумму и остаток.
            break; // Завершает цикл похода после эвакуации.
        } // Завершает обработку истощения.
        if (result != TURN_NEXT_FLOOR) break; // Завершает поход при штатном выходе или обрушении.
        floor_number++; // Увеличивает номер этажа перед переходом дальше.
        deepest_floor = floor_number; // Запоминает новый достигнутый этаж.
    } // Завершает цикл этажей.
    time_t adventure_finished = time(NULL); // Фиксирует реальное время возвращения с похода.
    double adventure_elapsed = difftime(adventure_finished, adventure_started); // Вычисляет длительность похода в секундах.
    if (adventure_elapsed > 0.0) player->stats.total_play_seconds += (unsigned long long)adventure_elapsed; // Добавляет длительность похода к суммарному времени персонажа.
    FILE *diary = fopen(DIARY_FILE, "a"); // Открывает файл дневника в режиме дозаписи.
    if (diary != NULL) { // Проверяет, удалось ли открыть файл для отчёта.
        fprintf(diary, "День %d, этаж %d: добыто ресурсов %d, побеждено монстров %d. Итог: %s\n", day, deepest_floor, resources_gathered, monsters_defeated, player->stamina == 0 ? "эвакуация" : "поход завершён"); // Добавляет сводку завершённого похода.
        fclose(diary); // Закрывает дневник после записи.
        printf("Отчёт о походе добавлен в %s.\n", DIARY_FILE); // Подтверждает создание записи.
    } else { // Обрабатывает невозможность записать отчёт.
        printf("Не удалось открыть %s для записи отчёта.\n", DIARY_FILE); // Сообщает о проблеме с дневником.
    } // Завершает запись автоматического отчёта.
} // Завершает приключение и возвращается в главное меню.
